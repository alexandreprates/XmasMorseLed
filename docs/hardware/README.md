# Hardware guide

This is a **reference perfboard design, not a bench-validated circuit**. Firmware supports ESP32-C6 SuperMini and ESP32-S3 SuperMini variants. The original C6 is shown in the user-supplied `esp32-c6-supermini.pdf` listing (AliExpress item 1005007937264166); that listing also contains unrelated C3 material. No exact S3 seller schematic has been verified. Confirm the actual board's connections, BOOT wiring, Flash and regulator before assembly.

- [Editable circuit schematic](schematic.svg)
- [Perfboard placement and wiring guide](perfboard.svg)

Both drawings show the original **C6 with an external GPIO1 button**. For the S3, connect R1 to **GPIO13** and use the onboard **BOOT/GPIO0** button; omit the external SW1 and its wires. Do not transfer C6 header positions to the S3. The table below defines the firmware pin assignments; verify physical positions on the actual board.

The [user-supplied S3 bench schematic](schematics.png) is an unchanged copy of `schematics.png`, added on 2026-11-22. It shows GPIO13 controlling a single red LED through an NPN transistor and a 220-ohm series resistor; the always-on star is omitted. Its base resistor is R2 (470 ohms) and its pull-down is R1 (100 kilohms), the reverse of the reference design's labels below. Its C2 is the 100 nF ceramic. **The image still labels polarized C1 as 47 nF; fit a 47 µF electrolytic, positive to 5 V and negative to GND.** Check the actual transistor's C/B/E pinout. This bench drawing does not replace the tree-load resistor calculation or establish physical validation.

| Variant | Tree control through R1 | Configuration input | Extra switch |
| --- | --- | --- | --- |
| ESP32-C6 SuperMini | GPIO0 | GPIO1, external normally open switch to GND | Required |
| ESP32-S3 SuperMini | GPIO13 | GPIO0, onboard BOOT switch to GND | None |

The S3 firmware also mirrors Morse on Arduino's `LED_BUILTIN`, the programmable RGB LED mapped to GPIO48 by the selected profile. No additional wiring is needed for this bench indicator, and GPIO13 still drives the tree circuit. Morse mirroring pauses during configuration; the builtin LED stays green while the radio remains enabled, then returns to Morse after radio shutdown. Verify the actual board's RGB mapping; power/charging indicators are separate. See the [bare-board bench procedure](../build.md#bench-test-with-the-s3-onboard-led) and the build flag for disabling the mirror.

## Power and switching

Use one regulated **5 V, at least 1 A USB supply**, connected to the SuperMini USB-C socket. Verify that the header pad marked **5V** supplies USB VBUS before connecting the LED circuit. Do not connect a second supply to this pad while USB is attached. Leave battery pads unused. Do not connect 5 V to any GPIO or 3V3.

The board's regulator powers the ESP32. The LED branches use the USB 5 V rail and share GND with the board; they do not draw power from its 3V3 regulator. No external regulator is required. Keep wires short, and keep metal, wiring and the perfboard ground wiring away from the SuperMini antenna end.

The tree output (C6 GPIO0 or S3 GPIO13) drives Q1 through R1. R2 keeps the base low and Q1 off while the controller is resetting. Q1 switches the tree's negative terminal to ground. The star has its own resistor and stays on whenever power is present. A GPIO HIGH turns the tree on.

## Configuration button and operating modes

On the C6, SW1 is a normally open momentary push button between the verified GPIO1 header and GND. Do not substitute the C6 BOOT or RESET button for this input. Confirm the switch contact pairs with a continuity meter; four-leg tactile switches commonly have internally paired legs.

On the S3, use the onboard BOOT button wired to GPIO0/GND; omit external SW1. Keep its BOOT function intact: pressing it while powering up or resetting can select firmware download mode. Use it for mode changes only after normal startup. Do not connect the BC337 base circuit to S3 GPIO0, or use RESET for mode changes. GPIO0, GPIO3, GPIO45 and GPIO46 are strapping pins; GPIO19/GPIO20 carry native USB. GPIO13 avoids those functions. See the [S3 GPIO reference](https://docs.espressif.com/projects/esp-idf/en/v5.5/esp32s3/api-reference/peripherals/gpio.html) and [boot-mode guidance](https://docs.espressif.com/projects/esp-hardware-design-guidelines/en/latest/esp32s3/schematic-checklist.html#strapping-pins).

Both variants use `INPUT_PULLUP` and active-low sensing, so no additional pull-up resistor is required.

Normal startup transmits the saved Morse greeting with Wi-Fi off. Release the configuration button after startup, then hold it for two seconds to pause the tree before the radio starts. The input has 50 ms debounce and requires release between activations. Hold again to cancel configuration. Saving or five minutes without interaction closes the network before playback restarts. The star is always powered and is not switched by this button.

This sequencing reduces simultaneous load; it does not guarantee freedom from brownouts. The ESP32 radio alone can expose an inadequate 3.3 V regulator, poor decoupling or a bad USB cable. The existing 100 nF/47 µF capacitors are on the 5 V load rail and do not establish adequate decoupling on the board's 3.3 V rail. Confirm the actual regulator and its transient behavior before adding or changing capacitors.

## Bill of materials

| Ref | Part | Requirement |
| --- | --- | --- |
| U1 | ESP32-C6 or ESP32-S3 SuperMini | Select matching firmware; verify chip, 4 MB Flash and USB-C/header wiring |
| SW1 | Configuration switch | C6: external normally open GPIO1-to-GND button; S3: onboard BOOT/GPIO0, no extra part |
| Q1 | BC337 NPN transistor | TO-92 through-hole; verify C/B/E pinout for the manufacturer |
| R1 | 470 ohm | 1/4 W; series base resistor |
| R2 | 100 kohm | 1/4 W; base-to-emitter pull-down |
| R3 | 56 ohm | 1/2 W; tree series resistor |
| R4 | 220 ohm | 1/4 W; star series resistor |
| C1 | 100 nF ceramic | At least 10 V; across 5 V and GND near the LED branch |
| C2 | 47 uF electrolytic | At least 10 V; positive to 5 V, negative to GND |
| J1 | Two-position terminal | Tree LED connection |
| J2 | Two-position terminal | Star LED connection |
| LED load | Existing tree string | Approximately 3 V / 50 mA; verify actual current |
| Star | White indicator LED | Assumes a conventional low-power indicator, not a high-power LED module |
| Supply | USB 5 V / 1 A or greater | Single supply with a data-capable USB cable for programming |
| Assembly | Isolated-pad perfboard | Female headers for U1, wire, terminal blocks |

Use BC337 from a documented manufacturer. The [onsemi BC337 datasheet](https://www.onsemi.com/pdf/datasheet/bc337-fsc-d.pdf) identifies 1=collector, 2=base, 3=emitter; follow its package drawing rather than assuming every TO-92 transistor has the same order. R1 supplies approximately `(3.3 - 0.8) / 470 = 5.3 mA` of base current for a load below 50 mA. Saturation and the GPIO output voltage must be checked on the actual circuit.

With a 3.0 V tree drop at 5.0 V, R3 gives approximately `(5 - 3 - 0.2) / 56 = 32 mA` (assuming 0.2 V collector-emitter saturation), dissipating about 0.058 W. This is a nominal calculation, not a guaranteed load current: verify the actual string before continuous operation. Use the specified 56-ohm series resistor with the 5 V rail. R4 nominally gives 9 mA with a 3 V white LED. Confirm the star's actual rating; do not apply this circuit to an unidentified high-power LED.

## Wiring table

| Net | Connected terminals |
| --- | --- |
| USB_5V | U1 verified 5V pad, R3 input, R4 input, C1 pin 1, C2 positive |
| GND | U1 GND, Q1 emitter, R2 ground end, J2 star negative, C1 pin 2, C2 negative; external SW1 ground on C6 only |
| MORSE | U1 GPIO0 (C6) or GPIO13 (S3), R1 input |
| CONFIG_BUTTON | C6: GPIO1 to external SW1; S3: onboard BOOT/GPIO0, no external wire |
| BASE | R1 output, Q1 base, R2 base end |
| TREE_POS | R3 output, J1 tree positive |
| TREE_NEG | J1 tree negative, Q1 collector |
| STAR_POS | R4 output, J2 star positive |

The perfboard diagram is a **net-labeled placement guide**, not a copper-layer drawing or a board footprint. Every pad on isolated-pad perfboard is separate. Join the connections in this table with insulated wire; route crossings without electrical contact. Mount the SuperMini in sockets with USB-C accessible and its antenna beyond the carrier edge. Confirm the header pitch and spacing from the physical board before soldering sockets.

## Why the external transistor remains

The existing string is estimated at 50 mA. Keep BC337 on both variants so the 3.3 V GPIO supplies only the approximately 5.3 mA base current, rather than the LED load. GPIO characterization currents are not a guaranteed continuous-current budget for the string. The 3V3 power header is not software-switchable, and the seller's regulator capacity is unverified. An individual low-current indicator LED would be a different load.

Sources: [Espressif ESP32-C6 datasheet](https://www.espressif.com/sites/default/files/documentation/esp32-c6_datasheet_en.pdf), [Espressif ESP32-S3 datasheet](https://www.espressif.com/sites/default/files/documentation/esp32-s3_datasheet_en.pdf).

## Required bench acceptance (partial)

On 2026-12-05 the S3 variant passed a functional breadboard check (portal, Morse playback, speed changes, cancel/inactivity exit and persistence across power removal) and then a basic functional check after being soldered on perfboard. Load currents (step 3) and the other measurements have not been recorded, and the C6 variant remains untested. See the [validation record](../validation.md#s3-soldered-perfboard-functional-acceptance).

1. With power disconnected, verify polarity, resistor values and no short between 5V and GND. Verify Q1 collector/base/emitter against its datasheet.
2. With the LED branches disconnected, power U1 by USB. Confirm the header 5V/GND mapping, 3.3 V regulation and the variant's output/button pins (C6: GPIO0/GPIO1; S3: GPIO13/onboard BOOT at GPIO0). Confirm chip identity and at least 4 MB Flash using the upload tool. Do not infer these facts from a different board's schematic.
3. Connect the load branches and measure their on-state currents. Tree current must stay at or below its verified rating (50 mA provisional ceiling); star current must stay below its actual rating. If either rating is unknown or exceeded, disconnect that branch and re-dimension its resistor before approval. The supplied values assume the loads described above.
4. Check supply stability, resistor/transistor temperature and brightness in both supported modes: tree playback with radio off, and configuration with tree off/star on. Scope 5 V and 3.3 V during Wi-Fi startup and Flash save; record minima and reset causes. Wi-Fi alone must be stable. Do not approve a circuit that browns out or overheats.
5. Confirm tree off during reset/boot and the star continuously on. Capture tree-output pulses (C6 GPIO0 or S3 GPIO13) at 2, 5 and 10 WPM; verify no pulses while Wi-Fi is active, including during saves. Exercise button entry/cancel, inactivity exit, repeated sessions and save followed by restart at the new speed. On S3, verify that BOOT held at reset can enter download mode and that releasing BOOT and resetting restores normal startup.
6. Check startup from a wall supply without a USB host and BOOT/RESET recovery. Record measurements and equipment before marking physical validation complete.

No battery, mains wiring, PCB fabrication files or simultaneous external/USB power are included.
