# IR-Remote: Learning Infrared Remote Control on an ESP32

A self-designed remote control that learns the signals of existing IR remotes and sends them again. It has its own circuit board, designed in EasyEDA, and firmware with a menu on the built-in OLED display.

![PCB layout with ESP32 module, four buttons, IR receiver and IR LED](images/pcb-layout.png)

## At a Glance

| | |
|---|---|
| **Goal** | One remote that can copy others, including devices with unknown protocols |
| **Controller** | Heltec ESP32 module with 0.96" OLED display (128 × 64) |
| **Receiver** | TSOP38238 on GPIO 17 |
| **Transmitter** | TSAL6200 IR LED on GPIO 18, switched by a 2N2222A transistor |
| **Controls** | 4 buttons: up, down, back, select |
| **Memory** | 5 devices with 4 commands each (Power, Vol+, Vol-, OK) |
| **Firmware** | C++ with PlatformIO and the Arduino framework |
| **Circuit board** | Designed in EasyEDA, Gerber files included |

## How It Works

A learned signal is stored in two ways:

1. **Protocol:** If the signal is a known protocol, the firmware stores protocol, value and bit count. NEC, Sony, Samsung, RC5 and RC6 are sent again this way.
2. **Raw timing:** The pulse lengths are stored too. They are used for every other protocol and for unknown signals.

### Cleaning up raw signals

Received pulse lengths vary slightly from pulse to pulse. Before saving, the firmware groups similar lengths and replaces each one with the mean of its group. If all groups fit a multiple of the shortest pulse, the values are also snapped to that grid. The code is in `ir_clean_signal()` in [software/src/main.cpp](software/src/main.cpp).

## Circuit

![Schematic](images/schematic.png)

The IR LED needs more current than an ESP32 pin can supply, so a transistor switches it from the 5 V rail. The receiver has its own RC filter (100 Ω and 100 nF) against noise on the supply. The calculations are in [Calculations_for_Schematic_Design.md](hardware/schaltplan/Calculations_for_Schematic_Design.md).

| Function | GPIO |
|---|---|
| IR receiver | 17 |
| IR transmitter | 18 |
| Buttons up / down / back / select | 32 / 33 / 27 / 14 |
| OLED SDA / SCL / reset | 4 / 15 / 16 |

## Build and Flash

You need [PlatformIO](https://platformio.org/).

```bash
git clone https://github.com/SimonKreer/IR-Remote.git
cd IR-Remote/software
pio run -t upload
```

## Documentation

| Document | Content |
|---|---|
| [Technical foundations](docs/Technical_Foundations_Universal_IR_Remote.md) | IR signals, transmitter, receiver, power supply |
| [Circuit calculations](hardware/schaltplan/Calculations_for_Schematic_Design.md) | LED current, transistor, filter |
| [Developer guide](docs/README_DEVELOPMENT.md) | Setup, pins, troubleshooting |
| [Schematic files](hardware/schaltplan/README.md) and [PCB files](hardware/pcb/README.md) | PDF, Gerber, STEP |
| [Component list](hardware/Komponenten_Liste.xlsx) | All parts with supplier numbers |
| [Changelog](docs/CHANGELOG.md) | Version history |

## Author

Built by Simon Kreer. More projects are on my [GitHub profile](https://github.com/SimonKreer).

## License

[MIT](LICENSE). Data sheets in `hardware/schaltplan` belong to their manufacturers and are not covered by it.
