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
| **Circuit board** | V1.0, designed in EasyEDA, Gerber files included |
| **Status** | Built and working after repairs by hand, used from about 20 m away (no logged measurement). The current firmware is newer than that: it passes its PC tests but has not been tested on the device yet. The design files contain [known errors](#known-issues-and-lessons-learned) |

## How It Works

A learned signal is stored in one of two ways:

1. **Protocol:** NEC, Sony, Samsung, RC5 and RC6 are stored as protocol, value and bit count and generated again when sending.
2. **Raw timing:** For every other protocol and for unknown signals, the pulse lengths themselves are stored, up to 300 per signal.

### Cleaning up raw signals

Received pulse lengths vary slightly from pulse to pulse. Before saving, the firmware groups similar lengths and replaces each one with the mean of its group. If all groups fit a multiple of the shortest pulse, the values are also snapped to that grid. If the lengths cannot be separated clearly, the signal stays as received. The code is in `cleanSignal()` in [ir_logic.cpp](software/lib/ir_logic/ir_logic.cpp) and is tested on the PC with generated signals.

## Circuit

![Schematic](images/schematic.png)

The IR LED needs more current than an ESP32 pin can supply, so a transistor switches it from the 5 V rail. With the schematic values (R2 = 37 Ω, not checked on the device) the calculated LED current is about 93 mA. The calculations are in [Calculations.md](hardware/schematic/Calculations.md).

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
pio run -t upload      # build and flash
pio test -e native     # logic tests on the PC
```

## Known Issues and Lessons Learned

This was a beginner project. **The finished remote worked**, also from about 20 m away, after I had resoldered the buttons and one resistor. A later review of the schematic, netlist, data sheets and code found the errors below. They come from checking the files, not from measurements on the board. The schematic and Gerber files still show the board as it was ordered, including its errors. A corrected board is planned but does not exist yet.

### Hardware (board V1.0)

| Error in the design | Effect | Fix |
|---|---|---|
| **Buttons:** GPIO and GND are on pins 1 and 2, which are [connected inside the switch](https://www.lcsc.com/datasheet/lcsc_datasheet_2307241150_Megastar-ZX-QC66-7-5TP_C7470157.pdf) | Built exactly as drawn, every button would always read "pressed" | **Repaired on the built board** by resoldering. For a new board: GND to pin 3 or 4 instead of pin 2 |
| **Module pin 4 (right side)** is tied to GND | Correct for the WiFi Kit 32 [V1](https://resource.heltec.cn/download/WiFi_Kit_32/WIFI%20Kit%2032_pinoutDiagram_V1.pdf). On [V2](https://resource.heltec.cn/download/WiFi_Kit_32/WIFI_Kit_32_pinoutDiagram_V2.pdf) and V2.1 it is Vext, which supplies the display. The display of the built remote worked, its module version is not recorded | For V2 and V2.1, leave the pin unconnected. Then enable `HELTEC_VEXT_ON` in [platformio.ini](software/platformio.ini) for V2 and V2.1. Never enable it while the pin is tied to GND: that would short the 3.3 V supply |
| **IR receiver:** C2 and C3 are in front of R6, so there is no capacitor at the receiver's supply pin | The planned noise filter has no effect. Learning still worked | Ceramic capacitor directly between VS and GND of the TSOP38238, for example 4.7 µF |
| **R2** is 37 Ω, not a standard E24 value, in size 0603 (typically 100 mW) | Enough for sending (about 43 mW average), but overloaded if the LED stayed on (322 mW) | 39 Ω, rated for at least 0.5 W |
| **IR LED** runs from the 5 V pin | On module V2 and V2.1 that pin is only supplied by USB, so no sending on battery | Different LED supply |

About the capacitor: the [TSOP38238 data sheet](https://www.vishay.com/docs/82491/tsop382.pdf) recommends one if there is noise on the supply, but gives no value. Data sheets of related Vishay receivers give [more than 0.1 µF](https://ece-classes.usc.edu/ee459/library/datasheets/tsop322.pdf) or [4.7 µF with 100 Ω](https://webpages.charlotte.edu/~jmconrad/ECGR6090-2004-01/labs/82006.pdf).

### Firmware

The review also found errors in the code. They are corrected in the current version, which passes its PC tests but has not been tested on the device yet:

- NEC repeat codes and signals that are too long were stored as if they were valid.
- The toggle bit of RC5 and RC6 never changed, so a device could mistake a second press for a held button.
- The display said "Gespeichert!" (saved) even if writing to flash had failed.
- The menu would freeze if the select button was stuck.

Still open: signals sent as raw timing use 38 kHz (Panasonic 37 kHz, RC-MM 36 kHz), even if the original uses another frequency. The receiver removes the carrier, so the firmware cannot measure it.

### What I learned

These errors were made before the board was ordered. On the finished board I could only repair them by hand or accept them:

- **Compare every pin with the data sheet**, also for simple parts like buttons and for the exact module version. I had to rewire the buttons by hand.
- **Check delivered parts before soldering.** One resistor was delivered with the wrong value, and I had to replace it.
- **Check the netlist before ordering.** A filter only works if the capacitor is behind the resistor, directly at the part it protects.
- **Calculate the power of a resistor**, not only its resistance, and choose standard values.
- **Think about the supply early.** The 5 V pin does not work on battery.
- **Handle error cases in the code:** failed writes, incomplete signals, stuck buttons.

## Open Work

Everything left is work on the device:

- [ ] **Test the current firmware on the device**, about 10 minutes: [Device_Test.md](docs/Device_Test.md)
- [ ] During that test, record the module version, the values of R1 and R2 and which resistor was replaced

Optional, not started:

- **Measurements:** LED current with an oscilloscope, and range with 20 tries per distance. Expected values are in [Calculations.md](hardware/schematic/Calculations.md). Never leave the LED on permanently, R2 would be overloaded.
- **Board version 2:** the fixes from [Known Issues](#known-issues-and-lessons-learned), test points, and a decision about battery operation.

## Documentation

| Document | Content |
|---|---|
| [Technical foundations](docs/Technical_Foundations_Universal_IR_Remote.md) | IR signals, transmitter, receiver, power supply |
| [Circuit calculations](hardware/schematic/Calculations.md) | LED current, transistor, power, estimated range |
| [Developer guide](docs/README_DEVELOPMENT.md) | Setup, pins, troubleshooting |
| [Device test](docs/Device_Test.md) | Steps and results of the firmware test on the device (not done yet) |
| [Schematic files](hardware/schematic/README.md) and [PCB files](hardware/pcb/README.md) | PDF, Gerber, STEP |
| [Component list](hardware/Component_List.xlsx) | All parts, supplier numbers except for resistors and module |
| [Changelog](docs/CHANGELOG.md) | Version history |

## Author

Built by Simon Kreer. More projects are on my [GitHub profile](https://github.com/SimonKreer).

## License

[MIT](LICENSE)
