# Schematic

This folder contains all schematic diagrams and documentation for the IR remote project.

## Files

### IR_Remote_Schematic.pdf
The complete electrical schematic.
- Created: 13.04.2026, Updated: 04.05.2026
- Shows the interconnection of Heltec HTIT-WB32 with IR transmitter (TSAL6200) and receiver (TSOP38238).
- Board V1.0 has [known issues](../../README.md#known-issues-and-lessons-learned).

### Calculations.md
Documentation of technical calculations.
- LED current of the TSAL6200: about 93 mA with the schematic values, not measured. R1 and R2 have not been checked on the device.
- Saturation of the 2N2222A transistor, power, estimated range.
- Supply of the TSOP38238 IR receiver.

### Datasheets
- [TSAL6200](https://www.vishay.com/docs/81010/tsal6200.pdf): IR transmitter LED (Vishay)
- [TSOP38238](https://www.vishay.com/docs/82491/tsop382.pdf): IR receiver module (Vishay)
- [2N2222A](https://pf.unikeyic.com/datasheet/c0/fb/11b9/c0fb11b92505fc039e4b3df3da3aa2d5.pdf): NPN transistor (YFW), LCSC part C41382602
- [ZX-QC66-7.5TP](https://www.lcsc.com/datasheet/lcsc_datasheet_2307241150_Megastar-ZX-QC66-7-5TP_C7470157.pdf): push button (Megastar)
- [WiFi Kit 32](https://resource.heltec.cn/download/WiFi_Kit_32/): pinouts and schematics of versions V1, V2 and V2.1 (Heltec)
