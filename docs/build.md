# Build and flash

Use Python 3.12 or newer and PlatformIO Core 6.2.0. The pinned pioarduino platform requires Core >=6.2.0; older global installations cannot build it.

```sh
python3 -m venv .venv
.venv/bin/python -m pip install -r requirements-dev.txt
.venv/bin/pio run
```

The first build downloads the ESP32 toolchain and Arduino core. PlatformIO/pioarduino also manage shared packages and helper environments under `~/.platformio`; the local virtual environment pins the project's CLI version, not the location of these shared packages.

## Select the board variant

Both environments enable USB CDC on boot. The default remains `esp32-c6-supermini`; select the S3 explicitly with `-e esp32-s3-supermini`.

| Environment | Base profile | Tree output | Configuration button |
| --- | --- | --- | --- |
| `esp32-c6-supermini` | ESP32-C6 DevKitM, 4 MB Flash | GPIO0 through R1 to BC337 | External normally open GPIO1-to-GND button |
| `esp32-s3-supermini` | ESP32-S3 DevKitC, overridden to 4 MB Flash | GPIO13 through R1 to BC337 | Onboard BOOT, GPIO0 to GND; no external button |

```sh
.venv/bin/pio run -e esp32-s3-supermini
.venv/bin/pio run -e esp32-c6-supermini
```

The S3 base profile normally assumes 8 MB Flash. This environment explicitly selects 4 MB and `default.csv` partitions, with no PSRAM enabled or required. It targets a SuperMini with at least 4 MB of compatible quad-SPI Flash; confirm the actual chip, Flash and BOOT wiring before uploading. A generic profile does not establish the seller board's physical pinout or regulator capacity.

The shared source reads `CONFIG_BUTTON_PIN` with `INPUT_PULLUP` and active-low logic. Each environment provides its own input and output pins, so no source edits are needed when changing variants. GPIO0 must not drive the BC337 on the S3: it is reserved for BOOT and affects the boot mode. GPIO13 is the S3 tree output; keep GPIO19/GPIO20 available for native USB. See the [S3 GPIO reference](https://docs.espressif.com/projects/esp-idf/en/v5.5/esp32s3/api-reference/peripherals/gpio.html).

Upload the environment that matches the connected board:

```sh
.venv/bin/pio device list
.venv/bin/pio run -e esp32-s3-supermini -t upload --upload-port /dev/ttyACM0
.venv/bin/pio device monitor --port /dev/ttyACM0
```

Replace the example serial port with the actual port. Do not upload until the physical connections have been checked. For recovery, hold BOOT, press and release RESET, then release BOOT and retry upload. Use a USB data cable. Normal startup must not wait for a serial terminal; the finished firmware runs from a wall supply.

For the C6, replace `-e esp32-s3-supermini` with `-e esp32-c6-supermini`. Each environment writes its artifacts under `.pio/build/<environment>/`, including `firmware.bin` and `firmware.factory.bin`. The binaries are chip-specific; never flash a C6 image onto an S3 or vice versa.

## Open configuration on the device

Normal startup restores the saved greeting with Wi-Fi off. Release the button after startup, then hold it for two seconds to pause the tree and open the AP. Join `XmasMorseLed-XXXXXX` and open `http://192.168.4.1`. Saving closes the network and resumes Morse; holding the button again cancels the draft. Five minutes without interaction also exits. The star stays on throughout.

On the S3, use the onboard **BOOT** button after startup; no extra button is needed. Holding BOOT while powering up or resetting can select the ROM download mode instead of running this application. Release BOOT and reset normally to return to playback. This hardware behavior precedes the firmware's release/hold handling. See [Espressif boot-mode guidance](https://docs.espressif.com/projects/esp-hardware-design-guidelines/en/latest/esp32s3/schematic-checklist.html#strapping-pins).

## Bench test with the S3 onboard LED

The S3 environment enables `MORSE_MIRROR_BUILTIN_LED=1`. It mirrors Morse to the onboard programmable RGB LED while continuing to drive GPIO13, so you can test the bare board without connecting R1, BC337, the tree or the star. While configuration Wi-Fi is enabled, the RGB LED stays green and GPIO13 remains off. After the radio is off, the LED returns to the Morse mirror.

The firmware writes Arduino's `LED_BUILTIN` alias, which the pinned `esp32s3` variant maps to RGB GPIO48. Arduino translates Morse writes into RGB commands: white at the core's default brightness while on, black while off. The same worker uses `rgbLedWrite` for steady green while the radio is on. A plain HIGH/LOW on raw GPIO48 would not control an addressable LED correctly. The board's separate power/charging indicators are not controlled. Confirm that the actual SuperMini has its programmable RGB LED at the profile's GPIO48 mapping; this board-specific connection remains physically unverified. See the [pinned Arduino variant](https://github.com/espressif/arduino-esp32/blob/3.3.12/variants/esp32s3/pins_arduino.h) and [RGB-aware GPIO implementation](https://github.com/espressif/arduino-esp32/blob/3.3.12/cores/esp32/esp32-hal-gpio.c).

1. Flash `esp32-s3-supermini` using the upload command above, then power it from USB with BOOT released.
2. Observe the RGB LED repeating the saved message and speed (initial defaults: `FELIZ NATAL!`, 5 WPM; editable range: 2–10 WPM).
3. Hold BOOT for two seconds after startup. GPIO13 pauses before Wi-Fi starts; the RGB LED then stays green while the radio is on.
4. Save a new message through the page, or release and hold BOOT again to cancel. The RGB LED returns to white Morse pulses, and GPIO13 resumes after network shutdown.

To disable both builtin Morse mirroring and the green Wi-Fi indicator, change the S3 flag to `-D MORSE_MIRROR_BUILTIN_LED=0` in `platformio.ini` and rebuild. GPIO13 remains enabled. The C6 environment does not enable this mirror. The onboard LED test does not validate the external switching circuit, load currents, real pulse accuracy or supply stability with the tree attached.

## Preview the control page

After installing the development requirements above, run the exact page against the portable C++ configuration API on your computer. The preview also requires a C++17 compiler such as GCC.

```sh
.venv/bin/python scripts/preview.py
# Open http://127.0.0.1:8080
```

The preview uses temporary in-memory storage; restarting it resets the configuration. Its localhost server remains available for development even after the page displays the save-and-exit confirmation. It does not simulate Wi-Fi, captive-portal discovery, physical GPIO, ESP32 scheduling or NVS Flash.

For browser checks, install Chromium once, leave the preview running and run the checks in another terminal:

```sh
.venv/bin/python -m playwright install chromium
.venv/bin/python tests/browser/check_ui.py
```

Screenshots are saved under the ignored `test-results/` directory. See [validation](validation.md) for native tests, recorded results and pending on-device checks.
