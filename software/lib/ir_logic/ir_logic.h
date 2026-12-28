// Hardware-independent logic of the IR remote.
// No Arduino includes here, so the same code runs on the ESP32 and in the PC tests.
#pragma once
#include <stddef.h>
#include <stdint.h>

namespace irlogic {

constexpr uint16_t kMaxRawLen  = 300;
constexpr uint8_t  kMaxLevels  = 24;
constexpr uint16_t kMinRawLen  = 11;  // shorter captures are treated as noise
constexpr uint32_t kDebounceMs = 20;

// ---------------------------------------------------------------- command
struct Command {
    bool     isEmpty;
    bool     hasProtocol;
    int16_t  protocol;   // decode_type_t of IRremoteESP8266
    uint16_t bits;
    uint64_t value;
    uint16_t frequency;  // carrier in kHz, only used for raw signals
    uint16_t rawLen;     // 0 = no raw data
    uint16_t raw[kMaxRawLen];
};

void clearCommand(Command& cmd);

// ---------------------------------------------------------------- capture check
enum class Capture : uint8_t { Ok, Repeat, Overflow, TooShort };

Capture checkCapture(uint16_t rawLen, bool overflow, bool repeat);

// ---------------------------------------------------------------- clean-up
struct CleanResult {
    bool     cleaned;  // false: signal was left exactly as received
    bool     snapped;  // true: all lengths are multiples of the shortest one
    uint8_t  levels;   // number of distinct pulse lengths found
    uint16_t unit;     // shortest length in µs
};

CleanResult cleanSignal(uint16_t* raw, uint16_t len);

// ---------------------------------------------------------------- storage format
// Header (20 bytes), raw data (2 bytes each), CRC-16. Little endian.
constexpr size_t kHeaderSize = 20;
constexpr size_t kMaxBlob    = kHeaderSize + 2 * kMaxRawLen + 2;

// Returns the number of bytes written, 0 on error.
size_t serialize(const Command& cmd, uint8_t* buf, size_t size);
// Returns false and leaves cmd empty if the data is damaged.
bool deserialize(const uint8_t* buf, size_t size, Command& cmd);

// ---------------------------------------------------------------- buttons
// Reports each press exactly once. Pins are active low.
class Button {
public:
    void begin(bool level);
    bool update(bool level, uint32_t now);

private:
    bool     last_    = true;
    bool     stable_  = true;
    uint32_t changed_ = 0;
};

}  // namespace irlogic
