# Changelog

## 3.0.0 - 2026-11-22

### Breaking changes

- Configuration now accepts integer speeds of 2-10 WPM instead of 5-40 WPM; the default changes from 25 to 5 WPM. API clients submitting 11-40 WPM now receive a validation error. Valid legacy settings preserve their message and restore speeds above 10 at 10 WPM in memory, without automatically rewriting Flash.

### Added

- ESP32-S3 SuperMini PlatformIO variant with a 4 MB Flash layout, GPIO13 tree control and onboard BOOT/GPIO0 configuration input. The C6 remains the default variant with its existing pins.
- S3 builtin RGB LED bench indication: white Morse pulses during playback and steady green while configuration Wi-Fi is enabled. The external output stays off while the radio is active.
- Native coverage for both runtime variants, RGB state and radio failure paths, speed boundaries and legacy settings; updated browser checks for the new speed range.
- Board selection, upload and bench guides, refreshed user-supplied C6 perfboard artwork, and a copy of the user-supplied S3 single-LED schematic with its outstanding capacitor-value correction documented.

### Fixed

- Configure the output pin before its initial write to avoid GPIO initialization warnings at boot.

### Validation

- Both firmware targets, eight native ASan/UBSan suites (with both runtime variants), and Chromium UI integration passed during implementation. S3 upload hashes and serial startup were verified. See [validation](docs/validation.md) for evidence and remaining physical acceptance checks.
