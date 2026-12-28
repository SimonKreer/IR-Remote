# Developer Guide

## Setup with PlatformIO

### Requirements
- **VS Code** or compatible IDE
- **PlatformIO Extension** for VS Code
- **Python 3.6+** (required by PlatformIO)
- **ESP32 USB Drivers** (CP2102 on module V2.1, other versions may differ)

### Installation

1. **Install VS Code Extension**
   - Open VS Code
   - Go to Extensions (Ctrl+Shift+X)
   - Search for "PlatformIO"
   - Click "Install"

2. **Open Project**
   ```bash
   git clone https://github.com/SimonKreer/IR-Remote.git
   cd IR-Remote/software
   # Open the folder in VS Code
   ```

3. **Select Board** (if not the Heltec WiFi Kit 32)
   - Open `platformio.ini`
   - Change `board = heltec_wifi_kit_32` to your board
   - Save
   - The WiFi Kit 32 **V3** has a different chip (ESP32-S3) and different pins and does not fit this board

### Build and Upload

**Option 1: Via UI**
- Click "PlatformIO" icon (ant) in the left sidebar
- Select "Build" to compile
- Select "Upload" to transfer to board

**Option 2: Via Terminal**
```bash
# Compile
pio run

# Compile and upload
pio run -t upload

# Open serial monitor
pio device monitor
```

### File Structure

```
software/
  ├── platformio.ini         # board, libraries
  ├── src/main.cpp           # menu, display, IR, flash storage
  ├── lib/ir_logic/          # logic without hardware access
  └── test/test_ir_logic/    # PC tests for that logic
```

### Tests on the PC

```bash
pio test -e native
```

The tests cover the clean-up of raw signals, the storage format, the check of received signals and the button debouncing. They use generated signals, not recordings, and need a C++ compiler on the PC. The firmware as a whole has **not been tested on the device yet**, see [Device_Test.md](Device_Test.md).

### GPIO Pin Assignment

The pins are defined at the top of `src/main.cpp` and match the schematic:

| Component | ESP32 Pin |
|-----------|-----------|
| IR receiver (TSOP38238) | GPIO 17 |
| IR transmitter (via 2N2222A) | GPIO 18 |
| Buttons up / down / back / select | GPIO 32 / 33 / 27 / 14 |
| OLED SDA / SCL / reset | GPIO 4 / 15 / 16 |

### Storage

Each command is one entry in the ESP32's NVS flash: 20 bytes header, the raw timing if needed, and a checksum. The format is defined in `lib/ir_logic/ir_logic.h`. Signals stored by firmware before 0.2.0 are deleted at the first start and must be learned again.

### Troubleshooting

**Display stays dark, or "Taster klemmen!" (buttons stuck) appears**
- See [Known issues](../README.md#known-issues-and-lessons-learned): button wiring and Vext on module V2/V2.1

**Error: "Board not found"**
- Check USB connection
- Install correct USB driver for your board
- Restart VS Code

**Compilation errors**
- Check C++ syntax
- Ensure all includes are correct
- Read error messages carefully

**Upload fails**
- Try different USB port
- Restart ESP32 board (disconnect briefly)
- Set a lower `upload_speed` in `platformio.ini`

### Further Resources

- [PlatformIO Documentation](https://docs.platformio.org/)
- [ESP32 Documentation](https://docs.espressif.com/projects/esp-idf/en/latest/)
- [Arduino Reference](https://www.arduino.cc/reference/en/)
