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
| **Status** | Beginner project with known errors, see [below](#known-issues-and-lessons-learned). The current firmware compiles but has not been tested on the device |

## How It Works

A learned signal is stored in two ways:

1. **Protocol:** If the signal is a known protocol, the firmware stores protocol, value and bit count. NEC, Sony, Samsung, RC5 and RC6 are sent again this way.
2. **Raw timing:** The pulse lengths are stored too. They are used for every other protocol and for unknown signals.

### Cleaning up raw signals

Received pulse lengths vary slightly from pulse to pulse. Before saving, the firmware groups similar lengths and replaces each one with the mean of its group. If all groups fit a multiple of the shortest pulse, the values are also snapped to that grid. The code is in `ir_clean_signal()` in [software/src/main.cpp](software/src/main.cpp).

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
pio run -t upload
```

## Known Issues and Lessons Learned

This was a beginner project. A later review of the schematic, netlist, data sheets and code found the errors below. They come from checking the files, not from measurements on the board. Improvements are planned but **not implemented yet**.

### Hardware (board V1.0)

| Error | Effect | Fix |
|---|---|---|
| **Buttons:** GPIO and GND are on pins 1 and 2, which are [connected inside the switch](https://www.lcsc.com/datasheet/lcsc_datasheet_2307241150_Megastar-ZX-QC66-7-5TP_C7470157.pdf) | Every button always reads "pressed" | GND to pin 3 or 4 instead of pin 2 |
| **Module pin 4 (right side)** is tied to GND | Correct for the WiFi Kit 32 [V1](https://resource.heltec.cn/download/WiFi_Kit_32/WIFI%20Kit%2032_pinoutDiagram_V1.pdf). On [V2](https://resource.heltec.cn/download/WiFi_Kit_32/WIFI_Kit_32_pinoutDiagram_V2.pdf) and V2.1 it is Vext, which supplies the display | Leave the pin unconnected. On V2 and V2.1 the firmware must also switch Vext on (GPIO 21 low), but never while the pin is tied to GND: that would short the 3.3 V supply |
| **IR receiver:** C2 and C3 are in front of R6, so there is no capacitor at the receiver's supply pin | The planned noise filter does not work | Ceramic capacitor directly between VS and GND of the TSOP38238, for example 4.7 µF |
| **R2** is 37 Ω, not a standard E24 value, in size 0603 (typically 100 mW) | Enough for sending (about 43 mW average), but overloaded if the LED stayed on (322 mW) | 39 Ω, rated for at least 0.5 W |
| **IR LED** runs from the 5 V pin | On module V2 and V2.1 that pin is only supplied by USB, so no sending on battery | Different LED supply |

About the capacitor: the [TSOP38238 data sheet](https://www.vishay.com/docs/82491/tsop382.pdf) recommends one if there is noise on the supply, but gives no value. Data sheets of related Vishay receivers give [more than 0.1 µF](https://ece-classes.usc.edu/ee459/library/datasheets/tsop322.pdf) or [4.7 µF with 100 Ω](https://webpages.charlotte.edu/~jmconrad/ECGR6090-2004-01/labs/82006.pdf).

### Firmware

- **Learning:** NEC repeat codes (button held down) and signals that are too long for the buffer are stored as if they were valid.
- **RC5 and RC6:** The toggle bit never changes, so a device can mistake a second press for a held button.
- **Carrier:** Signals sent as raw timing always use 38 kHz (Panasonic 37 kHz), even if the original uses another frequency, for example RC5X with 36 kHz.
- **Storage:** The display says "Gespeichert!" (saved) even if writing to flash failed. By calculation, 20 very long signals do not fit into the storage area.
- **Menu:** It waits without a time limit until the select button is released. Together with the button error it freezes.
- **Clean-up:** If a signal has more than 24 groups of pulse lengths, all longer ones are averaged into one wrong value. This is unlikely with normal remotes.

### What I learned

- Check every pin against the data sheet, also for simple parts like buttons and for the exact module version.
- A filter only works if the capacitor is on the correct side of the resistor. Checking the netlist shows this before ordering.
- Calculate the power of a resistor, not only its resistance, and choose standard values.
- Handle error cases in the code: failed writes, incomplete signals, stuck buttons.
- Test each part of the circuit early instead of only reviewing it afterwards.

## Documentation

| Document | Content |
|---|---|
| [Technical foundations](docs/Technical_Foundations_Universal_IR_Remote.md) | IR signals, transmitter, receiver, power supply |
| [Circuit calculations](hardware/schematic/Calculations.md) | LED current, transistor, power, estimated range |
| [Developer guide](docs/README_DEVELOPMENT.md) | Setup, pins, troubleshooting |
| [Schematic files](hardware/schematic/README.md) and [PCB files](hardware/pcb/README.md) | PDF, Gerber, STEP |
| [Component list](hardware/Component_List.xlsx) | All parts, supplier numbers except for resistors and module |
| [Changelog](docs/CHANGELOG.md) | Version history |

## Author

Built by Simon Kreer. More projects are on my [GitHub profile](https://github.com/SimonKreer).

## License

[MIT](LICENSE)
