# Local configuration API

Base URL on the device: `http://192.168.4.1`, available only during button-activated configuration mode. The AP is intentionally open, without additional HTTP authentication. Responses and the page use `Cache-Control: no-store`.

## Routes

| Method and path | Behavior |
| --- | --- |
| `GET /` | Self-contained HTML page in Brazilian Portuguese |
| `GET /api/config` | Current saved configuration as JSON |
| `POST /api/config` | Validate, persist and exit configuration mode |
| `POST /api/activity` | Empty body; renew interaction deadline and return `204 No Content` |
| Other `GET` paths | `302 Found` to `http://192.168.4.1/` for captive-portal discovery |

Explicit page/API routes are registered before the GET fallback, so API responses remain JSON and the root page does not redirect to itself. Redirect responses have a fixed absolute `Location`, `Cache-Control: no-store` and `Connection: close`; no client-supplied host/path is reflected. They close without reading unexpected request bodies or touching settings/playback. Unknown POST paths and unsupported methods are not redirected.

Example response:

```json
{"message":"FELIZ NATAL!","wpm":5}
```

Example update:

```sh
curl --data-urlencode 'message=Boas festas!' --data-urlencode 'wpm=6' \
  http://192.168.4.1/api/config
```

POST requires `Content-Type: application/x-www-form-urlencoded` (an optional charset parameter is accepted), a known nonzero Content-Length, and exactly one `message` and one `wpm` field. Body limit: **1024 bytes before form decoding**. Multipart, files and Transfer-Encoding bodies are not accepted. The transport checks declared length and content type before allocating or reading the body, and closes rejected sessions.

`message` accepts at most 120 input ASCII bytes. Validation rejects missing/empty/all-space messages, control bytes, NUL, non-ASCII and punctuation outside the documented table. Successful responses return uppercase text with trimmed/collapsed ASCII spaces. Length is checked before normalization. `wpm` contains decimal digits representing an integer from 2 to 10; fractions and signed/exponent strings are rejected.

On success, POST returns the same configuration shape as GET. It commits before updating memory, marks the session as closing and rejects further saves with 503. The controller waits one second after the HTTP response attempt finishes, stops HTTP/DNS and Wi-Fi outside the handler, then resumes Morse. Saving identical values also exits but skips Flash writes. The response confirms persistence; it does not confirm physical playback or guaranteed delivery to the browser. If persistence succeeds but response delivery fails, the device still exits. Reopen configuration to inspect the saved values.

## Configuration sessions

At boot, the device restores settings and transmits Morse with Wi-Fi off. The active-low configuration input uses the internal pull-up, 50 ms debounce and a two-second hold. On C6 this is an external GPIO1-to-GND switch; on S3 it is the onboard BOOT/GPIO0 button, with no external switch. Release is required after startup and between activations. On entry, the controller requests a Morse pause and waits for the worker to confirm the tree output (C6 GPIO0, S3 GPIO13) is low before starting Wi-Fi. A one-second pause timeout cancels entry without starting the radio. The star remains directly powered.

On S3, holding BOOT while powering up or resetting can select ROM download mode before the application runs. Use BOOT for configuration after normal startup. Release it and reset if the chip entered download mode. See [board selection and upload](build.md#select-the-board-variant).

On the S3 with the builtin indicator enabled, its RGB LED stays green while the Wi-Fi radio is enabled, including save-response grace and radio shutdown retries. GPIO13 remains off. The Morse worker is the sole RGB owner; after Wi-Fi mode OFF succeeds, the LED returns to Morse playback. Green indicates radio state, not internet connectivity or successful saving.

Hold the button again to cancel, or leave the editor inactive for five minutes. Both paths resume the last successfully persisted settings without saving the draft. An already-started save finishes before shutdown. A GET of `/api/config`, a save attempt or a valid POST to `/api/activity` renews the deadline. DNS traffic, captive-portal probes and client association do not. The page reports actual editing interactions to `/api/activity` at most once every 15 seconds; it sends no periodic heartbeat. The activity endpoint accepts no body or Transfer-Encoding, returns no-store 204 on success and rejects activity while closing.

The controller stops the server before reading settings for playback, so in-flight handlers complete before ownership returns to the main task. Network initialization failure cleans up and resumes playback only after radio shutdown succeeds. Shutdown failure keeps the tree dark and logs an error; a new button hold retries shutdown. Sessions can be opened repeatedly without duplicating servers or routes.

## Morse timing

The default message is `FELIZ NATAL!` at 5 words per minute. The allowed range is 2–10 WPM; the Portuguese page labels this PPM. One timing unit is integer `1200 / WPM` milliseconds. Dots last one unit, dashes three; gaps are one unit between symbols, three between letters and seven between words. A completed message repeats after a 14-unit gap.

Entering configuration interrupts the current message. After network shutdown, playback restarts with seven units at the saved speed. Saving unchanged values also restarts playback without writing Flash again. The dedicated Morse task continues transmitting without a connected browser; actual pulse timing and the absence of tree pulses while Wi-Fi is active must be checked on the device.

## Errors

Application errors use JSON, for example:

```json
{"error":"unsupported_character","message":"Use letras sem acento, números e a pontuação indicada.","field":"message"}
```

| Status | Meaning |
| --- | --- |
| 400 | Invalid form, missing/duplicate/unknown fields, invalid message or speed |
| 408 | Incomplete or timed-out request body; no configuration change |
| 413 | Body exceeds 1024 bytes |
| 500 | Persistent storage failed; previous settings retained |
| 503 | Playback task unavailable or configuration session closing; request rejected before storage |

`field` is `message`, `wpm` or an empty string for a general failure. Error text is Portuguese for display by the device's page. Lower-level malformed requests, unknown non-GET paths and unsupported methods may use ESP-IDF's built-in HTTP error responses.

## Captive-portal discovery

DHCP advertises `192.168.4.1` as the DNS server, with leases starting at `192.168.4.2`. Arduino-ESP32 `AsyncUDP` listens on that address at UDP port 53. The portable `CaptiveDns` parser resolves wildcard IPv4 queries to the AP address with TTL zero to avoid retaining those redirects after leaving the AP. DNS processing is asynchronous; no DNS polling or changes to the Morse task are needed.

The parser accepts packets up to 512 bytes with one uncompressed IN question and an optional EDNS(0) OPT record. A/ANY queries receive an A record; other types, including AAAA and HTTPS, receive NOERROR with no answers. Malformed, truncated, compressed-question and unsupported packets are dropped. Input lengths are checked before access, and replies use a fixed-size buffer. This is a small local captive DNS responder, not a recursive resolver or DNSSEC service.

Connectivity probes such as Android's `/generate_204`, Apple's `/hotspot-detect.html` and Windows' `/connecttest.txt` receive the HTTP redirect. The operating system decides whether to open a portal window or show a sign-in notification; behavior can differ across OS versions, reconnects, VPN/private DNS settings and disabled automatic detection. The device does not claim internet access or require a login. Direct `http://192.168.4.1` access remains the fallback. HTTPS is not intercepted, and DHCP captive-portal option 114 is not used.

If DNS startup fails, the firmware logs the failure and keeps the HTTP server/AP available for manual access; close and reopen configuration to retry DNS initialization. Wi-Fi configuration, HTTP startup or route-registration failures tear down the partial server/AP and resume Morse only after the radio is confirmed off. Repeated successful `begin()` calls do not create duplicate servers or routes.

The DNS/HTTP approach follows the [Espressif captive-portal example](https://github.com/espressif/esp-idf/tree/v5.5.5/examples/protocols/http_server/captive_portal), with the [bundled AsyncUDP transport](https://github.com/espressif/arduino-esp32/tree/3.3.12/libraries/AsyncUDP). A dedicated bounded parser avoids the unbounded name-terminator search observed in the bundled DNSServer 3.3.12 implementation.

## Persistence

NVS namespace: `xmasmorse`; key: `settings`. One 132-byte blob holds the whole configuration. The record layout is independent of C++ struct padding:

| Bytes | Meaning |
| --- | --- |
| 0–3 | ASCII magic `XML2` |
| 4 | Format version, currently 1 |
| 5 | WPM |
| 6 | Message length (1–120) |
| 7 | Reserved, zero |
| 8–127 | Canonical ASCII message, zero-padded |
| 128–131 | Little-endian CRC-32 of bytes 0–127 |

Loading checks size, magic, version, CRC and canonical content. Valid version-1 records from the former 5–40 WPM range retain their message: old speeds of 11–40 WPM are limited to 10 in memory; speeds of 2–10 are restored unchanged. Other speeds remain invalid. This compatibility adjustment does not rewrite Flash; an unchanged save still skips writes, while a changed save stores a record within the new range. Unknown formats and corruption use the defaults without silently rewriting Flash. Storage is written only after explicit changed-value saves. This is integrity checking, not encryption.

## Implementation choice

The Arduino-ESP32 package includes the native `esp_http_server` used here. Its handler sees `content_len` before body reads and can close a rejected session by returning an error. The Arduino `WebServer` helper was evaluated but not retained because its multipart parsing occurs before application callbacks and does not enforce the required total body bound.

The HTTP task owns `Configuration` during a session. After server shutdown joins its handlers, the main controller reads the saved settings and sends a copy to `MorseRuntime`. The Morse worker owns the engine and GPIO output; synchronized commands request pause and resume. Wi-Fi/task initialization failures are logged over USB Serial, and playback does not depend on a serial terminal or a connected browser.
