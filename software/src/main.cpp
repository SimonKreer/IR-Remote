#include <Arduino.h>
#include <IRrecv.h>
#include <IRsend.h>
#include <IRutils.h>
#include <Preferences.h>
#include <U8g2lib.h>
#include <Wire.h>

#include "ir_logic.h"

using irlogic::Command;

#define FIRMWARE_VERSION "0.2.0-dev"

#define PIN_IR_RECV     17
#define PIN_IR_SEND     18

#define PIN_BTN_UP      32
#define PIN_BTN_DOWN    33
#define PIN_BTN_BACK    27
#define PIN_BTN_SELECT  14

#define PIN_OLED_SDA     4
#define PIN_OLED_SCL    15
#define PIN_OLED_RST    16
#define PIN_VEXT_CTRL   21

#define NUM_DEVICES      5
#define NUM_CMDS         4
#define IR_TIMEOUT_MS 15000

struct DeviceProfile {
    char    name[16];
    Command commands[NUM_CMDS];

    bool isUsed() const {
        for (const Command& c : commands) if (!c.isEmpty) return true;
        return false;
    }
};

enum class LearnResult : uint8_t {
    Saved, Timeout, Aborted, Repeat, Overflow, StorageError
};

enum MenuLevel : uint8_t {
    MENU_MAIN,
    MENU_ACTION,
    MENU_LEARN_SELECT,
    MENU_LEARN_WAIT,
    MENU_SEND,
    MENU_DELETE_CONFIRM
};

enum ButtonEvent : uint8_t { BTN_NONE, BTN_UP, BTN_DOWN, BTN_BACK, BTN_SELECT };

static U8G2_SSD1306_128X64_NONAME_F_SW_I2C u8g2(
    U8G2_R0, PIN_OLED_SCL, PIN_OLED_SDA, PIN_OLED_RST);

static IRrecv* irRecv = nullptr;
static IRsend* irSend = nullptr;
static Preferences prefs;

static DeviceProfile profiles[NUM_DEVICES];
static MenuLevel     menuLevel  = MENU_MAIN;
static uint8_t       selDevice  = 0;
static uint8_t       selAction  = 0;
static uint8_t       selSlot    = 0;
static bool          delConfirm = false;

static const char* CMD_NAMES[NUM_CMDS] = {"Power", "Vol+", "Vol-", "OK"};

struct BtnState {
    uint8_t         pin;
    ButtonEvent     event;
    irlogic::Button button;
};

static BtnState btns[] = {
    {PIN_BTN_UP,     BTN_UP,     {}},
    {PIN_BTN_DOWN,   BTN_DOWN,   {}},
    {PIN_BTN_BACK,   BTN_BACK,   {}},
    {PIN_BTN_SELECT, BTN_SELECT, {}},
};

// Returns the number of buttons that read "pressed" at power-up.
uint8_t buttons_init() {
    uint8_t stuck = 0;
    for (auto& b : btns) pinMode(b.pin, INPUT_PULLUP);
    delay(5);
    for (auto& b : btns) {
        bool level = digitalRead(b.pin);
        b.button.begin(level);
        if (!level) stuck++;
    }
    return stuck;
}

ButtonEvent buttons_read() {
    uint32_t now = millis();
    for (auto& b : btns)
        if (b.button.update(digitalRead(b.pin), now)) return b.event;
    return BTN_NONE;
}

static void drawHeader(const char* title) {
    u8g2.setDrawColor(1);
    u8g2.drawBox(0, 0, 128, 14);
    u8g2.setDrawColor(0);
    u8g2.setFont(u8g2_font_6x10_tf);
    u8g2.drawStr(2, 11, title);
    u8g2.setDrawColor(1);
}

void dispMain() {
    u8g2.clearBuffer();
    drawHeader(" Geraete-Liste");
    u8g2.setFont(u8g2_font_6x10_tf);
    for (uint8_t i = 0; i < NUM_DEVICES; i++) {
        char line[22];
        snprintf(line, sizeof(line), "%u: %.15s", i + 1,
                 profiles[i].isUsed() ? profiles[i].name : "[Leer]");
        u8g2.drawStr(8, 21 + i * 10, line);
    }
    u8g2.drawStr(0, 21 + selDevice * 10, ">");
    u8g2.sendBuffer();
}

void dispAction() {
    static const char* act[] = {"Lernen", "Senden", "Loeschen"};
    u8g2.clearBuffer();
    char h[32]; snprintf(h, sizeof(h), " %s", profiles[selDevice].name);
    drawHeader(h);
    u8g2.setFont(u8g2_font_6x10_tf);
    for (uint8_t i = 0; i < 3; i++)
        u8g2.drawStr(8, 25 + i * 13, act[i]);
    u8g2.drawStr(0, 25 + selAction * 13, ">");
    u8g2.sendBuffer();
}

void dispLearnSelect() {
    u8g2.clearBuffer();
    char h[32]; snprintf(h, sizeof(h), " Lernen: %s", profiles[selDevice].name);
    drawHeader(h);
    u8g2.setFont(u8g2_font_6x10_tf);
    for (uint8_t i = 0; i < NUM_CMDS; i++) {
        char line[22];
        snprintf(line, sizeof(line), "%s%s", CMD_NAMES[i],
                 profiles[selDevice].commands[i].isEmpty ? "" : " [OK]");
        u8g2.drawStr(8, 21 + i * 11, line);
    }
    u8g2.drawStr(0, 21 + selSlot * 11, ">");
    u8g2.sendBuffer();
}

void dispLearnWait(const char* slotName) {
    u8g2.clearBuffer();
    drawHeader(" Lernmodus");
    u8g2.setFont(u8g2_font_6x10_tf);
    char l[32]; snprintf(l, sizeof(l), "Slot: %s", slotName);
    u8g2.drawStr(2, 28, l);
    u8g2.drawStr(2, 42, "Warte auf Signal...");
    u8g2.drawStr(2, 55, "(BACK zum Abbrechen)");
    u8g2.sendBuffer();
}

void dispLearnResult(LearnResult result, const char* slotName) {
    const char* title = " Nicht gelernt";
    char        line1[24] = "";
    const char* line2 = "Bitte wiederholen.";
    switch (result) {
        case LearnResult::Saved:
            title = " Gespeichert!";
            snprintf(line1, sizeof(line1), "'%s' gelernt.", slotName);
            line2 = "";
            break;
        case LearnResult::Aborted:
            title = " Abgebrochen";
            snprintf(line1, sizeof(line1), "Lernmodus beendet.");
            line2 = "";
            break;
        case LearnResult::Timeout:
            snprintf(line1, sizeof(line1), "Kein Signal.");
            break;
        case LearnResult::Repeat:
            snprintf(line1, sizeof(line1), "Nur Wiederholcode.");
            line2 = "Taste neu druecken.";
            break;
        case LearnResult::Overflow:
            snprintf(line1, sizeof(line1), "Signal zu lang.");
            line2 = "Nicht unterstuetzt.";
            break;
        case LearnResult::StorageError:
            snprintf(line1, sizeof(line1), "Speicherfehler.");
            line2 = "Altes Signal bleibt.";
            break;
    }
    u8g2.clearBuffer();
    drawHeader(title);
    u8g2.setFont(u8g2_font_6x10_tf);
    u8g2.drawStr(2, 36, line1);
    u8g2.drawStr(2, 50, line2);
    u8g2.sendBuffer();
    delay(1500);
}

void dispSendMode() {
    u8g2.clearBuffer();
    char h[32]; snprintf(h, sizeof(h), " Senden: %s", profiles[selDevice].name);
    drawHeader(h);
    u8g2.setFont(u8g2_font_6x10_tf);
    for (uint8_t i = 0; i < NUM_CMDS; i++) {
        char line[22];
        snprintf(line, sizeof(line), "%s",
                 profiles[selDevice].commands[i].isEmpty
                     ? "(leer)"
                     : CMD_NAMES[i]);
        u8g2.drawStr(8, 21 + i * 11, line);
    }
    u8g2.drawStr(0, 21 + selSlot * 11, ">");
    u8g2.sendBuffer();
}

void dispSendFeedback(const char* name) {
    u8g2.clearBuffer();
    u8g2.drawBox(0, 0, 128, 64);
    u8g2.setDrawColor(0);
    u8g2.setFont(u8g2_font_8x13B_tf);
    uint8_t w = u8g2.getStrWidth(name);
    u8g2.drawStr((128 - w) / 2, 38, name);
    u8g2.sendBuffer();
    delay(200);
    u8g2.setDrawColor(1);
}

void dispDeleteConfirm() {
    u8g2.clearBuffer();
    drawHeader(" Loeschen?");
    u8g2.setFont(u8g2_font_6x10_tf);
    char l[32]; snprintf(l, sizeof(l), "'%s'", profiles[selDevice].name);
    u8g2.drawStr(2, 28, l);
    u8g2.drawStr(2, 41, "wirklich loeschen?");

    if (delConfirm) {
        u8g2.drawBox(8, 50, 28, 12); u8g2.setDrawColor(0);
        u8g2.drawStr(12, 60, "JA");  u8g2.setDrawColor(1);
        u8g2.drawStr(60, 60, "NEIN");
    } else {
        u8g2.drawStr(12, 60, "JA");
        u8g2.drawBox(56, 50, 36, 12); u8g2.setDrawColor(0);
        u8g2.drawStr(60, 60, "NEIN"); u8g2.setDrawColor(1);
    }
    u8g2.sendBuffer();
}

// ---------------------------------------------------------------- storage
// One namespace per device, one key per command. The format is in ir_logic.h.
static uint8_t blob[irlogic::kMaxBlob];

static bool storage_open(uint8_t d, bool readOnly) {
    char ns[12];
    snprintf(ns, sizeof(ns), "ir_dev_%u", d);
    return prefs.begin(ns, readOnly);
}

static void storage_key(uint8_t c, char (&key)[8]) {
    snprintf(key, sizeof(key), "cmd%u", c);
}

void storage_load() {
    for (uint8_t d = 0; d < NUM_DEVICES; d++) {
        snprintf(profiles[d].name, sizeof(profiles[d].name), "Geraet %u", d + 1);
        for (Command& cmd : profiles[d].commands) irlogic::clearCommand(cmd);
        if (!storage_open(d, false)) {
            Serial.printf("[Storage] Geraet %u nicht lesbar.\n", d + 1);
            continue;
        }
        // Firmware before 0.2.0 used other keys and always wrote "used". Free that space.
        if (prefs.isKey("used")) prefs.clear();

        for (uint8_t c = 0; c < NUM_CMDS; c++) {
            char key[8];
            storage_key(c, key);
            if (!prefs.isKey(key)) continue;
            size_t n = prefs.getBytes(key, blob, sizeof(blob));
            if (!irlogic::deserialize(blob, n, profiles[d].commands[c]))
                Serial.printf("[Storage] Geraet %u, %s: Daten beschaedigt.\n", d + 1, CMD_NAMES[c]);
        }
        prefs.end();
    }
}

bool storage_save(uint8_t d, uint8_t c, const Command& cmd) {
    size_t n = irlogic::serialize(cmd, blob, sizeof(blob));
    if (n == 0 || !storage_open(d, false)) return false;
    char key[8];
    storage_key(c, key);
    bool ok = prefs.putBytes(key, blob, n) == n;
    prefs.end();
    Serial.printf("[Storage] Geraet %u, %s: %s\n", d + 1, CMD_NAMES[c], ok ? "gespeichert" : "FEHLER");
    return ok;
}

bool storage_delete(uint8_t d) {
    if (!storage_open(d, false)) return false;
    bool ok = prefs.clear();
    prefs.end();
    Serial.printf("[Storage] Geraet %u: %s\n", d + 1, ok ? "geloescht" : "FEHLER");
    return ok;
}

// ---------------------------------------------------------------- infrared
// These protocols are sent from their decoded value, all others as raw timing.
static bool sendsFromValue(int16_t protocol) {
    switch (protocol) {
        case NEC: case SONY: case SAMSUNG: case RC5: case RC5X: case RC6: return true;
        default: return false;
    }
}

// The receiver removes the carrier, so its frequency cannot be measured.
static uint16_t rawCarrierKHz(int16_t protocol) {
    switch (protocol) {
        case PANASONIC: return 37;  // 36.7 kHz
        case RCMM:      return 36;
        default:        return 38;
    }
}

LearnResult ir_learn(uint8_t d, uint8_t c) {
    static Command        cmd;  // about 600 bytes, not on the stack
    static decode_results res;
    LearnResult           failure = LearnResult::Timeout;

    Serial.printf("\n[IR] Lernmodus: warte %u s auf Signal...\n", IR_TIMEOUT_MS / 1000);
    irRecv->resume();
    const uint32_t start = millis();

    while (millis() - start < IR_TIMEOUT_MS) {
        if (buttons_read() == BTN_BACK) { failure = LearnResult::Aborted; break; }
        if (!irRecv->decode(&res)) { delay(10); continue; }

        // rawbuf[0] is the gap before the signal
        const uint16_t len = res.rawlen > 0 ? res.rawlen - 1 : 0;
        const irlogic::Capture check = irlogic::checkCapture(len, res.overflow, res.repeat);
        if (check != irlogic::Capture::Ok) {
            if (check == irlogic::Capture::Overflow) { failure = LearnResult::Overflow; break; }
            if (check == irlogic::Capture::Repeat) failure = LearnResult::Repeat;
            irRecv->resume();  // keep listening
            continue;
        }

        irlogic::clearCommand(cmd);
        cmd.isEmpty     = false;
        cmd.protocol    = res.decode_type;
        cmd.hasProtocol = sendsFromValue(cmd.protocol);
        cmd.frequency   = rawCarrierKHz(cmd.protocol);
        if (cmd.hasProtocol) {
            cmd.value = res.value;
            cmd.bits  = res.bits;
        } else {
            cmd.rawLen = len;
            for (uint16_t i = 0; i < len; i++) {
                uint32_t us = (uint32_t)res.rawbuf[i + 1] * kRawTick;
                cmd.raw[i]  = us > 0xFFFF ? 0xFFFF : (uint16_t)us;
            }
            irlogic::CleanResult r = irlogic::cleanSignal(cmd.raw, cmd.rawLen);
            Serial.printf("[IR] Bereinigung: %s, %u Laengen, Raster %s (%u us)\n",
                          r.cleaned ? "ja" : "nein, Original behalten", r.levels,
                          r.snapped ? "ja" : "nein", r.unit);
        }
        irRecv->pause();
        Serial.printf("[IR] Empfangen: %s, %u Bit, %u Zeiten\n",
                      typeToString(res.decode_type).c_str(), res.bits, len);

        if (!storage_save(d, c, cmd)) return LearnResult::StorageError;
        profiles[d].commands[c] = cmd;
        return LearnResult::Saved;
    }

    irRecv->pause();
    return failure;
}

void ir_send(Command& cmd) {
    if (cmd.isEmpty) return;

    if (!cmd.hasProtocol) {
        Serial.printf("[IR] Sende Rohdaten: %u Zeiten, %u kHz\n", cmd.rawLen, cmd.frequency);
        irSend->sendRaw(cmd.raw, cmd.rawLen, cmd.frequency);
        return;
    }

    Serial.printf("[IR] Sende %s, 0x%llX, %u Bit\n",
                  typeToString((decode_type_t)cmd.protocol).c_str(), cmd.value, cmd.bits);
    switch (cmd.protocol) {
        case NEC:     irSend->sendNEC(cmd.value, cmd.bits);     break;
        case SONY:    irSend->sendSony(cmd.value, cmd.bits);    break;
        case SAMSUNG: irSend->sendSAMSUNG(cmd.value, cmd.bits); break;
        // RC5 and RC6 flip one bit per key press. Without that, the receiving
        // device takes a second press for a button that is still being held.
        case RC5:
        case RC5X:
            cmd.value = irSend->toggleRC5(cmd.value);
            irSend->sendRC5(cmd.value, cmd.bits);
            break;
        case RC6:
            cmd.value = irSend->toggleRC6(cmd.value, cmd.bits);
            irSend->sendRC6(cmd.value, cmd.bits);
            break;
        default: break;
    }
}

static uint8_t cycleUp(uint8_t v, uint8_t n)   { return v == 0 ? n - 1 : v - 1; }
static uint8_t cycleDown(uint8_t v, uint8_t n) { return (v + 1) % n; }

void menu_update(ButtonEvent ev) {
    if (ev == BTN_NONE) return;

    switch (menuLevel) {

    case MENU_MAIN:
        if (ev == BTN_UP)     { selDevice = cycleUp(selDevice, NUM_DEVICES);   dispMain(); }
        if (ev == BTN_DOWN)   { selDevice = cycleDown(selDevice, NUM_DEVICES); dispMain(); }
        if (ev == BTN_SELECT) {
            selAction = 0;
            menuLevel = MENU_ACTION;
            dispAction();
        }
        break;

    case MENU_ACTION:
        if (ev == BTN_UP)   { selAction = cycleUp(selAction, 3);   dispAction(); }
        if (ev == BTN_DOWN) { selAction = cycleDown(selAction, 3); dispAction(); }
        if (ev == BTN_BACK) { menuLevel = MENU_MAIN; dispMain(); }
        if (ev == BTN_SELECT) {
            if (selAction == 0) {
                selSlot = 0; menuLevel = MENU_LEARN_SELECT; dispLearnSelect();
            } else if (selAction == 1) {
                selSlot = 0; menuLevel = MENU_SEND; dispSendMode();
            } else {
                delConfirm = false; menuLevel = MENU_DELETE_CONFIRM; dispDeleteConfirm();
            }
        }
        break;

    case MENU_LEARN_SELECT:
        if (ev == BTN_UP)   { selSlot = cycleUp(selSlot, NUM_CMDS);   dispLearnSelect(); }
        if (ev == BTN_DOWN) { selSlot = cycleDown(selSlot, NUM_CMDS); dispLearnSelect(); }
        if (ev == BTN_BACK) { menuLevel = MENU_ACTION; dispAction(); }
        if (ev == BTN_SELECT) {
            menuLevel = MENU_LEARN_WAIT;
            dispLearnWait(CMD_NAMES[selSlot]);
            dispLearnResult(ir_learn(selDevice, selSlot), CMD_NAMES[selSlot]);
            menuLevel = MENU_LEARN_SELECT;
            dispLearnSelect();
        }
        break;

    case MENU_SEND:
        if (ev == BTN_UP)   { selSlot = cycleUp(selSlot, NUM_CMDS);   dispSendMode(); }
        if (ev == BTN_DOWN) { selSlot = cycleDown(selSlot, NUM_CMDS); dispSendMode(); }
        if (ev == BTN_BACK) { menuLevel = MENU_ACTION; dispAction(); }
        if (ev == BTN_SELECT) {
            if (!profiles[selDevice].commands[selSlot].isEmpty) {
                ir_send(profiles[selDevice].commands[selSlot]);
                dispSendFeedback(CMD_NAMES[selSlot]);
                dispSendMode();
            }
        }
        break;

    case MENU_DELETE_CONFIRM:
        if (ev == BTN_UP || ev == BTN_DOWN) { delConfirm = !delConfirm; dispDeleteConfirm(); }
        if (ev == BTN_BACK)  { menuLevel = MENU_ACTION; dispAction(); }
        if (ev == BTN_SELECT) {
            if (delConfirm) {
                if (storage_delete(selDevice))
                    for (Command& cmd : profiles[selDevice].commands) irlogic::clearCommand(cmd);
            }
            menuLevel = MENU_MAIN; dispMain();
        }
        break;

    default: break;
    }
}

static void dispStartup(const char* line) {
    u8g2.clearBuffer();
    u8g2.setFont(u8g2_font_6x10_tf);
    u8g2.drawStr(14, 25, "IR-Fernbedienung");
    u8g2.drawStr(14, 38, FIRMWARE_VERSION);
    u8g2.drawStr(2, 55, line);
    u8g2.sendBuffer();
}

void setup() {
    Serial.begin(115200);
    delay(300);
    Serial.println(F("\n[Main] IR-Fernbedienung " FIRMWARE_VERSION));

#ifdef HELTEC_VEXT_ON
    // Module V2/V2.1: GPIO 21 low switches on Vext, which powers the display.
    // Read the warning in platformio.ini first.
    pinMode(PIN_VEXT_CTRL, OUTPUT);
    digitalWrite(PIN_VEXT_CTRL, LOW);
    delay(50);
#endif

    u8g2.begin();
    uint8_t stuck = buttons_init();
    if (stuck > 0) {
        Serial.printf("[Main] %u Taster lesen dauerhaft LOW, siehe Known Issues im README\n", stuck);
        char line[24];
        snprintf(line, sizeof(line), "%u Taster klemmen!", stuck);
        dispStartup(line);
        delay(3000);
    } else {
        dispStartup("Initialisiert...");
        delay(1000);
    }

    irRecv = new IRrecv(PIN_IR_RECV, irlogic::kMaxRawLen + 1, 15, true);
    irRecv->setUnknownThreshold(irlogic::kMinRawLen);
    irRecv->enableIRIn();
    irRecv->pause();  // only listen while learning

    irSend = new IRsend(PIN_IR_SEND);
    irSend->begin();

    storage_load();
    dispMain();
    Serial.println(F("[Main] Bereit."));
}

void loop() {
    menu_update(buttons_read());
    delay(5);
}
