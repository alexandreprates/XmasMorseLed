# Validation record

Initial validation date: 2026-10-04. Later checks are dated separately below. These results describe software checks on the development machine, not a hardware certification.

## S3 soldered perfboard functional acceptance

Reported by the user on 2026-12-05, after the breadboard check below:

- The ESP32-S3 circuit was rebuilt on perfboard with all components soldered.
- Basic operation was confirmed on the soldered assembly: the configuration portal, Morse playback of the saved message and persistence of saved settings.
- Load currents were not measured.

The current measurements in [bench acceptance](hardware/README.md#required-bench-acceptance-partial) step 3 are still required before declaring the tree and star resistor values approved. The C6 variant remains physically untested.

## S3 breadboard functional acceptance

Reported by the user on 2026-12-05, after the software checks below:

- The ESP32-S3 SuperMini variant was assembled on a solderless breadboard with the tree output circuit and powered for a functional check.
- Configuration mode worked through the physical BOOT button: the open access point and captive portal page were reachable, and saving returned to playback.
- The tree output blinked the saved message in Morse, and different saved speeds changed the playback rate.
- Cancelling configuration with the button and exiting after inactivity both returned to the saved message.
- The saved message and speed survived a full power removal and restart.
- No measurement values or equipment were recorded for this check.

These were observations by the user, not instrumented timing captures. The recorded measurement values required by [bench acceptance](hardware/README.md#required-bench-acceptance-partial) are still pending.

## Speed range 2-10 WPM and bench update

Validated on 2026-11-22, after the green-indicator update below:

- UI slider, numeric input, scale labels, client validation, API validation and playback now use integer **2-10 WPM** (PPM on the page), with **5 WPM** as the default. Valid legacy version-1 records with speeds of 11-40 retain their message and restore at 10 WPM without automatic Flash writes. Corrupt records and invalid speeds still fail validation.
- All eight ASan/UBSan suites passed, including C6/S3 runtime variants. Updated explicit Morse traces cover 2/5/10 WPM, rollover, symbol/letter/word/repetition gaps and restart. Persistence tests use independent CRC fixtures for the new default and legacy 11/25/40 WPM records, verify message preservation, unchanged-save write avoidance and saving/restoring 2 WPM.
- Chromium integration passed at 1440x900, 1024x768, 390x844 and 320x740. Both speed endpoints save and reload; 1/11 WPM and fractional input are rejected; controls stay synchronized. Existing validation, error, offline/retry, activity, duplicate submission and no-external-request checks also passed. Desktop and mobile screenshots were inspected with the 2/10 labels visible and no clipping/overflow. The isolated preview server and browser were stopped afterward.
- Both firmware targets compiled. S3 app Flash: **939,985 / 1,310,720 bytes**, static RAM **45,240 / 327,680 bytes**. C6 app Flash: **1,049,790 / 1,310,720 bytes**, static RAM **42,716 / 327,680 bytes**, using the documented local staging-toolchain PATH.
- Flashed the connected S3 with all four image hashes verified and NVS preserved. Software reset confirmed `SPI_FAST_FLASH_BOOT` and `Restored saved settings` over USB Serial without RGB initialization failure, panic or brownout during the eight-second observation. The ignored receipt is `test-results/s3-speed-range-flash.json`.

Screenshots remain under `test-results/ui-*.png`. Current guides and physical timing checklists now use 2/5/10 WPM; earlier dated validation records describe the historical range. Real radio/page behavior, physical power-cycle restoration and oscilloscope timing still require bench acceptance.

## Green Wi-Fi indicator and connected-board update

Validated on 2026-11-22, after the initial bench upload below:

- The S3 builtin RGB LED displays steady green while configuration Wi-Fi is enabled and returns to white Morse pulses after radio shutdown. GPIO13 stays low throughout radio activity. An atomic radio flag is published after successful AP-mode enable and cleared only after Wi-Fi mode OFF succeeds. The Morse worker owns all RGB writes, and a resume request cannot override an active-radio indication.
- All eight native ASan/UBSan suites passed, with both runtime variants. RGB recordings cover steady green across repeated sessions, black restart gaps, resumed white pulses, rejected updates and resume attempts during radio activity. Production HTTP adapter tests cover radio notifications through startup cleanup/retry, DNS failure, saving, HTTP shutdown failure and radio shutdown failure.
- Both firmware targets compiled. S3 app Flash: **939,849 / 1,310,720 bytes**, static RAM **45,240 / 327,680 bytes**. C6 app Flash: **1,049,668 / 1,310,720 bytes**, static RAM **42,716 / 327,680 bytes**, using the documented local staging-toolchain PATH.
- Flashed the updated S3 through `/dev/ttyACM0` with all four image hashes verified, preserving NVS. USB re-enumerated as `/dev/ttyACM1` during reset recovery. A final hard reset with BOOT control deasserted confirmed `SPI_FAST_FLASH_BOOT` and `Restored saved settings`; eight seconds of serial observation showed no RGB initialization failure, panic or brownout report. All serial handles were closed.
- Ignored `test-results/s3-green-wifi-flash.json` records the uploaded firmware hash and startup evidence. Local documentation links, diff checks and preservation of the user's existing perfboard edits passed.

Actual LED color and physical BOOT/Wi-Fi transitions still require user observation. Native recordings validate output commands, not RGB electrical behavior or real FreeRTOS timing. The prior first-upload receipt remains separate.

## First connected S3 bench upload

Validated on 2026-11-22 after the software-only checks below. The user explicitly authorized flashing the connected board.

- Uploaded `esp32-s3-supermini` through `/dev/ttyACM0`. Esptool identified ESP32-S3 QFN56 revision v0.2 with embedded 4 MB XMC Flash and 2 MB PSRAM. The firmware does not enable PSRAM.
- Esptool verified the hashes of all four programmed images (bootloader, partition table, boot-app selector and application). No full-chip erase or settings reset was performed.
- Initial serial observation exposed a GPIO write before `pinMode(OUTPUT)`. Corrected the order in setup and runtime initialization, strengthened the recording fake to reject writes before output configuration, reran all eight ASan/UBSan suites including both runtime variants, rebuilt both firmware targets and uploaded the corrected S3 image.
- Final software reset confirmed `SPI_FAST_FLASH_BOOT` and `Restored saved settings` over USB Serial. A ten-second observation contained no GPIO initialization warning, panic or brownout report. All serial handles were closed after checking startup. Upload hash and startup results are recorded in ignored `test-results/s3-bench-flash.json`.

This confirms upload, chip/Flash identity and application startup after software reset. Visible RGB blinking, physical BOOT operation, radio/portal behavior, real power-cycle persistence, pulse timing and external circuit measurements still need bench observation. A successful serial boot does not establish those results.

## S3 builtin LED mirror verification

Validated on 2026-11-22, after the S3 variant checks below:

- The S3 environment enables `MORSE_MIRROR_BUILTIN_LED=1`. Production runtime startup and every Morse edge write both GPIO13 and Arduino's `LED_BUILTIN` alias. The pinned core translates the alias to RGB GPIO48 through its RMT driver; it is not treated as a plain GPIO LED. C6 does not enable the mirror.
- All eight native suites passed with ASan/UBSan. The native runner now executes the runtime suite twice: C6 output only, and S3 GPIO13 plus builtin LED mirror. Recording fakes verify matching pulse/gap traces, shutdown on queue/task initialization failure, pause acknowledgement with both outputs off, interrupted/restarted messages, and preservation of playback on rejected settings. The fake deliberately uses the synthetic builtin alias rather than raw GPIO48.
- S3 firmware compiled: app Flash **939,733 / 1,310,720 bytes**; static RAM **45,240 / 327,680 bytes**. Updated firmware and factory images are under `.pio/build/esp32-s3-supermini/`.
- C6 firmware rebuilt with the mirror disabled: app Flash **1,049,610 / 1,310,720 bytes**; static RAM **42,716 / 327,680 bytes**, using the documented local staging-toolchain PATH.

The fakes check calls to the Arduino API, not actual RMT transmission, RGB hardware or physical pulse timing. The exact SuperMini RGB wiring and the [bare-board bench procedure](build.md#bench-test-with-the-s3-onboard-led) remain physically unverified. This software-only checkpoint preceded the connected-board upload recorded above.

## ESP32-S3 SuperMini variant verification

Validated on 2026-11-22:

- Added `esp32-s3-supermini` alongside the unchanged C6 pin assignments and default environment. S3 uses onboard BOOT/GPIO0 as the active-low configuration input and GPIO13 as the BC337 output.
- All eight native C++ suites passed with AddressSanitizer and UndefinedBehaviorSanitizer. The production runtime suite also passed when compiled with `MORSE_OUTPUT_PIN=13`, exercising the S3 output assignment, pause acknowledgement, restart, queue ownership and failure paths.
- S3 firmware compiled with the pinned pioarduino 55.03.312-1 / Arduino-ESP32 3.3.12 / ESP-IDF 5.5.5 packages. Reported app Flash: **939,709 / 1,310,720 bytes**; static RAM: **45,240 / 327,680 bytes**. No PSRAM is enabled or required.
- The S3 DevKitC base profile's 8 MB default is overridden to 4 MB Flash with `default.csv` partitions. Decoded the generated partition table and verified every partition ends within 4 MB. Firmware and factory images were generated under `.pio/build/esp32-s3-supermini/`.
- C6 firmware also compiled: app Flash **1,049,610 / 1,310,720 bytes**; static RAM **42,716 / 327,680 bytes**. The normal local command still encounters the previously documented missing RISC-V compiler; verification used the process-scoped staging-toolchain PATH described below, without changing project settings or shared packages for that workaround.
- Local documentation links/anchors, SVG XML and `git diff --check` passed. The existing C6 drawings were retained and explicitly scoped in the guides; the user's uncommitted perfboard edits were preserved byte-for-byte.

No browser tests were rerun because the page and API behavior did not change. At this software-only checkpoint, no upload or physical S3 test had been performed. The later connected-board checkpoint above records the subsequently completed upload and startup checks; the remaining behavior needs device testing.

## Button configuration mode verification

Validated on 2026-11-19:

- All eight native C++ suites passed under AddressSanitizer and UndefinedBehaviorSanitizer, including button/controller and production runtime pause acknowledgement.
- Production HTTP tests passed for repeated lifecycle, activity, closing rejection, failed response after persistence, HTTP/Wi-Fi shutdown failures and an in-flight save joined during cancellation with response grace preserved.
- Future cross-task timestamps and millis rollover are covered; neither can prematurely expire activity or save grace.
- Chromium integration passed responsive layout, save-and-exit terminal state, activity throttling, validation, duplicate submission, persistence error and uncertain save confirmation.
- ESP32-C6 firmware compiled: app Flash 1,049,610 / 1,310,720 bytes; static RAM 42,716 / 327,680 bytes.
- Updated hardware SVGs parsed and rendered for visual inspection. Independent clean-context review completed; reported concurrency findings were corrected and tested.

The local PlatformIO toolchain installation was incomplete. The successful build used a process-scoped PATH pointing to the complete toolchain staging directory (`~/.platformio/tools/toolchain-riscv32-esp.tmp/riscv32-esp-elf/bin`). A normal build on this machine requires repairing that local package or using the same PATH while that directory exists. No toolchain workaround is embedded in the firmware or project build configuration.

Preview tests keep localhost available after save; they do not simulate physical Wi-Fi shutdown. Native fakes cover controller ordering and adapter lifecycle, not real radio/FreeRTOS scheduling. Physical acceptance remains pending.

## Previously passed

- ESP32-C6 firmware build with PlatformIO 6.2.0, pioarduino 55.03.312-1, Arduino-ESP32 3.3.12 and the bundled ESP-IDF 5.5.5 libraries.
- Seven native C++ suites under AddressSanitizer and UndefinedBehaviorSanitizer: Morse engine/table, configuration/persistence, form API, captive DNS packets, production HTTP adapter, production Preferences adapter and production Morse runtime.
- All 49 non-space table entries decoded against explicit expected patterns; space handling, 1/3/7-unit gaps, 14-unit repetition gap, restart, scheduler delays, rollover and invalid-configuration shutdown.
- Input limits and normalization, maximum-length persistence round trip, corruption of each record byte, unchanged-value write avoidance, failed writes and simulated reboot restore.
- Binary record compatibility against a golden fixture with an independently calculated CRC; rejection of correctly checksummed records with noncanonical messages, unsupported characters, embedded NUL and invalid speeds without modifying the output settings.
- Production Preferences adapter with a recording fake: namespace open failures, missing/wrong-size records, short reads/writes, handle closure, exact serialized writes, unchanged-save avoidance, restore and corrupt-record fallback.
- Production Morse runtime with a deterministic clock, GPIO recorder and one-slot queue fake: queue/task creation failures and retry, failed-task resource cleanup, duplicate initialization, copied settings, latest-update wins, interruption of an active pulse, restart at the new speed and rejected updates preserving playback.
- Production HTTP adapter tests: first request rejected with a body, oversized and multipart requests rejected without body reads, partial reads, interrupted bodies, sequential invalid/valid requests and save-failure behavior.
- Captive-portal adapter tests: DHCP DNS/lease configuration, wildcard DNS startup and zero TTL, common connectivity-probe redirects, fixed destination despite foreign hosts/paths, no probe body reads or configuration/playback changes, root/API route precedence, startup failure cleanup/retry, duplicate initialization and DNS failure preserving direct HTTP access.
- DNS byte-level tests: exact A response, transaction ID and recursion flag, ANY/AAAA/HTTPS queries, EDNS handling, all truncations of a valid request, missing name terminator, invalid section counts/labels/classes, compressed questions, maximum-length names and deterministic arbitrary datagrams. The production UDP callback is also exercised with valid and malformed packets.
- Chromium browser integration against the real portable C++ API: save/reload, normalization, speed-control synchronization, client/server validation, duplicate-submit protection, storage-error display, lost-connection preservation and initial-load retry.
- Responsive screenshot and overflow checks at 1440×900, 1024×768, 390×844 and 320×740. Page makes no external network requests.
- Editable SVG circuit and perfboard drawings parsed and rendered for visual inspection.
- Independent clean-context reviews for the platform/hardware, Morse core, persistence/runtime and web adapter. Findings were corrected before completion.

The native preview uses in-memory storage. The HTTP transport tests use ESP-IDF, Wi-Fi and AsyncUDP API fakes around the production adapter, with the real DNS packet parser; they do not execute lwIP or radio firmware. Their route dispatcher models literal paths and the trailing wildcard, not the full ESP-IDF HTTP parser. Browser preview checks do not simulate OS captive-portal detection. Runtime tests execute the real worker using a simulated one-millisecond tick and terminate it through the fake scheduler; they do not exercise FreeRTOS concurrency or actual tick timing. Preferences tests exercise the adapter's return-value handling, not physical flash atomicity. The browser uses the full Chromium channel because headless-shell screenshots were unreliable in this environment.

Build report after captive-portal integration: app Flash **1,047,458 / 1,310,720 bytes** and static RAM **42,676 / 327,680 bytes**. This is the app partition budget, not the entire 4 MB chip. Runtime heap, Wi-Fi allocations and task stacks need on-device observation.

## Reproduce

```sh
./scripts/test_native.sh
.venv/bin/pio run -e esp32-c6-supermini
.venv/bin/pio run -e esp32-s3-supermini
.venv/bin/python scripts/preview.py
# In another terminal:
.venv/bin/python tests/browser/check_ui.py
```

Browser screenshots are generated under `test-results/`: `ui-desktop.png`, `ui-tablet.png`, `ui-mobile.png`, `ui-narrow.png`, `ui-offline.png`, `hardware-schematic.png`, and `hardware-perfboard.png`.

The native runner requires Bash and a C++17 compiler with AddressSanitizer and UndefinedBehaviorSanitizer (GCC on Linux was used). It builds each `tests/native/test_*.cpp` into a temporary directory, stops on any compile/assertion/sanitizer failure and removes its binaries afterward. Set `CXX` to select another compatible compiler. Hardware fakes live under `tests/fakes/` and are only included by the host runner.

## Pending physical acceptance

- Confirm the selected chip and at least 4 MB Flash, USB 5 V header mapping and variant pins: C6 GPIO0 output/GPIO1 external button; S3 GPIO13 output/GPIO0 onboard BOOT. No exact S3 board schematic or physical pin layout has been verified.
- Flash over USB; exercise BOOT/RESET recovery and startup from a wall supply without a host.
- Verify the BC337 manufacturer pinout, tree/white-star LED ratings, currents, brightness, temperatures and supply stability. Follow the [hardware checklist](hardware/README.md).
- Confirm tree off during boot/reset and star always on. Verify Wi-Fi is off at boot, button entry pauses the tree before radio startup, and save/cancel/timeout stop the radio before playback. Scope 2/5/10-WPM pulses after resuming.
- Scope the 5 V and 3.3 V rails during Wi-Fi startup and Flash writes, with the tree off/star on. Record supply minima and reset causes. Turning off the tree does not correct an inadequate 3.3 V regulator. Exercise release/hold behavior and repeated sessions. On S3, distinguish BOOT held at reset (ROM download mode) from a long press after normal startup (configuration mode).
- Hold the configuration button for two seconds (C6 external GPIO1 switch, S3 onboard BOOT/GPIO0) and connect a real phone to the open AP, including its “no internet” behavior; verify the page and error recovery.
- On Android, iOS and Windows, test first join and reconnect: automatic portal/sign-in notification, saving inside the portal window, and manual `http://192.168.4.1` access when automatic detection does not appear. Confirm staying connected to the local network without internet.
- Confirm a DHCP client receives DNS `192.168.4.1`; while connected, `nslookup example.com 192.168.4.1` should return the AP IPv4 address. `curl -i http://192.168.4.1/generate_204` should return `302` with `Location: http://192.168.4.1/`; the root should return HTML and `/api/config` JSON.
- Save changed settings, physically remove/reapply power, and confirm NVS restoration. Check repeated saves and latest-message application on the device.
- Observe runtime memory and stability during sustained use. Flash writes can stall execution briefly; the new message deliberately restarts after saving.

No firmware upload, radio test, electrical measurement or real Flash fault injection was performed during the automated implementation.
