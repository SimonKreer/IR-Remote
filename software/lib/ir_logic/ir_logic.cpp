#include "ir_logic.h"

#include <math.h>
#include <string.h>

namespace irlogic {

namespace {
constexpr float kNewLevelRatio = 1.20f;  // gap between two neighbouring levels
constexpr float kMaxLevelWidth = 1.50f;  // longest / shortest value within one level
constexpr float kGridTolerance = 0.15f;  // allowed distance from a whole multiple
constexpr uint16_t kMinUnit    = 50;     // µs

constexpr uint8_t kMagic         = 0x49;
constexpr uint8_t kFormatVersion = 1;
constexpr uint8_t kFlagProtocol  = 0x01;

struct Level {
    uint32_t sum;
    uint16_t count;
    uint16_t low;
    uint16_t high;
    uint16_t mean;
};

void put(uint8_t*& p, uint64_t v, uint8_t bytes) {
    for (uint8_t i = 0; i < bytes; i++) *p++ = (uint8_t)(v >> (8 * i));
}

uint64_t get(const uint8_t*& p, uint8_t bytes) {
    uint64_t v = 0;
    for (uint8_t i = 0; i < bytes; i++) v |= (uint64_t)*p++ << (8 * i);
    return v;
}

uint16_t crc16(const uint8_t* data, size_t len) {  // CRC-16/CCITT-FALSE
    uint16_t crc = 0xFFFF;
    while (len--) {
        crc ^= (uint16_t)(*data++ << 8);
        for (uint8_t i = 0; i < 8; i++)
            crc = (crc & 0x8000) ? (uint16_t)((crc << 1) ^ 0x1021) : (uint16_t)(crc << 1);
    }
    return crc;
}
}  // namespace

void clearCommand(Command& cmd) {
    memset(&cmd, 0, sizeof(cmd));
    cmd.isEmpty   = true;
    cmd.frequency = 38;
}

Capture checkCapture(uint16_t rawLen, bool overflow, bool repeat) {
    if (overflow || rawLen > kMaxRawLen) return Capture::Overflow;
    if (repeat) return Capture::Repeat;
    if (rawLen < kMinRawLen) return Capture::TooShort;
    return Capture::Ok;
}

CleanResult cleanSignal(uint16_t* raw, uint16_t len) {
    CleanResult result = {false, false, 0, 0};
    if (len < 3 || len > kMaxRawLen) return result;

    uint16_t sorted[kMaxRawLen];
    memcpy(sorted, raw, len * sizeof(uint16_t));
    for (uint16_t i = 1; i < len; i++) {
        uint16_t key = sorted[i];
        uint16_t j   = i;
        while (j > 0 && sorted[j - 1] > key) { sorted[j] = sorted[j - 1]; j--; }
        sorted[j] = key;
    }
    if (sorted[0] == 0) return result;

    // Start a new level wherever two neighbouring lengths differ by more than 20 %.
    Level   levels[kMaxLevels];
    uint8_t n = 0;
    for (uint16_t i = 0; i < len; i++) {
        uint16_t v = sorted[i];
        if (i == 0 || (float)v / sorted[i - 1] > kNewLevelRatio) {
            if (n == kMaxLevels) return result;  // no clear structure: keep the original
            levels[n++] = {v, 1, v, v, 0};
        } else {
            Level& level = levels[n - 1];
            level.sum += v;
            level.count++;
            level.high = v;
        }
    }
    for (uint8_t i = 0; i < n; i++) {
        // A very wide level means that different lengths ran into each other.
        if ((float)levels[i].high / levels[i].low > kMaxLevelWidth) return result;
        levels[i].mean = (uint16_t)((levels[i].sum + levels[i].count / 2) / levels[i].count);
    }

    const uint16_t unit = levels[0].mean;
    bool snap = unit >= kMinUnit;
    for (uint8_t i = 1; i < n && snap; i++) {
        float ratio = (float)levels[i].mean / unit;
        float multiple = roundf(ratio);
        if (fabsf(ratio - multiple) > kGridTolerance || multiple * unit > 65535.0f) snap = false;
    }

    for (uint16_t i = 0; i < len; i++) {
        for (uint8_t c = 0; c < n; c++) {
            if (raw[i] < levels[c].low || raw[i] > levels[c].high) continue;
            uint16_t mean = levels[c].mean;
            raw[i] = snap ? (uint16_t)(roundf((float)mean / unit) * unit) : mean;
            break;
        }
    }

    result.cleaned = true;
    result.snapped = snap;
    result.levels  = n;
    result.unit    = unit;
    return result;
}

size_t serialize(const Command& cmd, uint8_t* buf, size_t size) {
    if (cmd.isEmpty || cmd.rawLen > kMaxRawLen) return 0;
    if (!cmd.hasProtocol && cmd.rawLen == 0) return 0;
    const size_t total = kHeaderSize + 2u * cmd.rawLen + 2;
    if (size < total) return 0;

    uint8_t* p = buf;
    put(p, kMagic, 1);
    put(p, kFormatVersion, 1);
    put(p, cmd.hasProtocol ? kFlagProtocol : 0, 1);
    put(p, 0, 1);
    put(p, (uint16_t)cmd.protocol, 2);
    put(p, cmd.bits, 2);
    put(p, cmd.value, 8);
    put(p, cmd.frequency, 2);
    put(p, cmd.rawLen, 2);
    for (uint16_t i = 0; i < cmd.rawLen; i++) put(p, cmd.raw[i], 2);
    put(p, crc16(buf, total - 2), 2);
    return total;
}

bool deserialize(const uint8_t* buf, size_t size, Command& cmd) {
    clearCommand(cmd);
    if (size < kHeaderSize + 2 || size > kMaxBlob) return false;
    if (buf[0] != kMagic || buf[1] != kFormatVersion) return false;
    const uint8_t* p = buf + size - 2;
    if (get(p, 2) != crc16(buf, size - 2)) return false;

    p = buf + 18;
    const uint16_t rawLen = (uint16_t)get(p, 2);
    if (size != kHeaderSize + 2u * rawLen + 2) return false;

    p = buf + 4;
    cmd.hasProtocol = buf[2] & kFlagProtocol;
    cmd.protocol    = (int16_t)get(p, 2);
    cmd.bits        = (uint16_t)get(p, 2);
    cmd.value       = get(p, 8);
    cmd.frequency   = (uint16_t)get(p, 2);
    cmd.rawLen      = rawLen;
    p += 2;
    for (uint16_t i = 0; i < rawLen; i++) cmd.raw[i] = (uint16_t)get(p, 2);
    cmd.isEmpty = false;
    return true;
}

void Button::begin(bool level) {
    last_ = stable_ = level;
    changed_ = 0;
}

bool Button::update(bool level, uint32_t now) {
    if (level != last_) { last_ = level; changed_ = now; }
    if (level == stable_ || now - changed_ < kDebounceMs) return false;
    stable_ = level;
    return !level;
}

}  // namespace irlogic
