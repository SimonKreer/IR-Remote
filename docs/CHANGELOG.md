# Changelog

All important changes to this project are documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.0.0/),
and this project follows [Semantic Versioning](https://semver.org/).

## [Unreleased]

### Added
- Firmware with menu, learning mode, sending, deleting and storage in flash
- Clean-up of raw signals before saving
- README with pictures
- Known issues of board V1.0 and lessons learned
- PC tests for signal clean-up, storage format, capture check and buttons
- Warning at start-up if a button reads "pressed" permanently
- Instructions for the test on the device
- Build option `HELTEC_VEXT_ON` for the display supply of module V2/V2.1

### Fixed
- Built board: buttons rewired by hand, one wrongly delivered resistor replaced
- Learned signals are kept after a restart
- Repeat codes and cut-off signals are no longer stored as valid signals
- RC5 and RC6 change their toggle bit with every key press, RC5X is sent with 36 kHz instead of 38 kHz
- "Saved" is only shown if writing to flash worked, and a failed attempt keeps the old signal
- The menu no longer freezes if the select button is stuck
- Signals with unclear pulse lengths are kept as received instead of being averaged
- Documentation: receiver filter, module name, IR coding, resistor power and LED current corrected

### Changed
- Raw timing is only stored if the protocol cannot be sent from its value
- New storage format with checksum. Data of all older firmware versions is deleted at the first start, signals must be learned again
- Fixed versions of the platform and libraries
- Firmware version now follows this changelog: 0.2.0-dev instead of "v2.1"

### Not tested yet
- The firmware compiles and its logic passes the PC tests, but it has not run on the device

---

## [0.1.0] - 2026-05-09

### Added
- Initial project setup
- Hardware documentation (schematic, PCB design, Gerber files)
- Component list and datasheets
- Project introduction and theoretical foundations
- Repository structure
