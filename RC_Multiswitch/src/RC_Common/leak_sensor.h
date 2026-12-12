// leak_sensor.h - RC_Common: Leckagesensor an einem Zusatz-UART (seit 1.8.0)
//
// Rolle "Leck" (UROLE_LECK): der UART bleibt aus, seine Pins arbeiten als
// GPIO. Fuehler (z. B. Seeed Grove Water Sensor, Kammfuehler aus
// Streifenraster) an RX und GND, der +5V-Pin des Ports bleibt frei.
//   Versorgung 0 "Ohne VCC": interner Pull-up an RX (ca. 45 kOhm) nur
//                während der Messung, Fuehler-VCC frei.
//   Versorgung 1 "TX als VCC": Fuehler-VCC an TX, TX liefert 3,3 V nur
//                während der Messung (Grove: 1 MOhm Pull-up auf der Platine).
// Einmal pro Sekunde messen (50 ms bzw. 250 ms), danach liegen beide Pins
// auf LOW: der Fuehler ist spannungslos und korrodiert kaum. Entscheidung
// digital (LOW = nass) oder (ab 1.8.1) auf ADC1-Pins per Spannungsschwelle:
// nass, wenn die Spannung unter der Schwelle liegt (empfindlicher, z. B.
// Leitungswasser ohne VCC). Auf Pins ohne ADC1 immer digital.
// Alarm nach alarmSec nassen Messungen in Folge, Ende nach ebenso vielen
// trockenen. Telemetrie: CRSF-Temperatur-Frame (0x0D), Quelle teleId,
// Wert 1 = Alarm (0 / 100), Wert 2 = Fuehler gerade nass (0 / 100).
#ifndef RC_LEAK_SENSOR_H
#define RC_LEAK_SENSOR_H

#include <stdint.h>

struct LeakConfig {
    uint8_t mode;       // 0 ohne VCC, 1 TX als VCC
    uint8_t alarmSec;   // 1..30
    uint8_t teleId;     // 0..31, Quelle des Temperatur-Frames
    uint8_t thr;        // 0 digital, 1..5 = Schwelle 1,0/1,5/2,0/2,5/3,0 V (1.8.1)
};
static constexpr LeakConfig LEAK_DEFAULT = {0, 3, 5, 4};
static constexpr const char* LEAK_THR_OPTIONS = "Digital;1,0 V;1,5 V;2,0 V;2,5 V;3,0 V";
static constexpr uint8_t LEAK_THR_COUNT = 6;
inline int32_t leakThrMilliVolts(uint8_t thr) { return (thr >= 1 && thr < LEAK_THR_COUNT) ? 500 + 500 * (int32_t)thr : 0; }
static constexpr const char* LEAK_MODE_OPTIONS = "Ohne VCC;TX als VCC";
void leakSanitize(LeakConfig& c);

#ifdef ARDUINO
class CRSF;
// Projekt: Einstellungen (live gelesen) vor uartPortsBegin() setzen
void     leakUseConfig(const LeakConfig* cfg);
// von uart_ports
void     leakInit(uint8_t rx, uint8_t tx);
void     leakUpdate();
void     leakTelemetry(CRSF& crsf);

bool     leakIsActive();
bool     leakWet();          // letzte Messung nass
bool     leakAlarm();        // Alarm (oder Test) aktiv
bool     leakTestActive();
int32_t  leakMilliVolts();   // -1 = kein ADC1-Pin
uint32_t leakAlarmCount();
uint8_t  leakWetCount();
void     leakTest(uint32_t ms);   // Test-Alarm fuer ms (0 = aus)
const char* leakStateText(); // "trocken", "nass", "LECK-ALARM", "TEST-ALARM", "aus"
#endif

#endif
