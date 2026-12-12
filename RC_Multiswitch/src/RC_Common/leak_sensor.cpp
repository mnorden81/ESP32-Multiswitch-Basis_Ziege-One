// leak_sensor.cpp - RC_Common, siehe leak_sensor.h
#include "leak_sensor.h"

void leakSanitize(LeakConfig& c) {
    if (c.mode > 1) c.mode = 0;
    if (c.alarmSec < 1 || c.alarmSec > 30) c.alarmSec = LEAK_DEFAULT.alarmSec;
    if (c.teleId > 31) c.teleId = LEAK_DEFAULT.teleId;
    if (c.thr >= LEAK_THR_COUNT) c.thr = LEAK_DEFAULT.thr;
}

#ifdef ARDUINO
#include <Arduino.h>
#include "CRSF_ESP32/crsf_esp32.h"

static const LeakConfig* s_cfg = &LEAK_DEFAULT;
static bool     s_active = false;
static uint8_t  s_rx = 0, s_tx = 0;
static bool     s_charging = false;
static unsigned long s_start = 0;
static bool     s_wet = false, s_alarm = false;
static uint8_t  s_wetCnt = 0, s_dryCnt = 0;
static int32_t  s_mv = -1;
static uint32_t s_alarms = 0;
static unsigned long s_testUntil = 0;

static constexpr unsigned long LEAK_INTERVAL_MS = 1000;

static bool isAdc1(uint8_t pin) {
#if defined(CONFIG_IDF_TARGET_ESP32S3)
    return pin >= 1 && pin <= 10;
#elif defined(CONFIG_IDF_TARGET_ESP32C3)
    return pin <= 4;
#elif defined(CONFIG_IDF_TARGET_ESP32)
    return pin >= 32 && pin <= 39;
#else
    return false;
#endif
}

void leakUseConfig(const LeakConfig* cfg) { s_cfg = cfg ? cfg : &LEAK_DEFAULT; }

void leakInit(uint8_t rx, uint8_t tx) {
    s_rx = rx; s_tx = tx; s_active = true;
    pinMode(s_tx, OUTPUT); digitalWrite(s_tx, LOW);
    pinMode(s_rx, OUTPUT); digitalWrite(s_rx, LOW);
    s_start = millis();
}

void leakUpdate() {
    if (!s_active) return;
    unsigned long now = millis();
    if (!s_charging) {
        if (now - s_start < LEAK_INTERVAL_MS) return;
        s_start = now;
        s_charging = true;
        if (s_cfg->mode == 1) {           // TX als VCC
            pinMode(s_rx, INPUT);
            digitalWrite(s_tx, HIGH);
        } else {                          // ohne VCC: interner Pull-up
            digitalWrite(s_tx, LOW);
            pinMode(s_rx, INPUT_PULLUP);
        }
        return;
    }
    if (now - s_start < (s_cfg->mode == 1 ? 250UL : 50UL)) return;
    s_charging = false;
    bool low = digitalRead(s_rx) == LOW;
    s_mv = isAdc1(s_rx) ? (int32_t)analogReadMilliVolts(s_rx) : -1;
    int32_t thrMv = leakThrMilliVolts(s_cfg->thr);   // 1.8.1: Spannungsschwelle
    s_wet = (s_mv >= 0 && thrMv > 0) ? (s_mv < thrMv) : low;
    digitalWrite(s_tx, LOW);
    pinMode(s_rx, OUTPUT);
    digitalWrite(s_rx, LOW);              // Fuehler spannungslos

    if (s_wet) { s_dryCnt = 0; if (s_wetCnt < 255) s_wetCnt++; }
    else       { s_wetCnt = 0; if (s_dryCnt < 255) s_dryCnt++; }
    if (!s_alarm && s_wetCnt >= s_cfg->alarmSec) {
        s_alarm = true; s_alarms++;
        Serial.println("LECK-ALARM: Wasser am Fuehler");
    } else if (s_alarm && s_dryCnt >= s_cfg->alarmSec) {
        s_alarm = false;
        Serial.println("Leck-Alarm vorbei");
    }
}

bool leakTestActive() { return s_testUntil && (long)(s_testUntil - millis()) > 0; }
void leakTest(uint32_t ms) { s_testUntil = ms ? millis() + ms : 0; }

void leakTelemetry(CRSF& crsf) {
    static unsigned long last = 0;
    if (!s_active) return;
    unsigned long now = millis();
    if (now - last < 1000) return;
    last = now;
    crsf.send_tele_Temp(s_cfg->teleId, {leakAlarm() ? 1000 : 0, s_wet ? 1000 : 0});
}

bool     leakIsActive()   { return s_active; }
bool     leakWet()        { return s_wet; }
bool     leakAlarm()      { return s_alarm || leakTestActive(); }
int32_t  leakMilliVolts() { return s_mv; }
uint32_t leakAlarmCount() { return s_alarms; }
uint8_t  leakWetCount()   { return s_wetCnt; }
const char* leakStateText() {
    if (!s_active) return "aus";
    if (leakTestActive()) return "TEST-ALARM";
    if (s_alarm) return "LECK-ALARM";
    return s_wet ? "nass" : "trocken";
}
#endif
