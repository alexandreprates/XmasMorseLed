# 🎄 XmasMorseLed 3.0.0

**A little Christmas tree with something to say.**

Current version: [3.0.0](VERSION). See the [release notes](CHANGELOG.md) for changes and compatibility details.

Give your Christmas lights a message of their own. XmasMorseLed turns a greeting into short and long blinks in Morse code, while the star keeps shining above it all. Pick the words and the pace from your phone, then let the tree do the talking.

<p align="center">
  <img src="docs/tree.jpg" alt="A Christmas tree decorated with colorful lights, red ornaments and a pixel-art star" width="440">
</p>

<p align="center"><em>A few lights, a bright star, and a Christmas wish hidden in the blinking.</em></p>

## ✨ A greeting in every blink

The tree starts with **FELIZ NATAL!** — Portuguese for **Merry Christmas!** You can keep that greeting, send someone a little message, or invite the family to guess what the lights are saying.

- **Make it personal.** Change the message from a page on your phone.
- **Set the pace.** Choose 2–10 words per minute (5 by default) for the lights to tell their story.
- **Come back to your greeting.** Your message and speed are remembered after the power is unplugged.
- **Keep it local.** Hold its button to open a temporary Wi-Fi network. No internet, account or app installation is needed.

In Morse code, a short blink is a dot and a longer blink is a dash. The pauses separate the letters and words. Once the greeting is finished, the tree starts again — even after you put your phone away.

## 🎁 Give the tree a message

Once your tree is assembled and programmed:

1. **Plug it in** using its USB power supply. The saved message starts with Wi-Fi off.
2. **Hold the configuration button for two seconds.** The tree pauses; the star stays on.
3. **Join its Wi-Fi**, named `XmasMorseLed-XXXXXX`. There is no password. If your phone says the network has no internet, choose to stay connected.
4. **Open the little control page.** It may appear automatically or through a “sign in to network” notification. You can always open **http://192.168.4.1** while connected.
5. **Write a greeting, choose the speed, and tap “Salvar e voltar às luzes”** (Save and return to the lights). After confirmation, the Wi-Fi switches off and the tree begins the saved message.

Try `FELIZ NATAL!`, `HO HO HO!` or `BOAS FESTAS!`. Messages can be up to **120 characters**; use letters without accents, numbers, spaces and the punctuation shown on the page. The controls are in Portuguese.

To leave without saving your draft, hold the button again for two seconds. Five minutes without interaction also returns to the saved message. Release the button after powering up before using it. On the **ESP32-S3 SuperMini**, use the onboard **BOOT** button; no external switch is needed. Press it after startup: holding BOOT during power-up or reset can enter firmware download mode.

Anyone connected to the tree's open Wi-Fi can change the greeting while configuration mode is open. Automatic page opening depends on your phone, so keep the direct address handy.

## 🛠️ A small project for your Christmas corner

An **ESP32-C6 SuperMini or ESP32-S3 SuperMini** runs the show, and a **BC337 transistor** switches the tree lights. The star has its own light and stays on. Everything is powered from USB. Select the matching variant in the [build guide](docs/build.md#select-the-board-variant): the C6 keeps its external GPIO1 button, while the S3 uses onboard BOOT/GPIO0 and moves tree control to GPIO13.

On the S3, the onboard programmable RGB LED blinks the message during playback and stays green while configuration Wi-Fi is on, so you can [test the bare board on your workbench](docs/build.md#bench-test-with-the-s3-onboard-led) before connecting the tree circuit.

| The little controller | The Christmas sparkle |
| :---: | :---: |
| <img src="docs/esp32-c6-mini.jpg" alt="Close-up of the ESP32-C6 SuperMini board and its USB-C connector" width="180"> | <img src="docs/fairy_lights.png" alt="A coiled string of colorful fairy lights" width="280"> |
| ESP32-C6 SuperMini | Fairy lights for the tree |

Want to make one? Start with the [parts and assembly guide](docs/hardware/README.md), then follow the [firmware setup and USB upload guide](docs/build.md). The [circuit diagram](docs/hardware/schematic.svg) and [perfboard layout](docs/hardware/perfboard.svg) show the C6 connections. The [S3 bench schematic](docs/hardware/schematics.png) records the single-LED test circuit; read its capacitor correction in the assembly guide. For the S3 tree circuit, follow the variant wiring table; header positions differ and the external switch is omitted.

**Working on the workbench:** the ESP32-S3 version has been built on a breadboard and then soldered on perfboard, and the portal, blinking message and saved settings all work. Current measurements and the C6 version are still pending, so check the board connections and follow the [hardware checklist](docs/hardware/README.md#required-bench-acceptance-partial) before powering the assembled lights.

## 📚 For curious tinkerers

The technical details have their own place, ready when you need them:

- [Build, upload and preview the control page](docs/build.md)
- [Run the tests and see what still needs checking](docs/validation.md)
- [Explore the message API and Morse timing](docs/api.md)

Made for a little tinkering and a little Christmas cheer. 🎄

Released under the [MIT License](LICENSE).
