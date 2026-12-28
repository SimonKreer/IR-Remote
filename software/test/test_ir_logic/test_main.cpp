// PC tests: pio test -e native
// All signals here are generated, none were recorded on the device.
#include <string.h>
#include <unity.h>

#include "ir_logic.h"

using namespace irlogic;

void setUp() {}
void tearDown() {}

static uint32_t seed = 1;
static int jitter(int range) {  // -range..range, reproducible
    seed = seed * 1103515245u + 12345u;
    return (int)((seed >> 16) % (2 * range + 1)) - range;
}

// NEC frame: 9 ms mark, 4.5 ms space, 32 bits, stop mark = 67 lengths.
// markError models an IR receiver that makes marks longer and spaces shorter.
static uint16_t necFrame(uint32_t data, uint16_t* out, int noise, int markError) {
    uint16_t n = 0;
    auto add = [&](int us) {
        int error = (n % 2 == 0) ? markError : -markError;
        out[n++] = (uint16_t)(us + error + (noise ? jitter(noise) : 0));
    };
    add(9000); add(4500);
    for (int i = 31; i >= 0; i--) { add(562); add((data >> i) & 1 ? 1687 : 562); }
    add(562);
    return n;
}

static uint32_t necDecode(const uint16_t* raw) {
    uint32_t v = 0;
    for (int i = 0; i < 32; i++) v = (v << 1) | (raw[3 + 2 * i] > 1100 ? 1u : 0u);
    return v;
}

static void test_nec_is_cleaned_and_keeps_its_data() {
    for (uint32_t run = 0; run < 500; run++) {
        uint32_t data = 0x20DF10EFu ^ (run * 2654435761u);
        uint16_t raw[kMaxRawLen];
        uint16_t n = necFrame(data, raw, 25, 30);
        TEST_ASSERT_EQUAL_UINT16(67, n);
        CleanResult r = cleanSignal(raw, n);
        TEST_ASSERT_TRUE(r.cleaned);
        TEST_ASSERT_EQUAL_HEX32(data, necDecode(raw));
        for (uint16_t i = 0; i < n; i++) {
            int ideal = i == 0 ? 9000 : i == 1 ? 4500 : raw[i] > 1100 ? 1687 : 562;
            TEST_ASSERT_INT_WITHIN(ideal / 10, ideal, raw[i]);
        }
    }
}

static void test_ideal_nec_snaps_to_grid() {
    uint16_t raw[kMaxRawLen];
    uint16_t n = necFrame(0x20DF10EF, raw, 0, 0);
    CleanResult r = cleanSignal(raw, n);
    TEST_ASSERT_TRUE(r.snapped);
    TEST_ASSERT_EQUAL_UINT8(4, r.levels);
    TEST_ASSERT_EQUAL_UINT16(562, r.unit);
    for (uint16_t i = 0; i < n; i++) TEST_ASSERT_EQUAL_UINT16(0, raw[i] % 562);
}

static void test_no_grid_uses_level_means() {
    uint16_t raw[] = {500, 710, 510, 700, 490, 1230, 500};
    CleanResult r = cleanSignal(raw, 7);
    TEST_ASSERT_TRUE(r.cleaned);
    TEST_ASSERT_FALSE(r.snapped);
    uint16_t expected[] = {500, 705, 500, 705, 500, 1230, 500};
    TEST_ASSERT_EQUAL_UINT16_ARRAY(expected, raw, 7);
}

static void test_too_many_levels_leaves_signal_unchanged() {
    uint16_t raw[kMaxLevels + 1], before[kMaxLevels + 1];
    float v = 60;
    for (auto& x : raw) { x = (uint16_t)v; v *= 1.3f; }
    memcpy(before, raw, sizeof(raw));
    TEST_ASSERT_FALSE(cleanSignal(raw, kMaxLevels + 1).cleaned);
    TEST_ASSERT_EQUAL_UINT16_ARRAY(before, raw, kMaxLevels + 1);
}

static void test_merged_levels_leave_signal_unchanged() {
    uint16_t raw[] = {400, 440, 480, 530, 580, 640, 700}, before[7];
    memcpy(before, raw, sizeof(raw));
    TEST_ASSERT_FALSE(cleanSignal(raw, 7).cleaned);
    TEST_ASSERT_EQUAL_UINT16_ARRAY(before, raw, 7);
}

static void test_clean_edge_cases() {
    uint16_t zero[] = {0, 500, 500};
    TEST_ASSERT_FALSE(cleanSignal(zero, 3).cleaned);
    TEST_ASSERT_FALSE(cleanSignal(zero, 0).cleaned);
    uint16_t big[kMaxRawLen];
    for (auto& x : big) x = 65535;
    TEST_ASSERT_TRUE(cleanSignal(big, kMaxRawLen).cleaned);
    TEST_ASSERT_EQUAL_UINT16(65535, big[299]);
}

static void test_capture_check() {
    TEST_ASSERT_TRUE(checkCapture(67, false, false) == Capture::Ok);
    TEST_ASSERT_TRUE(checkCapture(3, false, true) == Capture::Repeat);
    TEST_ASSERT_TRUE(checkCapture(299, true, false) == Capture::Overflow);
    TEST_ASSERT_TRUE(checkCapture(301, false, false) == Capture::Overflow);
    TEST_ASSERT_TRUE(checkCapture(5, false, false) == Capture::TooShort);
}

static Command rawCommand(uint16_t len) {
    Command c;
    clearCommand(c);
    c.isEmpty = false;
    c.frequency = 36;
    c.rawLen = len;
    for (uint16_t i = 0; i < len; i++) c.raw[i] = (uint16_t)(500 + 217 * i);
    return c;
}

static void test_storage_round_trip() {
    uint8_t buf[kMaxBlob];
    Command back;

    Command c = rawCommand(kMaxRawLen);
    TEST_ASSERT_EQUAL_size_t(kMaxBlob, serialize(c, buf, sizeof(buf)));
    TEST_ASSERT_TRUE(deserialize(buf, kMaxBlob, back));
    TEST_ASSERT_FALSE(back.isEmpty);
    TEST_ASSERT_FALSE(back.hasProtocol);
    TEST_ASSERT_EQUAL_UINT16(36, back.frequency);
    TEST_ASSERT_EQUAL_UINT16(kMaxRawLen, back.rawLen);
    TEST_ASSERT_EQUAL_UINT16_ARRAY(c.raw, back.raw, kMaxRawLen);

    clearCommand(c);
    c.isEmpty = false; c.hasProtocol = true; c.protocol = -1; c.bits = 48;
    c.value = 0xFEDCBA9876543210ull;
    size_t n = serialize(c, buf, sizeof(buf));
    TEST_ASSERT_EQUAL_size_t(kHeaderSize + 2, n);
    TEST_ASSERT_TRUE(deserialize(buf, n, back));
    TEST_ASSERT_TRUE(back.hasProtocol);
    TEST_ASSERT_EQUAL_INT16(-1, back.protocol);
    TEST_ASSERT_EQUAL_UINT16(48, back.bits);
    TEST_ASSERT_TRUE(back.value == 0xFEDCBA9876543210ull);
}

static void test_storage_detects_damage() {
    uint8_t buf[kMaxBlob];
    Command back;
    size_t n = serialize(rawCommand(67), buf, sizeof(buf));
    for (size_t i = 0; i < n; i++) {
        buf[i] ^= 0x10;
        TEST_ASSERT_FALSE(deserialize(buf, n, back));
        TEST_ASSERT_TRUE(back.isEmpty);
        buf[i] ^= 0x10;
    }
    for (size_t k = 0; k < n; k++) TEST_ASSERT_FALSE(deserialize(buf, k, back));
}

static void test_storage_rejects_invalid_commands() {
    uint8_t buf[kMaxBlob];
    Command c;
    clearCommand(c);
    TEST_ASSERT_EQUAL_size_t(0, serialize(c, buf, sizeof(buf)));
    c.isEmpty = false;
    TEST_ASSERT_EQUAL_size_t(0, serialize(c, buf, sizeof(buf)));
    TEST_ASSERT_EQUAL_size_t(0, serialize(rawCommand(67), buf, 50));
}

static void test_button_debounce() {
    Button b;
    b.begin(true);
    TEST_ASSERT_FALSE(b.update(false, 100));
    TEST_ASSERT_FALSE(b.update(true, 105));   // bouncing
    TEST_ASSERT_FALSE(b.update(false, 110));
    TEST_ASSERT_FALSE(b.update(false, 129));
    TEST_ASSERT_TRUE(b.update(false, 130));
    TEST_ASSERT_FALSE(b.update(false, 5000)); // held: only one event
    TEST_ASSERT_FALSE(b.update(true, 5001));
    TEST_ASSERT_FALSE(b.update(true, 5030));
    TEST_ASSERT_FALSE(b.update(false, 5040));
    TEST_ASSERT_TRUE(b.update(false, 5060));
}

static void test_button_stuck_low_and_timer_overflow() {
    Button b;
    b.begin(false);  // shorted to ground since power-up: no event, no blocking
    for (uint32_t t = 0; t < 1000; t += 5) TEST_ASSERT_FALSE(b.update(false, t));
    b.begin(true);
    TEST_ASSERT_FALSE(b.update(false, 0xFFFFFFF8u));
    TEST_ASSERT_TRUE(b.update(false, 0x0000000Cu));
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_nec_is_cleaned_and_keeps_its_data);
    RUN_TEST(test_ideal_nec_snaps_to_grid);
    RUN_TEST(test_no_grid_uses_level_means);
    RUN_TEST(test_too_many_levels_leaves_signal_unchanged);
    RUN_TEST(test_merged_levels_leave_signal_unchanged);
    RUN_TEST(test_clean_edge_cases);
    RUN_TEST(test_capture_check);
    RUN_TEST(test_storage_round_trip);
    RUN_TEST(test_storage_detects_damage);
    RUN_TEST(test_storage_rejects_invalid_commands);
    RUN_TEST(test_button_debounce);
    RUN_TEST(test_button_stuck_low_and_timer_overflow);
    return UNITY_END();
}
