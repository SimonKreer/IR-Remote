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
  └── src/main.cpp           # complete firmware
```

### GPIO Pin Assignment

The pins are defined at the top of `src/main.cpp` and match the schematic:

| Component | ESP32 Pin |
|-----------|-----------|
| IR receiver (TSOP38238) | GPIO 17 |
| IR transmitter (via 2N2222A) | GPIO 18 |
| Buttons up / down / back / select | GPIO 32 / 33 / 27 / 14 |
| OLED SDA / SCL / reset | GPIO 4 / 15 / 16 |

### Troubleshooting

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
