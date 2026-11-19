# Build and flash

Use Python 3.12 or newer and PlatformIO Core 6.2.0. The pinned pioarduino platform requires Core >=6.2.0; older global installations cannot build it.

```sh
python3 -m venv .venv
.venv/bin/python -m pip install -r requirements-dev.txt
.venv/bin/pio run
```

The first build downloads the ESP32 toolchain and Arduino core. PlatformIO/pioarduino also manage shared packages and helper environments under `~/.platformio`; the local virtual environment pins the project's CLI version, not the location of these shared packages.

The environment uses the ESP32-C6 DevKitM 4 MB profile for the selected SuperMini, with USB CDC enabled on boot, GPIO0 as the active-high output and GPIO1 as the active-low configuration button (`CONFIG_BUTTON_PIN=1`, internal pull-up). Wire a normally open button between GPIO1 and GND; verify the physical header before assembly. Confirm chip and flash identity during first connection. This profile does not establish the seller board's physical pinout or regulator capacity.

```sh
.venv/bin/pio device list
.venv/bin/pio run -t upload --upload-port /dev/ttyACM0
.venv/bin/pio device monitor --port /dev/ttyACM0
```

Replace the example serial port with the actual port. Do not upload until the physical connections have been checked. For recovery, hold BOOT, press and release RESET, then release BOOT and retry upload. Use a USB data cable. Normal startup must not wait for a serial terminal; the finished firmware runs from a wall supply.

## Open configuration on the device

Normal startup restores the saved greeting with Wi-Fi off. Release the button after startup, then hold it for two seconds to pause the tree and open the AP. Join `XmasMorseLed-XXXXXX` and open `http://192.168.4.1`. Saving closes the network and resumes Morse; holding the button again cancels the draft. Five minutes without interaction also exits. The star stays on throughout.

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
