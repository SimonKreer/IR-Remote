# Device Test of Firmware 0.2.0-dev

Status: **not done yet.** The firmware compiles and passes its PC tests, but it has not run on the device. The test takes about 10 minutes.

**The first start deletes all signals learned with older firmware.** The backup in step 2 makes it possible to go back.

You need the remote, a USB data cable, an original remote with its device, a multimeter and a PC with [PlatformIO](https://platformio.org/).

## Steps

1. **Without power:** Read the label of the second module pin on the left (USB at the top): `5V` means module V1, `3V3` means V2. Measure R1 and R2. The schematic says 470 Ω and 37 Ω.
2. Connect the remote by USB. In the folder `software`, save the old flash content (replace `PORT`, for example with `/dev/ttyUSB0`). Continue only if this works:
   ```bash
   pio pkg exec -p tool-esptool -- esptool --port PORT read-flash 0 ALL flash-backup.bin
   ```
   To go back later: `pio pkg exec -p tool-esptool -- esptool --port PORT write-flash 0 flash-backup.bin`. Do not commit the backup.
3. Flash the firmware:
   ```bash
   pio run -t upload --upload-port PORT
   ```
4. Go through the table.

| # | Action | Expected | Result |
|---|---|---|---|
| 1 | Start | `0.2.0-dev`, then five entries `[Leer]` (empty). No `Taster klemmen!` (buttons stuck) | |
| 2 | Press each of the four buttons | Every press counts exactly once | |
| 3 | Device 1, `Lernen` (learn), Power, press the original button briefly | `Gespeichert!` (saved) | |
| 4 | Device 1, `Senden` (send), Power, twice with 3 s in between | The device reacts both times | |
| 5 | Unplug for 5 s, plug in, send again | The signal is still stored | |
| 6 | Device 1, `Loeschen` (delete), `JA` (yes) | The entry is `[Leer]` again | |

The test is passed if all six rows work.

## Write down

| | Value |
|---|---|
| Date | |
| Module version | |
| R1, R2 measured | |
| Which resistor was replaced | |
| Brand of the original remote | |

Afterwards, enter the results here and update the status in the [README](../README.md), the [developer guide](README_DEVELOPMENT.md) and the [changelog](CHANGELOG.md).
