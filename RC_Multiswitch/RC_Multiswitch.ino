/*
    RC-Multiswitch  v5.05  (ESP32-C3 SuperMini / Waveshare ESP32-S3-Zero /
                            ESP32 Platine Basis (D1 Mini) oder TXRX)
    PiperPilot

 /////Projektbeschreibung////
 RC-gesteuerter 8-Kanal-Schalter/PWM-Ausgabemodul für ESP32. Empfängt
 Schaltbefehle über CRSF (ExpressLRS/TBS CrossFire, bidirektional) oder
 über SBUS (FrSky/FlySky/ELRS normiert) und steuert acht digitale
 bzw. PWM-fähige Ausgänge (Licht, Blinker, Servos, Relais o.ä.).
 Konfiguration über die eingebaute Weboberfläche (WLAN-Access-Point) und
 bei CRSF über das Lua-Menü am Sender. UART B/C: CRSF-Modulkette, S.Port,
 GPS oder Raw. Gleicher Quellcode für alle Platinen: der Chip wird in
 board_config.h automatisch erkannt, beim klassischen ESP32 wählt man die
 Platine (Basis oder TXRX) in der WebUI bzw. im Lua (v5.00).
 Funk (v5.01): Module per ESP-NOW verbinden. Die Zentrale haengt am
 Empfaenger und funkt CRSF weiter, Teilnehmer bekommen CRSF nur aus dem
 Funk (RC-System 5/6, RC_Common funk_link.h).
 Beschreibung: README.md und docs/.

 Herkunft: abgezweigt von ESP32-MultiSwitch V3 v3.12 (Repo
 ESP32-Multiswitch-Basis_Ziege-One). Ab v5.00 wieder eine Firmware fuer
 alle Platinen, ersetzt dort MultiSwitch_ESP32_V3 und _TXRX (v3.17). Basiert auf ESP32-SBus-Switch 0.6,
 CRSF-Integration aus ESP32-RC-Sound 0.43 (beide Ziege-One / Der
 RC-Modellbauer).

 Versionsgeschichte: siehe CHANGELOG.md im Hauptordner des Repos.

 /////Pin Belegung////
 Siehe board_config.h (C3, S3, ESP32 Basis/TXRX) bzw. docs/.
 CRSF und SBUS liegen beide auf UART A (CN1), je nach RC-System.

 RC-System Werte:
   0 = FrSky          (SBUS)
   1 = FlySky         (SBUS)
   2 = ELRS normiert  (SBUS)
   3 = (frei, bis v5.20 HoTT; gespeicherte 3 wird zu 0 FrSky)
   4 = CRSF           (ExpressLRS / TBS CrossFire, bidirektional)
   5 = CRSF + Funk senden (Zentrale, v5.01)
   6 = CRSF aus Funk      (Teilnehmer, v5.01, UART A bleibt frei)
   7 = CRSF aus WM-Master (v5.19: Teilnehmer am ESP-NOW-Master von
       Wilhelm Meiers ELRS-Fork, Protokoll v5/v6, Bindephrase im WebUI)
 Lua-Konfiguration und Modulkette gibt es nur bei CRSF (4-7).
*/

// ======== Bibliotheken ==========================================
/*
  Bolder Flight Systems SBUS  8.1.4   (für RC_System 0-2)
  TinyGPSPlus 1.0.3                   (v4.04: Rolle GPS auf UART B/C)
  RC_Common 1.5.0 im Sketch-Ordner src/RC_Common/, enthaelt
    CRSF_ESP32 1.2.0, Basis https://github.com/Ziege-One/CRSF_ESP32
*/

#include <Arduino.h>
#include <WiFi.h>
#include <Preferences.h>
#include "board_config.h"
#include "sbus.h"
#include "blink_presets.h"
// v4.05: gemeinsame Basis aller ESP32-Module
#include "src/RC_Common/rc_common.h"
#include "src/RC_Common/CRSF_ESP32/crsf_esp32.h"
#include "src/RC_Common/uart_roles.h"
#include "src/RC_Common/uart_ports.h"
#include "src/RC_Common/sport_bus.h"
#include "src/RC_Common/gps_speed.h"
#include "src/RC_Common/lua_menu.h"
#include "src/RC_Common/settings_common.h"
#include "src/RC_Common/status_led.h"
#include "src/RC_Common/wifi_failsafe.h"
#include "src/RC_Common/web_common.h"
#include "src/RC_Common/config_backup.h"   // v4.06
#include "src/RC_Common/funk_link.h"       // v5.01
#include "src/RC_Common/factory_reset.h"   // v5.07
#include "src/RC_Common/leak_sensor.h"     // v5.08
#include "src/RC_Common/rc_restart.h"      // v5.27: einheitlicher Neustart

constexpr uint16_t Version = 531; // 5.31 - CRSF Parameter Version Number
// v5.31: Lua "Bit Nr" und "RC-Kanal Nr" sind zwei Felder (ELRS-Lua liest Feldnamen
//        nur beim ersten Laden, das Umbenennen je nach Quelle kam nicht an).
// v5.28: MWprop auf pwm_wert 400-407 (vorher 200-207), Festwert 200-207 schaltete
//        sonst unbemerkt auf MWprop um (Lua-Feld "PWM Festwert" verschwand).
// v5.26: Platinen "RC-Modellbauer D1" (bisher Basis) und "Nachbau-TXRX-D1"
//        (ersetzt TXRX, Ausgangsreihenfolge umgekehrt).
// v5.21: RC-System 3 (HoTT SBUS) entfernt (Einkanal "Normal" rechnete bei HoTT
//        nicht um). Gespeicherte 3 wird beim Laden zu 0 (FrSky).
// v5.14: Alte Reste raus (Kartentitel "NEU v2.00", leeres saveRc(), Alias AP_IP_STR).
// v5.13: Fix Lua-Puffer fuer lange Auswahlfelder (RC_Common 1.8.1).
// v5.12: Failsafe je Ausgang (Aus/Halten/An/Blinken langsam/schnell/Blitz +
//        PWM), Leck-Aktion je Ausgang (Pumpe/Warnlicht) mit Nachlauf, PWM-
//        Quelle "Kanal 1-16" in Web und Lua waehlbar und auf 0-255 begrenzt,
//        SBUS ohne Frames nach 1 s statt 10 s Failsafe. Lua 48-53.
// v5.08: UART B/C Rolle "Leck" (Leckagesensor, RC_Common 1.8.0): Fuehler an
//        RX und GND, ohne VCC oder TX als VCC. Lua UART B/C Felder 42-46,
//        Web Karte UART B/C, Telemetrie CRSF-Temperatur (Quelle 5).
// v5.07: Werkseinstellung fuer alle Module (RC_Common 1.7.0): Web-Karte mit
//        Rueckhol-Kopie, Lua-Ordner "Werkseinstellung" (38-41), BOOT-Taste
//        im Betrieb 10-15 s halten. BOOT schaltet das WLAN jetzt beim
//        Loslassen nach 2-5 s um (vorher schon waehrend des Haltens).
// v5.06: LiPo-Sensoren (S.Port): Physical ID je Sensor und Zellen-Quelle per
//        Lua (UART B/C, Felder 35-37) und Web einstellbar (RC_Common 1.6.0).
// v5.05: Lua: ein Ordner "Ausgaenge" mit Auswahl "Ausgang Nr" statt 8 Ordnern
//        (wie Ordner "Sounds" in den Soundmodulen), Feld-IDs 1-34.
// v5.01: Funk (ESP-NOW, RC_Common 1.5.0): RC-System 5 = Zentrale, 6 = Teilnehmer.
// v5.00: eine Firmware fuer C3, S3 und klassischen ESP32 (Platine Basis/TXRX,
//        Auswahl zur Laufzeit, NVS "board", Lua Global > Platine (Neustart)).
// v4.11: baut mit Core 3.3.x (BOOT_PIN -> BOOT_BTN_PIN).
// v4.10: Status-LED einheitlich (RC_Common 1.4.0), Lua "LED Farbfolge", BOOT 2 s.
// v4.09: Lua: Chunk-Fix (RC_Common 1.3.0), Werte in Ordnernamen, unpassende Felder ausgeblendet.
// v4.08: Lua: "PWM Festwert" bleibt bei PWM Modus MWprop ein Zahlenfeld (gesperrt) statt Info-Feld - sonst erst nach Menue-Verlassen einstellbar.

// ======== SBUS-Schwellen (benannte Konstanten) ==================
static constexpr uint16_t SBUS_LOW_THRESHOLD  =  800;
static constexpr uint16_t SBUS_HIGH_THRESHOLD = 1200;
static constexpr uint16_t SBUS_PWM_MIN        =  200;
static constexpr uint16_t SBUS_PWM_MAX        = 1850;

// ======== PWM-Wert-Quellengrenze ================================
// pwm_wert[x] >= PWM_CHANNEL_OFFSET → Kanalgesteuert (Kanal = pwm_wert - Offset)
static constexpr int PWM_CHANNEL_OFFSET = 300;
// v5.28: MWprop 400-407 (vorher 200-207). So bleiben alle Festwerte 0-255
// frei: ein Festwert 200-207 schaltete vorher unbemerkt auf MWprop um.
// Gespeicherte Werte rechnet nvsLoad() einmal um (NVS-Merker "pwmv").
static constexpr int PWM_MWPROP_OFFSET = 400;
static inline bool isMwProp(int pv) { return pv >= PWM_MWPROP_OFFSET && pv < PWM_MWPROP_OFFSET + 8; }

// ======== MultiSwitch-Protokoll =================================
static constexpr uint8_t MWset       = 0x01;
static constexpr uint8_t MWprop      = 0x02;  // NEU v0.14: Proportional-Kanal
static constexpr uint8_t MWset4      = 0x07;
static constexpr uint8_t MWset4m     = 0x09;
static constexpr uint8_t Multiswitch = 0xA1;

// ======== PWM-Konfiguration =====================================
static constexpr int     PWM_FREQ       = 5000;
static constexpr int     PWM_RESOLUTION = 8;
static constexpr uint8_t PWM_MAX        = 255;

// ======== GPIO ==================================================
// v4.00: OutPwm[], UARTs und Status-LED siehe board_config.h
// v5.00: Platine (Variante) aus NVS "board". g_board = gespeicherte Wahl,
// g_board_boot = beim Start aktive Platine. OutPin[] kommt aus
// BOARD_OUT_PINS[g_board_boot] (setup()), eine neue Wahl wirkt nach Neustart.
uint8_t g_board      = 0;
uint8_t g_board_boot = 0;
uint8_t OutPin[8]    = {};
const char* boardName() { return BOARD_VARIANT_NAMES[g_board_boot]; }
static uint8_t boardClamp(int b) { return (b >= 0 && b < BOARD_VARIANT_COUNT) ? (uint8_t)b : 0; }

// ======== Ausgangszustand =======================================
int     pwm_wert[8]      = {255, 255, 255, 255, 255, 255, 255, 255};
int     mode[8]          = {0, 0, 0, 0, 0, 0, 0, 0};
int     Ausgang_Kanal[8] = {0, 1, 2, 3, 4, 5, 6, 7};

// ======== Mehrfachkonfiguration pro Ausgang (NEU V3.10) ==========
// Bis zu 3 unabhaengige (Kanal-Quelle -> Blink/PWM)-Konfigurationen je
// Ausgang, Prioritaet Konfig 1 > Konfig 2 > Konfig 3 (siehe
// evalSlotActive()/Output()). Konfig 1 = weiterhin Ausgang_Kanal[]/mode[]/
// pwm_wert[] oben (unveraendert, bleibt auch im CRSF-LUA-Menue erreichbar).
// Konfig 2/3 sind NEU und aktuell nur ueber die Web-UI konfigurierbar;
// kanal=255 = Konfiguration ungenutzt (255 faellt in Output()/
// evalSlotActive() aus jedem gueltigen Kanal-Bereich heraus -> immer aus,
// ausser der zugehoerige PWM-Wert steht auf MWprop 400-407).
int     Ausgang_Kanal2[8] = {255, 255, 255, 255, 255, 255, 255, 255};
int     mode2[8]          = {0, 0, 0, 0, 0, 0, 0, 0};
int     pwm_wert2[8]      = {255, 255, 255, 255, 255, 255, 255, 255};
int     Ausgang_Kanal3[8] = {255, 255, 255, 255, 255, 255, 255, 255};
int     mode3[8]          = {0, 0, 0, 0, 0, 0, 0, 0};
int     pwm_wert3[8]      = {255, 255, 255, 255, 255, 255, 255, 255};
char    Ausgang_Name[8][17] = {
    "Ausgang 1","Ausgang 2","Ausgang 3","Ausgang 4",
    "Ausgang 5","Ausgang 6","Ausgang 7","Ausgang 8"
};
bool    Ausgang[8]       = {};

unsigned long previousTimeLED[8] = {};
bool          blinkOn[8]          = {};

// ======== RC-Bus ================================================
int  RC_System_boot = 0;

bfs::SbusRx   sbus_rx(&UART_A_SERIAL, UART_A_RX, UART_A_TX, true); // v4.00: SBUS auf UART A (wie CRSF)
bfs::SbusData sbus_data;

CRSF crsf;

// ======== Funk (NEU v5.01) ======================================
// RC_System 5: Zentrale, CRSF vom Kabel geht zusaetzlich in den Funk
// (Router-Port D). RC_System 6: Teilnehmer, CRSF kommt nur aus dem Funk.
FunkLink   funk;
FunkConfig g_funk;   // NVS fkid/fkch/fkpwr/fkrate/fkback
uint32_t   g_devInfoSent = 0;   // v5.02: gesendete DEVICE_INFO-Antworten (Debug)
uint32_t   g_wmCmdCount = 0;    // v5.04: empfangene CRSF-Kommandos (0x32), Debug
uint8_t    g_wmLast[8]  = {0};  // v5.04: letztes Kommando Byte 3..10 (Ziel, Quelle, Code, Befehl, Adresse, Daten)
bool       g_wmLastHit  = false;// v5.04: letztes Kommando hat dieses Modul getroffen
// v5.02: neue Modul-Adresse sofort fuer CRSF und Funk uebernehmen (Web-UI)
void applyModulAddress();
static inline bool rcIsCrsf(int rc) { return rc >= 4 && rc <= 7; }   // v5.19: 7 = WM-Master

uint16_t channel_output[16] = {};
bool     BUS_OK              = false;

// ======== UART B/C: waehlbare Rolle (v4.04, ab v4.05 RC_Common) ==
// UART A bleibt fest der RC-Eingang (CRSF oder SBUS). UART B und C (nur S3)
// bekommen eine Rolle aus RC_Common/uart_roles.h (0 Aus, 1 CRSF =
// Modulkette, 2 S.Port, 3 GPS, 4 Raw) und je eine Baudrate. Gestartet
// werden sie in setup() ueber uartPortsBegin(), Aenderungen wirken nach
// einem Neustart. v5.00: Basis/TXRX (klassischer ESP32) haben keinen
// UART B; g_ports[0] bleibt dort ohne Serial (Rolle wirkt als Aus).
uint8_t  g_port_role[2] = {UROLE_CRSF, UROLE_CRSF};   // NVS u1role/u2role
uint32_t g_port_baud[2] = {420000, 420000};           // NVS u1baud/u2baud
#if defined(UART_C_SERIAL)
static constexpr uint8_t UART_PORT_COUNT = 2;
#else
static constexpr uint8_t UART_PORT_COUNT = 1;
#endif
// Stand beim Booten (activeRole, duplicate, idle), gesetzt in setup()
UartPort g_ports[2] = {};
// v5.06: S.Port LiPo-Sensoren (RC_Common 1.6.0). Poll-Bytes der zwei
// FLVSS (Physical ID) und Index der Zellen-Quelle (0 = Quelle 1+2). Wirken
// sofort, sport_bus liest sie live. NVS spid0/spid1/spsrc.
uint8_t  g_sport_poll[2] = {SPORT_POLL_DEFAULT[0], SPORT_POLL_DEFAULT[1]};
uint8_t  g_sport_src     = 0;
// v5.08: Leckagesensor (Rolle Leck). NVS lkmode/lksec/lktid, wirkt sofort.
// v5.24: je UART einer (RC_Common 1.14.0): [0] UART B (NVS lk*), [1] UART C (NVS lk2*)
LeakConfig g_leak[2] = {LEAK_DEFAULT, LEAK_DEFAULT2};

// ======== Failsafe und Leck-Aktion je Ausgang (v5.12) ===========
// fs_mode: Verhalten ohne gueltiges RC-Signal (BUS_OK false)
//   0 Aus, 1 Halten (letzter Zustand inkl. Blinken/PWM), 2 An,
//   3 Blinken langsam, 4 Blinken schnell, 5 Blitz
// lk_mode: Verhalten bei Leck-Alarm (Rolle Leck, auch Test-Alarm), wirkt
//   immer, auch ohne Signal: 0 keine Wirkung, 1 An, 2 Blinken langsam,
//   3 Blinken schnell, 4 Blitz, 5 Aus
// fs_pwm/lk_pwm: Helligkeit/Drehzahl 0-255 fuer An und Blinken.
// g_leak_run: Nachlauf in s, nachdem der Fuehler wieder trocken ist.
// NVS fsm0-7, fsv0-7, lkm0-7, lkv0-7, lknl. Werkseinstellung wie bisher:
// Failsafe Aus, Leck keine Wirkung.
static constexpr uint8_t FS_MODE_COUNT = 6;
static constexpr uint8_t LK_MODE_COUNT = 6;
static const char* const FS_MODE_OPTIONS = "Aus;Halten;An;Blinken langsam;Blinken schnell;Blitz";
static const char* const LK_MODE_OPTIONS = "Nichts;An;Blinken langsam;Blinken schnell;Blitz;Aus";
uint8_t  fs_mode[8] = {0, 0, 0, 0, 0, 0, 0, 0};
uint8_t  fs_pwm[8]  = {255, 255, 255, 255, 255, 255, 255, 255};
uint8_t  lk_mode[8] = {0, 0, 0, 0, 0, 0, 0, 0};
uint8_t  lk_pwm[8]  = {255, 255, 255, 255, 255, 255, 255, 255};
uint8_t  g_leak_run = 30;
bool     g_had_signal   = false;   // seit dem Start schon einmal gueltiges Signal
unsigned long g_leak_last_ms = 0;  // letzter Zeitpunkt mit Leck-Alarm (0 = noch nie)

// Neue Rolle: Baudrate auf den Protokollwert der Rolle setzen (Raw und
// Aus behalten die bisherige)
static void setPortRole(uint8_t i, uint8_t role) {
    role = uartRoleClamp(role);
    if (i > 1 || role == g_port_role[i]) return;
    g_port_role[i] = role;
    uint32_t b = uartRoleDefaultBaud(role);
    if (b && role != UROLE_RAW) g_port_baud[i] = b;
}

// ======== CRSF-Timeout ==========================================
// v0.14: auf 2000 ms erhöht – robuster bei kurzen Unterbrechungen
static constexpr unsigned long CRSF_TIMEOUT_MS = 2000;
unsigned long lastCrsfPacket = 0;

// ======== MWprop-Speicher (NEU v0.14) ===========================
// Speichert duty-Werte (0–255) für bis zu 8 proportionale CRSF-Kanäle.
// Verwendung: pwm_wert[x] = 400..407 → wm_prop_value[pwm_wert[x]-400] (v5.28, vorher 200..207)
uint8_t wm_prop_value[8] = {255, 255, 255, 255, 255, 255, 255, 255};

// ======== Konfiguration (aus NVS) ===============================
int RC_System      = 4;   // v4.07: Werkseinstellung CRSF (vorher 0 = FrSky SBUS)
bool g_led_rgb    = STATUS_LED_RGB_DEFAULT;   // v4.10: LED-Farbfolge RGB (S3-Zero) oder GRB
int einkanal_mode  = 0;
int CRSF_Channel   = 4;
int modul_adress   = 0;

uint16_t einkanal_Data       = 0;
uint16_t einkanal_SpeicherWM = 0;

// ======== MKan: Mehrfachadress-Erweiterung (NEU V3.00) ===========
// Analog zur "MKan"-Erweiterung im ESP32-RC-Sound-Projekt (firmware-v7,
// config.h/ESP32-RC-Sound.ino): zusaetzlich zur bestehenden Einzelkanal-
// Adresse oben (modul_adress/einkanal_mode - unveraendert) gibt es 2
// weitere, unabhaengige 8-Bit-Kanalquellen ("Gruppen"). Bei CRSF ueber
// frei waehlbare Gruppenadressen (EK_Gruppen_Adresse[], 255=aus), bei
// SBUS ueber fest zugewiesene SBUS-Kanaele (SBUS_Gruppen_Channel[],
// 999=aus) + eigenem Modus (SBUS_Gruppen_Mode[], gleiche Konvention wie
// einkanal_mode: 0=Normal, 10-13=WM Adr 0-3). Beide Quellen fuellen
// gemeinsam einkanal_Flat16 (16 Bit = 2x8 Bit), ausgewertet in Output()
// ueber Ausgang_Kanal 80-95.
static constexpr int MULTISW_NUM_GROUPS = 2;
uint8_t  einkanal_Gruppe[MULTISW_NUM_GROUPS]         = {0, 0};
uint16_t einkanal_Flat16                             = 0;
uint8_t  einkanal_SpeicherWM_Grp[MULTISW_NUM_GROUPS] = {0, 0};
int      EK_Gruppen_Adresse[MULTISW_NUM_GROUPS]      = {255, 255};
int      SBUS_Gruppen_Channel[MULTISW_NUM_GROUPS]    = {999, 999};
int      SBUS_Gruppen_Mode[MULTISW_NUM_GROUPS]       = {0, 0};
uint16_t Data                = 0;

// ======== WiFi ==================================================
char        g_wifi_ssid[33]     = "MultiSwitch";
char        g_wifi_pass[64]     = "123456789";
char        g_wifi_ip[16]       = "192.168.1.1";   // konfigurierbare AP-IP
char        g_device_name[24]   = "MultiSwitch";    // NEU V1.4: Geraetename im TBS Agent / LUA

// ======== WLAN-Auto-Failsafe (NEU v2.00, Default AN seit v2.01) ========
// Schaltet den Access Point automatisch ein, wenn ueber die eingestellte
// Zeit kein gueltiges RC-Signal anliegt (nutzt BUS_OK) - z.B. wenn kein
// Sender gebunden ist oder der Empfaenger fehlt, damit man trotzdem per
// WLAN ins Web-Interface kommt, auch wenn der Boot-Pin (GPIO13) gerade
// nicht erreichbar ist. Schaltet NUR ein, nie automatisch wieder aus
// (siehe wifiFailsafeCheck() weiter unten).
// Seit v2.01 Default AN - analog zum Soundmodul-Projekt (dortiges Feature
// "WLAN dauerhaft an"), ebenfalls fuer bestehende Geraete beim Update
// (siehe Migrations-Default in nvsLoad() unten: p.getBool("wauto", true)).
// WICHTIG: dieser Schalter schaltet WLAN NICHT sofort beim Booten ein,
// sondern erst nach g_wifi_auto_timeout Sekunden OHNE gueltiges RC-Signal -
// bei normal gebundenem Sender bleibt WLAN also weiterhin aus, anders als
// beim Soundmodul, das WLAN dort unabhaengig vom RC-Signal sofort startet.
bool     g_wifi_auto         = false;   // v5.27: ab Werk aus (alle Module gleich), gespeicherte Werte bleiben
uint16_t g_wifi_auto_timeout = 60;   // Sekunden, gueltiger Bereich 5-240

// WLAN dauerhaft aktiv (NEU v2.02, uebernommen aus dem Soundmodul-Projekt
// ESP32-RC-Sound v7.16, dortiges Feature "WifiAlwaysOn"): der AP wird in
// webui_init() fest eingeschaltet und danach von der Firmware nie mehr
// ausgeschaltet - der GPIO13-Bootpin (siehe webui_init() in webui.h) UND
// der Auto-Failsafe oben (g_wifi_auto/g_wifi_auto_timeout) werden dabei
// uebersprungen, siehe wifiFailsafeCheck() weiter unten. Anders als beim
// Soundmodul gibt es hier keinen Sofort-Schalter aus dem CRSF-Menue heraus -
// Feld 80 unten wirkt wie 78/79 rein persistierend, kein Aufruf von
// webui_enableAP() aus luaSetWifiAlways() heraus (siehe Kommentar dort).
// Default AN (true), auch fuer Bestandsgeraete beim ersten Boot nach einem
// Firmware-Update (siehe Migrations-Default in nvsLoad() unten:
// p.getBool("walways", true)).
bool     g_wifi_always_on    = true;

// ======== NVS ===================================================
static bool nvsDirty = false;
static bool nvsSaveScheduled = false;
static unsigned long nvsSaveDueMs = 0;
static constexpr unsigned long NVS_SAVE_DEBOUNCE_MS = 500;

// v4.05: WLAN, Moduladresse, WLAN-Failsafe und UART B/C liegen unter den
// gemeinsamen RC_Common-Schluesseln, siehe src/RC_Common/settings_common.h
static void copyStr(char* dst, const char* src, size_t len) {
    strncpy(dst, src, len - 1);
    dst[len - 1] = '\0';
}

static void commonToSettings(RcCommonSettings& s) {
    memset(&s, 0, sizeof(s));
    copyStr(s.ssid,    g_wifi_ssid,   sizeof(s.ssid));
    copyStr(s.pass,    g_wifi_pass,   sizeof(s.pass));
    copyStr(s.ip,      g_wifi_ip,     sizeof(s.ip));
    copyStr(s.devName, g_device_name, sizeof(s.devName));
    s.moduleAddr  = modul_adress;
    s.wifiAuto    = g_wifi_auto;
    s.wifiTimeout = g_wifi_auto_timeout;
    s.wifiAlways  = g_wifi_always_on;
    for (int i = 0; i < 2; i++) { s.role[i] = g_port_role[i]; s.baud[i] = g_port_baud[i]; }
}

static void settingsToCommon(const RcCommonSettings& s) {
    copyStr(g_wifi_ssid,   s.ssid,    sizeof(g_wifi_ssid));
    copyStr(g_wifi_pass,   s.pass,    sizeof(g_wifi_pass));
    copyStr(g_wifi_ip,     s.ip,      sizeof(g_wifi_ip));
    copyStr(g_device_name, s.devName, sizeof(g_device_name));
    modul_adress        = s.moduleAddr;
    g_wifi_auto         = s.wifiAuto;
    g_wifi_auto_timeout = s.wifiTimeout;
    g_wifi_always_on    = s.wifiAlways;
    for (int i = 0; i < 2; i++) { g_port_role[i] = s.role[i]; g_port_baud[i] = s.baud[i]; }
}

static void nvsWriteNow() {
    Preferences p;
    p.begin("msw", false);
    p.putInt("rc_sys",  RC_System);
    p.putInt("crsf_ch", CRSF_Channel);
    p.putInt("ek_mode", einkanal_mode);
    for (int g = 0; g < MULTISW_NUM_GROUPS; g++) {
        char key[8];
        snprintf(key, sizeof(key), "gadr%d", g); p.putInt(key, EK_Gruppen_Adresse[g]);
        snprintf(key, sizeof(key), "gch%d",  g); p.putInt(key, SBUS_Gruppen_Channel[g]);
        snprintf(key, sizeof(key), "gmod%d", g); p.putInt(key, SBUS_Gruppen_Mode[g]);
    }
    for (int i = 0; i < 8; i++) {
        char key[8];
        snprintf(key, sizeof(key), "ak%d", i); p.putInt(key, Ausgang_Kanal[i]);
        snprintf(key, sizeof(key), "pw%d", i); p.putInt(key, pwm_wert[i]);
        snprintf(key, sizeof(key), "mo%d", i); p.putInt(key, mode[i]);
        snprintf(key, sizeof(key), "nm%d", i); p.putString(key, Ausgang_Name[i]);
        // NEU V3.10: Konfig 2/3
        snprintf(key, sizeof(key), "ak2_%d", i); p.putInt(key, Ausgang_Kanal2[i]);
        snprintf(key, sizeof(key), "pw2_%d", i); p.putInt(key, pwm_wert2[i]);
        snprintf(key, sizeof(key), "mo2_%d", i); p.putInt(key, mode2[i]);
        snprintf(key, sizeof(key), "ak3_%d", i); p.putInt(key, Ausgang_Kanal3[i]);
        snprintf(key, sizeof(key), "pw3_%d", i); p.putInt(key, pwm_wert3[i]);
        snprintf(key, sizeof(key), "mo3_%d", i); p.putInt(key, mode3[i]);
        // v5.12: Failsafe und Leck-Aktion
        snprintf(key, sizeof(key), "fsm%d", i); p.putUChar(key, fs_mode[i]);
        snprintf(key, sizeof(key), "fsv%d", i); p.putUChar(key, fs_pwm[i]);
        snprintf(key, sizeof(key), "lkm%d", i); p.putUChar(key, lk_mode[i]);
        snprintf(key, sizeof(key), "lkv%d", i); p.putUChar(key, lk_pwm[i]);
    }
    p.putUChar("lknl", g_leak_run);   // v5.12
    p.putBool("ledrgb", g_led_rgb);   // v4.10
    p.putUChar("board", g_board);     // v5.00
    p.putUChar("spid0", g_sport_poll[0]);   // v5.06
    p.putUChar("spid1", g_sport_poll[1]);
    p.putUChar("spsrc", g_sport_src);
    leakNvsSave(p, g_leak[0], 0);     // v5.08: Leckagesensor UART B (RC_Common)
    leakNvsSave(p, g_leak[1], 1);     // v5.24: Leckagesensor UART C
    funkConfigSave(p, g_funk);        // v5.01
    p.putUChar("pwmv", 1);            // v5.28: MWprop liegt auf 400-407
    // v4.05: gemeinsame Schluessel aus RC_Common (settings_common.h)
    RcCommonSettings s;
    commonToSettings(s);
    rcSettingsSave(p, s);
    p.end();
    nvsDirty = false;
    nvsSaveScheduled = false;
    Serial.println("NVS gespeichert.");
}

static void nvsSave() {
    nvsDirty = true;
    nvsSaveScheduled = true;
    nvsSaveDueMs = millis() + NVS_SAVE_DEBOUNCE_MS;
}

static void nvsFlushPending() {
    if (nvsDirty || nvsSaveScheduled) {
        nvsWriteNow();
    }
}

static void nvsProcessPending() {
    if (!nvsSaveScheduled) return;
    if ((long)(millis() - nvsSaveDueMs) >= 0) {
        nvsWriteNow();
    }
}

static void nvsLoad() {
    Preferences p;
    p.begin("msw", true);
    g_board = boardClamp(p.getUChar("board", 0));   // v5.00, vor dem Ausstieg (eigene Taste)
    if (!p.isKey("rc_sys")) { p.end(); return; }
    RC_System     = p.getInt("rc_sys",  4);
    if (RC_System == 3) RC_System = 0;   // v5.21: HoTT entfernt -> FrSky
    CRSF_Channel  = p.getInt("crsf_ch", 4);
    einkanal_mode = p.getInt("ek_mode", 0);
    for (int g = 0; g < MULTISW_NUM_GROUPS; g++) {
        char key[8];
        snprintf(key, sizeof(key), "gadr%d", g); EK_Gruppen_Adresse[g]   = p.getInt(key, 255);
        snprintf(key, sizeof(key), "gch%d",  g); SBUS_Gruppen_Channel[g] = p.getInt(key, 999);
        snprintf(key, sizeof(key), "gmod%d", g); SBUS_Gruppen_Mode[g]    = p.getInt(key, 0);
    }
    for (int i = 0; i < 8; i++) {
        char key[8];
        snprintf(key, sizeof(key), "ak%d", i); Ausgang_Kanal[i] = p.getInt(key, i);
        snprintf(key, sizeof(key), "pw%d", i); pwm_wert[i]      = p.getInt(key, 255);
        snprintf(key, sizeof(key), "mo%d", i); mode[i]          = p.getInt(key, 0);
        snprintf(key, sizeof(key), "nm%d", i);
        String nm = p.getString(key, Ausgang_Name[i]);
        strncpy(Ausgang_Name[i], nm.c_str(), 16); Ausgang_Name[i][16] = '\0';
        // NEU V3.10: Konfig 2/3 - fehlen die Keys (Update von vor v3.10),
        // liefert getInt() den Default 255/255/0 = Konfiguration ungenutzt.
        snprintf(key, sizeof(key), "ak2_%d", i); Ausgang_Kanal2[i] = p.getInt(key, 255);
        snprintf(key, sizeof(key), "pw2_%d", i); pwm_wert2[i]      = p.getInt(key, 255);
        snprintf(key, sizeof(key), "mo2_%d", i); mode2[i]          = p.getInt(key, 0);
        snprintf(key, sizeof(key), "ak3_%d", i); Ausgang_Kanal3[i] = p.getInt(key, 255);
        snprintf(key, sizeof(key), "pw3_%d", i); pwm_wert3[i]      = p.getInt(key, 255);
        snprintf(key, sizeof(key), "mo3_%d", i); mode3[i]          = p.getInt(key, 0);
        // v5.12: Failsafe und Leck-Aktion (fehlen vor v5.12 -> Aus / keine Wirkung)
        snprintf(key, sizeof(key), "fsm%d", i); fs_mode[i] = p.getUChar(key, 0);
        snprintf(key, sizeof(key), "fsv%d", i); fs_pwm[i]  = p.getUChar(key, 255);
        snprintf(key, sizeof(key), "lkm%d", i); lk_mode[i] = p.getUChar(key, 0);
        snprintf(key, sizeof(key), "lkv%d", i); lk_pwm[i]  = p.getUChar(key, 255);
        if (fs_mode[i] >= FS_MODE_COUNT) fs_mode[i] = 0;
        if (lk_mode[i] >= LK_MODE_COUNT) lk_mode[i] = 0;
    }
    // v5.28: MWprop von 200-207 auf 400-407 umrechnen (einmal, bis der
    // Merker "pwmv" mit dem naechsten Speichern geschrieben ist)
    if (!p.isKey("pwmv")) {
        for (int i = 0; i < 8; i++) {
            if (pwm_wert[i]  >= 200 && pwm_wert[i]  <= 207) pwm_wert[i]  += 200;
            if (pwm_wert2[i] >= 200 && pwm_wert2[i] <= 207) pwm_wert2[i] += 200;
            if (pwm_wert3[i] >= 200 && pwm_wert3[i] <= 207) pwm_wert3[i] += 200;
        }
    }
    g_leak_run = p.getUChar("lknl", 30);   // v5.12
    g_led_rgb = p.getBool("ledrgb", STATUS_LED_RGB_DEFAULT);   // v4.10
    for (int i = 0; i < 2; i++) {                              // v5.06
        uint8_t b = p.getUChar(i ? "spid1" : "spid0", SPORT_POLL_DEFAULT[i]);
        g_sport_poll[i] = sportPollToIndex(b) < SPORT_ID_COUNT ? b : SPORT_POLL_DEFAULT[i];
    }
    g_sport_src = sportSourceClamp(p.getUChar("spsrc", 0));
    bool leakOld = leakNvsHasSlot(p, 0) && !leakNvsHasSlot(p, 1);   // v5.24: Update von einem Fuehler
    leakNvsLoad(p, g_leak[0], 0);                              // v5.08: Leckagesensor UART B
    leakNvsLoad(p, g_leak[1], 1);                              // v5.24: Leckagesensor UART C
    funkConfigLoad(p, g_funk);                                 // v5.01
    // v4.05: gemeinsame Schluessel (RC_Common). Fehlen sie (erster Start
    // nach dem Update), werden die alten Schluessel einmalig uebernommen.
    // Defaults wie bisher: WLAN-Auto-Failsafe und "dauerhaft an" AN (siehe
    // Kommentare bei g_wifi_auto/g_wifi_always_on), UART B/C CRSF.
    RcCommonSettings s;
    commonToSettings(s);
    bool migrated = rcSettingsLoad(p, s, nullptr);
    settingsToCommon(s);
    if (leakOld) {
        // v5.24: Update von einer Version mit einem Fuehler: die alten
        // Einstellungen gehoeren zu dem UART, der Leck hatte. Der andere
        // bekommt eine Kopie mit der naechsten Telemetrie-ID.
        LeakConfig old = g_leak[0], other = old;
        other.teleId = old.teleId < 31 ? old.teleId + 1 : 30;
        bool onC = g_port_role[1] == UROLE_LECK && g_port_role[0] != UROLE_LECK;
        g_leak[onC ? 1 : 0] = old;
        g_leak[onC ? 0 : 1] = other;
    }
    p.end();
    nvsDirty = false;
    nvsSaveScheduled = false;
    Serial.println("NVS geladen.");
    if (migrated) {
        nvsWriteNow();
        Serial.println("NVS: Einstellungen auf die RC_Common-Schluessel uebernommen.");
    }
}

// Werte der Werkseinstellung. v5.07: der Reset selbst loescht den NVS
// (factory_reset.h); nvsLoad() liefert dann dieselben Werte. Der Pruefstand
// liest sie hier (config.json api_init).
void nvsReset() {
    RC_System = 4; CRSF_Channel = 4; einkanal_mode = 0; modul_adress = 0;
    for (int g = 0; g < MULTISW_NUM_GROUPS; g++) {
        EK_Gruppen_Adresse[g] = 255; SBUS_Gruppen_Channel[g] = 999; SBUS_Gruppen_Mode[g] = 0;
    }
    for (int i = 0; i < 8; i++) {
        Ausgang_Kanal[i] = i; pwm_wert[i] = 255; mode[i] = 0;
        snprintf(Ausgang_Name[i], 17, "Ausgang %d", i + 1);
        // NEU V3.10: Konfig 2/3 zuruecksetzen (ungenutzt)
        Ausgang_Kanal2[i] = 255; pwm_wert2[i] = 255; mode2[i] = 0;
        Ausgang_Kanal3[i] = 255; pwm_wert3[i] = 255; mode3[i] = 0;
        fs_mode[i] = 0; fs_pwm[i] = 255; lk_mode[i] = 0; lk_pwm[i] = 255;   // v5.12
    }
    g_leak_run = 30;   // v5.12
    strncpy(g_wifi_ssid,   "MultiSwitch", sizeof(g_wifi_ssid)-1);
    strncpy(g_wifi_pass,   "123456789",   sizeof(g_wifi_pass)-1);
    strncpy(g_wifi_ip,     "192.168.1.1", sizeof(g_wifi_ip)-1);
    strncpy(g_device_name, "MultiSwitch", sizeof(g_device_name)-1);  // NEU V1.4
    g_wifi_auto = false; g_wifi_auto_timeout = 60;   // v5.27: Default AUS (v2.01-v5.26 AN)
    g_wifi_always_on = true;                         // NEU v2.02
    for (int i = 0; i < 2; i++) { g_port_role[i] = UROLE_CRSF; g_port_baud[i] = uartRoleDefaultBaud(UROLE_CRSF); }  // v4.05
    g_led_rgb = STATUS_LED_RGB_DEFAULT;   // v4.10
    g_sport_poll[0] = SPORT_POLL_DEFAULT[0]; g_sport_poll[1] = SPORT_POLL_DEFAULT[1];   // v5.06
    g_sport_src = 0;
    g_leak[0] = LEAK_DEFAULT;             // v5.08
    g_leak[1] = LEAK_DEFAULT2;            // v5.24
    g_funk = FunkConfig();                // v5.01
    // v5.00: g_board bleibt bei Werkseinstellungen erhalten (Hardware-Eigenschaft)
    nvsSave();
    nvsFlushPending();
}

void storageSave() { nvsFlushPending(); }

// v5.07: Werkseinstellung (RC_Common factory_reset.h). Die Platine bleibt.
static const char* const FACTORY_NS[]   = {"msw"};
static const char* const FACTORY_KEEP[] = {"board"};
static const RcFactoryConfig FACTORY_CFG = {FACTORY_NS, 1, FACTORY_KEEP, 1, "MultiSwitch", false, nullptr};

// ======== Status-LED ============================================
// v4.10: Farben und Muster aus RC_Common 1.4.0, gleiches Schema in allen
// Modulen: gruen langsam = OK, rot schnell = Frames ohne RC-Link bzw.
// Failsafe, rot Aufblitzen = kein Signal, blau Doppelblitz = doppelte
// Moduladresse, violett statt gruen/rot = WLAN an.
// Reine Anzeige - aendert weder BUS_OK noch das Ausgangsverhalten.

// Konfigurationsfehler (Doppelblitz). v4.01: gesetzt, wenn der Router eine
// doppelte Moduladresse erkennt (siehe loop()).
bool g_ledConfigError = false;
static unsigned long lastSbusFrameMs = 0;
static StatusLed statusLed;   // S3 WS2812, C3 ohne LED (Pin -1)
bool webui_isApActive();      // webui.h

static void updateLed() {
    unsigned long now = millis();
    const LinkStatistics& ls = crsf.getLinkStatistics();
    StatusLedInput in = {};
    in.configError     = g_ledConfigError;
    in.crsf            = rcIsCrsf(RC_System_boot);
    in.busOk           = BUS_OK;
    in.lastRcFrameMs   = crsf.getLastRcFrameMs();
    in.linkStatsMs     = ls.lastUpdate;
    in.uplinkLQ        = ls.uplinkLQ;
    in.lastSbusFrameMs = lastSbusFrameMs;
    in.sbusFailsafe    = sbus_data.failsafe;
    statusLed.setRgbOrder(g_led_rgb);
    // Doppelblitz gibt es hier nur bei doppelter Adresse -> blau
    // v5.01: zweite Funk-Zentrale = gelber Doppelblitz (sonstiger Fehler)
    bool dup = g_ledConfigError || funk.dupAddr();
    in.configError = dup || funk.conflict();
    statusLed.update(statusLedMode(in, now), now, dup, webui_isApActive());
}

#if !defined(WIFI_BOOT_PIN)
static FactoryButton bootBtn;   // v5.07, siehe bootButtonCheck()
#endif
// v5.07: waehrend die BOOT-Taste gehalten wird, zeigt die LED die Phase
// (blau = WLAN, rot blinkend = weiter halten, rot = jetzt loslassen = Reset)
static void showLed() {
#if !defined(WIFI_BOOT_PIN)
    unsigned long now = millis();
    uint8_t r, g, b;
    if (factoryButtonLook(bootBtn.phase(now), now, true, r, g, b)) { statusLed.writeRgb(r, g, b); return; }
#endif
    updateLed();
}

// ======== CRSF-Failsafe =========================================
// Nur BUS_OK setzen – kein ledcWrite() hier!
// Output() schaltet Ausgänge kontrolliert ab.
static void checkCrsfTimeout() {
    if (!rcIsCrsf(RC_System_boot)) return;
    if (millis() - lastCrsfPacket > CRSF_TIMEOUT_MS) {
        BUS_OK = false;
    }
}

// ======== SBUS-Zeitlimit (NEU v4.03) ============================
// Ohne SBUS-Frames (nicht nur Failsafe-Bit) gilt das Signal nach 1 s als
// weg (v5.12, vorher 10 s). lastSbusFrameMs wird beim Empfang jedes Frames
// gesetzt (loop()).
static constexpr unsigned long SBUS_TIMEOUT_MS = 1000;
static void checkSbusTimeout() {
    if (rcIsCrsf(RC_System_boot)) return;
    if (lastSbusFrameMs == 0 || millis() - lastSbusFrameMs > SBUS_TIMEOUT_MS) {
        BUS_OK = false;
    }
}

// ======== MultiSwitch-Decoder ===================================
static uint8_t compressSwitches(uint16_t state) {
    uint8_t result = 0;
    for (uint8_t i = 0; i < 8; i++) result |= ((state >> (i * 2)) & 0x1) << i;
    return result;
}

// MKan (NEU V3.00): prueft eine eingehende Multiswitch-Adresse zusaetzlich
// gegen die 2 frei konfigurierbaren Gruppenadressen (unabhaengig von
// modul_adress/einkanal_Data oben). Trifft eine davon zu, landet der
// 8-Bit-Wert in einkanal_Gruppe[g] und wird zu einkanal_Flat16 kombiniert -
// Grundlage fuer Ausgang_Kanal 80-95 in Output(). 1:1 uebernommen aus
// updateGroupFromAddress() im ESP32-RC-Sound-Projekt (firmware-v7).
static void updateGroupFromAddress(uint8_t addr, uint8_t bits) {
    for (uint8_t g = 0; g < MULTISW_NUM_GROUPS; g++) {
        if (EK_Gruppen_Adresse[g] != 255 && addr == (uint8_t)EK_Gruppen_Adresse[g]) {
            einkanal_Gruppe[g] = bits;
        }
    }
    // Bewusst per Hand aufgezaehlt (2 Gruppen) statt generisch geloopt -
    // siehe Kommentar bei MULTISW_NUM_GROUPS.
    einkanal_Flat16 = (uint16_t)einkanal_Gruppe[0]
                     | ((uint16_t)einkanal_Gruppe[1] << 8);
}

static void einkanalFunctionCRSF() {
    uint8_t WMcode  = crsf.get_cmd_buffer(5);
    uint8_t command = crsf.get_cmd_buffer(6);
    // v5.04: letztes Kommando fuer den Debug-Reiter merken (was schickt das Widget?)
    g_wmCmdCount++;
    for (uint8_t i = 0; i < 8; i++) g_wmLast[i] = crsf.get_cmd_buffer(3 + i);
    g_wmLastHit = false;
    if (WMcode != Multiswitch) return;
    if (command == MWset4m) {
        uint8_t count = min((uint8_t)crsf.get_cmd_buffer(7), (uint8_t)7);
        for (uint8_t i = 0; i < count; i++)
            if (crsf.get_cmd_buffer(8 + (3 * i)) == (uint8_t)modul_adress) g_wmLastHit = true;
    } else {
        g_wmLastHit = (crsf.get_cmd_buffer(7) == (uint8_t)modul_adress);
    }
    switch (command) {
        case MWset4: {
            uint8_t address = crsf.get_cmd_buffer(7);
            uint16_t state = ((uint16_t)crsf.get_cmd_buffer(8) << 8)
                           |             crsf.get_cmd_buffer(9);
            uint8_t bits = compressSwitches(state);
            if (address == (uint8_t)modul_adress) einkanal_Data = bits;
            updateGroupFromAddress(address, bits);  // NEU V3.00: MKan
            break;
        }
        case MWset4m: {
            uint8_t count = min((uint8_t)crsf.get_cmd_buffer(7), (uint8_t)7);
            for (uint8_t i = 0; i < count; i++) {
                uint8_t address = crsf.get_cmd_buffer(8 + (3 * i));
                uint16_t state = ((uint16_t)crsf.get_cmd_buffer(9  + (3*i)) << 8)
                               |             crsf.get_cmd_buffer(10 + (3*i));
                uint8_t bits = compressSwitches(state);
                if (address == (uint8_t)modul_adress) einkanal_Data = bits;
                updateGroupFromAddress(address, bits);  // NEU V3.00: MKan
            }
            break;
        }
        case MWset: {
            uint8_t address = crsf.get_cmd_buffer(7);
            if (address == (uint8_t)modul_adress)
                einkanal_Data = crsf.get_cmd_buffer(8);
            break;
        }
        // NEU v0.14: MWprop – setzt duty-Wert für proportionale PWM-Ausgänge
        case MWprop: {
            uint8_t address = crsf.get_cmd_buffer(7);
            if (address == (uint8_t)modul_adress) {
                uint8_t channel = crsf.get_cmd_buffer(8);
                uint8_t duty    = crsf.get_cmd_buffer(9); // 0-100%
                if (channel < 8) {
                    // MWprop sendet Prozent (0-100), PWM braucht 0-255
                    wm_prop_value[channel] = (uint8_t)((uint16_t)duty * 255 / 100);
                }
            }
            break;
        }
    }
}

// ======== SBUS-Einkanal-Decoder =================================
static void einkanalFunctionSBUS(uint16_t channel) {
    einkanal_Data = channel;
    if (einkanal_mode == 0) {
        switch (RC_System) {
            case 0: einkanal_Data /= 8; break;
            case 1:
                einkanal_Data = constrain(einkanal_Data, 206, 1837);
                einkanal_Data = ((einkanal_Data - 206) * 10 + 20) / 64;
                break;
            case 2: {
                float v = ((float)einkanal_Data - 172.0f + 1.5f) * 0.155677655677655f;
                einkanal_Data = (uint16_t)v;
                break;
            }
        }
    } else if (einkanal_mode >= 10) {
        uint16_t n = 0;
        switch (RC_System) {
            case 0: n = (channel >= 172) ? (channel - 172 + 1) : 0; break;
            case 1: n = (channel >= 220) ? (channel - 220)     : 0; n += (n >> 6); break;
            case 2: n = (channel >= 172) ? (channel - 172)     : 0; break;
        }
        uint8_t v       = (uint8_t)(n >> 4);
        uint8_t address = (v >> 4) & 0b11;
        uint8_t sw      = (v >> 1) & 0b111;
        uint8_t state   = v & 0b1;
        if (address == (uint8_t)(einkanal_mode - 10))
            bitWrite(einkanal_SpeicherWM, sw, state);
        einkanal_Data = einkanal_SpeicherWM;
    }
}

// ======== SBUS-MKan-Gruppen-Decoder (NEU V3.00) ==================
// SBUS-Pendant zu updateGroupFromAddress(): SBUS kennt keine adressierten
// Pakete, daher braucht jede MKan-Gruppe hier einen eigenen, fest
// zugewiesenen SBUS-Kanal (SBUS_Gruppen_Channel[g]) statt einer frei
// waehlbaren Busadresse. SBUS_Gruppen_Mode[g] uebernimmt dieselbe
// Werte-/Bedeutungskonvention wie einkanal_mode oben:
//   0     = "Normal"  - kompletter 8-Bit-Kanalwert (ch/8) direkt uebernehmen
//   10-13 = "WM Adr 0..3" - amplituden-codierter WM-Modus, bitweise
//           akkumuliert (wie einkanal_mode>=10 oben) - bewusst als
//           eigenstaendige Funktion gehalten statt mit einkanalFunctionSBUS()
//           zusammengelegt, um die bestehende, funktionierende Einzelkanal-
//           Auswertung nicht anzufassen.
// Ergebnis landet in einkanal_Gruppe[g] und wird wie bei
// updateGroupFromAddress() zu einkanal_Flat16 kombiniert.
static void einkanalFunctionSBUSGroup(uint8_t g, uint16_t channel) {
    if (SBUS_Gruppen_Mode[g] == 0) {
        einkanal_Gruppe[g] = (uint8_t)(channel / 8);
    } else {
        uint16_t n = 0;
        switch (RC_System) {
            case 0: n = (channel >= 172) ? (channel - 172 + 1) : 0; break;
            case 1: n = (channel >= 220) ? (channel - 220)     : 0; n += (n >> 6); break;
            case 2: n = (channel >= 172) ? (channel - 172)     : 0; break;
        }
        uint8_t v       = (uint8_t)(n >> 4);
        uint8_t address = (v >> 4) & 0b11;
        uint8_t sw      = (v >> 1) & 0b111;
        uint8_t state   = v & 0b1;
        if (address == (uint8_t)(SBUS_Gruppen_Mode[g] - 10))
            bitWrite(einkanal_SpeicherWM_Grp[g], sw, state);
        einkanal_Gruppe[g] = einkanal_SpeicherWM_Grp[g];
    }
    einkanal_Flat16 = (uint16_t)einkanal_Gruppe[0]
                     | ((uint16_t)einkanal_Gruppe[1] << 8);
}

// ======== CRSF LUA / TBS Agent Parameter-System ========================
// v5.05: Feld-IDs neu durchnummeriert (lueckenlos 1..34). Statt je einem
// Ordner pro Ausgang (8 x 9 Felder) gibt es einen Ordner "Ausgaenge" mit
// Auswahl "Ausgang Nr", gleiches Muster wie der Ordner "Sounds" der
// Soundmodule. Das ELRS-Lua laedt nach einer Aenderung von "Ausgang Nr" die
// Zahlen-/Auswahlfelder des Ordners neu, darum ist "Name" eine Auswahl mit
// nur einem Eintrag statt eines Info-Felds.
//    0: Root  1: Info Version
//    2: Folder "Global"  {3 Switch Addr, 4 SBUS EK Kanal, 25 LED Farbfolge, 26 Platine}
//    5: Folder "Ausgaenge" {6..15}
//       6 Sel Ausgang Nr (nur Auswahl, nicht gespeichert)  7 Sel Name (nur Anzeige)
//       8 Sel Ausgang-Quelle  9 U8 Bit Nr / RC-Kanal Nr  10 Sel Blink
//      11 U8 Blink AN *10ms  12 U8 Blink AUS *10ms  13 Sel PWM Modus
//      14 U8 PWM Festwert  15 Sel Test
//   16: Folder "WLAN" {17 Auto-Failsafe, 18 Auto Timeout, 19 Dauerhaft an}
//   20: Folder "UART B/C" {21 UART B, 22 UART C, 23 UART B Baud, 24 UART C Baud,
//       35 LiPo Sensor 1, 36 LiPo Sensor 2, 37 LiPo Quelle (v5.06, nur bei S.Port)}
//   27: Folder "Funk" {28 Betrieb, 29 Kennung, 30 Kanal, 31 Leistung,
//       32 Kanaele alle, 33 Rueckkanal, 34 Info Verbindung}

// ── CRSF-Geraeteadresse + Ping-Slot aus der WM-Adresse (uebernommen aus Soundmodul v1.24) ──
// Adresse = 0xC0 + modul_adress; Slot = (Adresse-0xC0)*2; Antwort erst im eigenen
// Zeit-Slot, damit sich die Geraeteantworten mehrerer Module nicht ueberlappen.
#define CRSF_SLOT_MS 5
static inline uint8_t  crsfAddrFromWM()  { return 0xC0 + (uint8_t)constrain(modul_adress, 0, 15); }
static inline uint16_t crsfSlotDelayMs() { return (uint16_t)((uint8_t)constrain(modul_adress, 0, 15) * 2) * CRSF_SLOT_MS; }

// Ausgang_Kanal[x] -> Quelle (0=Einzelkanal,1=Kanal_L,2=Kanal_H,3=MKan1,4=MKan2)
// + Kanalnummer (1-basiert). MKan1/MKan2 (NEU V3.00) nutzen Ausgang_Kanal
// 80-87/88-95 (siehe Output()); die Gruppenadressen/-kanaele dafuer werden
// aktuell NUR ueber die Web-UI konfiguriert (EK_Gruppen_Adresse[]/
// SBUS_Gruppen_Channel[]/SBUS_Gruppen_Mode[]), nicht ueber dieses Lua-Menue.
static uint8_t getKanalQuelle(int x) {
    int k = Ausgang_Kanal[x];
    if (k < 20) return 0;
    if (k < 40) return 1;
    if (k < 60) return 2;
    if (k < 88) return 3;
    return 4;
}
static uint8_t getKanalNr(int x) {
    int k = Ausgang_Kanal[x];
    if (k < 20) return k + 1;       // Einzelkanal: Bit 1-8
    if (k < 40) return k - 20 + 1; // Kanal_L: Kanal 1-16
    if (k < 60) return k - 40 + 1; // Kanal_H: Kanal 1-16
    if (k < 88) return k - 80 + 1; // MKan1: Bit 1-8
    return k - 88 + 1;              // MKan2: Bit 1-8
}
static void setKanalQuelleNr(int x, uint8_t quelle, uint8_t nr) {
    uint8_t idx = (nr > 0) ? nr - 1 : 0; // 0-basiert
    if (quelle == 0) Ausgang_Kanal[x] = min(idx, (uint8_t)7);  // Einzelkanal: 0-7
    else if (quelle == 1) Ausgang_Kanal[x] = 20 + min(idx, (uint8_t)15); // Kanal_L
    else if (quelle == 2) Ausgang_Kanal[x] = 40 + min(idx, (uint8_t)15); // Kanal_H
    else if (quelle == 3) Ausgang_Kanal[x] = 80 + min(idx, (uint8_t)7);  // MKan1: 80-87
    else Ausgang_Kanal[x] = 88 + min(idx, (uint8_t)7);                  // MKan2: 88-95
}

// PWM-Modus: 0=Festwert, 1=MWprop, 2=Kanal (v5.12, pwm_wert 300-315)
static uint8_t getPwmModus(int x) {
    if (pwm_wert[x] >= PWM_CHANNEL_OFFSET && pwm_wert[x] < PWM_CHANNEL_OFFSET + 16) return 2;
    return isMwProp(pwm_wert[x]) ? 1 : 0;
}

// ── Lua Funk 27-34 (v5.01, seit v5.05 neue IDs), wirken nach einem Neustart ──
//   27: Folder "Funk"            28: Sel  "Betrieb (Neustart)" Kabel;Zentrale;Teilnehmer
//   29: U8 "Kennung"  30: U8 "Kanal"  31: Sel "Leistung"
//   32: Sel "Kanaele alle" (Zentrale)   33: Sel "Rueckkanal" (Teilnehmer)
//   95: Info "Verbindung"
static uint8_t luaGetFunkMode(uint8_t)            { return RC_System >= 5 && RC_System <= 7 ? RC_System - 4 : 0; }
static void    luaSetFunkMode(uint8_t, uint8_t v) { RC_System = 4 + (v > 3 ? 3 : v); nvsSave(); }   // v5.19: 3 = WM-Master
static uint8_t luaGetFunk(uint8_t i) {
    switch (i) {
        case 0: return g_funk.id;
        case 1: return g_funk.ch;
        case 2: return funkPwrIndex(g_funk.pwr);
        case 3: return funkRateIndex(g_funk.rateMs);
        default: return g_funk.back ? 1 : 0;
    }
}
static void luaSetFunk(uint8_t i, uint8_t v) {
    switch (i) {
        case 0: g_funk.id = v; break;
        case 1: g_funk.ch = v; break;
        case 2: g_funk.pwr = FUNK_PWR_VALUES[v < FUNK_PWR_COUNT ? v : FUNK_PWR_COUNT - 1]; break;
        case 3: g_funk.rateMs = FUNK_RATE_VALUES[v < FUNK_RATE_COUNT ? v : FUNK_RATE_COUNT - 1]; break;
        default: g_funk.back = (v != 0); break;
    }
    funkConfigClamp(g_funk);
    nvsSave();
}
static void luaShowFunkFolder(uint8_t, LuaView& v, char* buf) {
    if (!funk.active()) { v.name = "Funk (aus)"; return; }
    snprintf(buf, LUA_VIEW_BUF, "Funk (%s, %s)", funkRoleName(funk.role()),
             funk.connected() ? "verbunden" : "keine Verbindung");
    v.name = buf;
}
// Einstellungen nur sichtbar, wenn Funk gewaehlt ist
static void luaViewFunkSet(uint8_t, LuaView& v, char*) { if (RC_System < 5) v.hidden = true; }
// v5.19: beim WM-Master gilt die Bindephrase statt der Kennung, der Kanal ist nur der Startkanal der Suche
// v5.20: mit Bindephrase (WebUI) zaehlt bei Zentrale/Teilnehmer die UID, die Kennung ist dann ohne Wirkung
static void luaViewFunkId(uint8_t, LuaView& v, char*) {
    if (RC_System < 5 || RC_System == 7) v.hidden = true;
    else if (g_funk.ownUidSet) v.name = "Kennung (Phrase gilt)";
}
static void luaViewFunkCh(uint8_t, LuaView& v, char*) {
    if (RC_System < 5) v.hidden = true;
    else if (RC_System == 7) v.name = "Startkanal (Neustart)";
}
static void luaViewFunkRate(uint8_t, LuaView& v, char*) { if (RC_System != 5) v.hidden = true; }
static void luaViewFunkBack(uint8_t, LuaView& v, char*) { if (RC_System != 6 && RC_System != 7) v.hidden = true; }
static void luaViewFunkInfo(uint8_t, LuaView& v, char* buf) {
    if (RC_System_boot == 7 && !g_funk.uidSet) { v.text = "Bindephrase fehlt (WebUI)"; return; }
    if (!funk.active()) { v.text = "Funk aus"; return; }
    if (funk.role() == FUNK_WM) {   // v5.19
        if (!funk.wmMasterFound()) { snprintf(buf, LUA_VIEW_BUF, "suche Master, K%u", (unsigned)funk.channel()); v.text = buf; return; }
        if (funk.wmSlot() == WM_NO_SLOT) { v.text = "melde an..."; return; }
        snprintf(buf, LUA_VIEW_BUF, "Platz %u K%u %s", (unsigned)funk.wmSlot() + 1, (unsigned)funk.channel(),
                 funk.wmChannelsValid() ? "ok" : "ELRS weg");
        v.text = buf;
        return;
    }
    if (funk.conflict()) { v.text = "2. Zentrale!"; return; }
    if (!funk.connected()) { v.text = "keine Gegenstelle"; return; }
    snprintf(buf, LUA_VIEW_BUF, "%u Geg., %.1f%% Verl., %d dBm",
             (unsigned)funk.partnerCount(), funk.worstLoss(), (int)funk.worstRssi());
    v.text = buf;
}

// ── Lua-Menue als Tabelle (v4.05, RC_Common lua_menu.h) ──────────────
// Jeder Eintrag steht einmal in buildLuaMenu(), Senden und Schreiben
// laufen generisch ueber luaMenu. Lese-/Schreibfunktionen bekommen als
// Argument die Ausgang- bzw. UART-Nummer. Schreiben ist auf min/max der
// gerade gesendeten Ansicht begrenzt.
static constexpr uint8_t OUTS_FI          = 5;    // v5.05: Ordner "Ausgaenge"
static constexpr uint8_t CRSF_PARAM_COUNT = 61;   // v5.31: Test (61), v5.27: Neustart (60), v5.24: Leck UART C (54-59); v5.06: +3 LiPo (35-37), v5.07: Werkseinstellung (38-41), v5.08: Leck (42-46), v5.10: Leck Schwelle (47), v5.12: PWM Kanal, Failsafe, Leck-Aktion (48-53)
static LuaItem luaItems[CRSF_PARAM_COUNT + 1];
static LuaMenu luaMenu(luaItems, CRSF_PARAM_COUNT + 1);

static uint8_t luaGetAddr(uint8_t)              { return (uint8_t)modul_adress; }
void applyModulAddress() { crsf.setDeviceAddress(crsfAddrFromWM()); funk.setCrsfAddr(crsfAddrFromWM()); }
static void    luaSetAddr(uint8_t, uint8_t v)   { modul_adress = v; applyModulAddress(); nvsSave(); }
static uint8_t luaGetCrsfCh(uint8_t)            { return (uint8_t)CRSF_Channel; }
static void    luaSetCrsfCh(uint8_t, uint8_t v) { CRSF_Channel = v; nvsSave(); }

// Lua-Menue uebersichtlicher (RC_Common 1.3.0, wie RC-Multiswitch-Sound v1.05):
// Felder ohne Wirkung werden ausgeblendet (CRSF hidden, Feld-IDs bleiben),
// Ordnernamen zeigen den aktuellen Wert. Das Lua gibt es nur bei CRSF, Feld 4
// ist trotz des alten Namens "CRSF Kanal" der SBUS-Kanal fuer den Einkanal-
// Empfang und hat dort keine Wirkung.
static void luaHideSbusOnly(uint8_t, LuaView& v, char*) {
    if (rcIsCrsf(RC_System_boot)) v.hidden = true;
}
static uint8_t luaGetLedRgb(uint8_t)            { return g_led_rgb ? 0 : 1; }   // v4.10
static void    luaSetLedRgb(uint8_t, uint8_t v) { g_led_rgb = (v == 0); nvsSave(); }

// v5.00: Platine (nur klassischer ESP32 waehlbar), wirkt nach Neustart
static uint8_t luaGetBoard(uint8_t)            { return g_board; }
static void    luaSetBoard(uint8_t, uint8_t v) { g_board = boardClamp(v); nvsSave(); }
// v5.27: Lua "Neustart" (RC_Common rc_restart.h): speichert und startet 500 ms
// spaeter neu, ein eingeschaltetes WLAN bleibt an
static uint8_t luaGetRestart(uint8_t)            { return rcRestartPending() ? 1 : 0; }
static void    luaSetRestart(uint8_t, uint8_t v) { if (v) rcRestartRequest(); }

static void luaShowGlobalFolder(uint8_t, LuaView& v, char* buf) {
    snprintf(buf, LUA_VIEW_BUF, "Global (Adr %d)", (int)modul_adress);
    v.name = buf;
}

static uint8_t luaGetQuelle(uint8_t x)            { return getKanalQuelle(x); }
static void    luaSetQuelle(uint8_t x, uint8_t v) { setKanalQuelleNr(x, v, getKanalNr(x)); nvsSave(); }  // Nr bleibt
static uint8_t luaGetNr(uint8_t x)                { return getKanalNr(x); }
static void    luaSetNr(uint8_t x, uint8_t v)     { setKanalQuelleNr(x, getKanalQuelle(x), v); nvsSave(); }
// v5.31: zwei Felder statt Umbenennen. Das ELRS-Lua liest den Namen eines
// Feldes nur beim ersten Laden, das Ein-/Ausblenden dagegen bei jeder Aenderung.
static bool    luaQuelleIstKanal(uint8_t x) { uint8_t q = getKanalQuelle(x); return q == 1 || q == 2; }   // Kanal_L/Kanal_H
static void    luaViewBitNr(uint8_t x, LuaView& v, char*)   { if (luaQuelleIstKanal(x))  v.hidden = true; }   // Bit 1-8
static void    luaViewKanalNr(uint8_t x, LuaView& v, char*) { if (!luaQuelleIstKanal(x)) v.hidden = true; }   // RC-Kanal 1-16

static uint8_t luaGetBlink(uint8_t x) { return ((mode[x] >> 8) & 0xFF) ? 1 : 0; }
static void    luaSetBlink(uint8_t x, uint8_t v) {
    if (v == 0) {
        mode[x] = 0;
    } else {
        uint8_t mH = (mode[x] >> 8) & 0xFF;
        uint8_t mL =  mode[x]        & 0xFF;
        if (!mH) mH = 10;
        if (!mL) mL = 10;
        mode[x] = ((uint16_t)mH << 8) | mL;
    }
    nvsSave();
}
// Blinkzeiten nur bei "Blinken" sichtbar
static void luaViewBlinkTime(uint8_t x, LuaView& v, char*) {
    if (!((mode[x] >> 8) & 0xFF)) v.hidden = true;
}
static uint8_t luaGetBlinkOn(uint8_t x)  { uint8_t mH = (mode[x] >> 8) & 0xFF; return mH ? mH : 10; }
static void    luaSetBlinkOn(uint8_t x, uint8_t v)  { mode[x] = ((uint16_t)v << 8) | (mode[x] & 0xFF); nvsSave(); }
static uint8_t luaGetBlinkOff(uint8_t x) { uint8_t mL = mode[x] & 0xFF; return mL ? mL : 10; }
static void    luaSetBlinkOff(uint8_t x, uint8_t v) { mode[x] = (mode[x] & 0xFF00) | v; nvsSave(); }

static uint8_t luaGetPwmModus(uint8_t x) { return getPwmModus(x); }
static void    luaSetPwmModus(uint8_t x, uint8_t v) {
    uint8_t alt = getPwmModus(x);
    if (v == alt) return;
    if (v == 1) {
        if (!rcIsCrsf(RC_System_boot)) return;   // MWprop nur bei CRSF
        pwm_wert[x] = PWM_MWPROP_OFFSET + x;   // MWprop
        einkanal_Data |= (1 << x);    // Ausgang einschalten
    } else if (v == 2) {
        pwm_wert[x] = PWM_CHANNEL_OFFSET;   // v5.12: Kanal 1, Nummer im Feld "PWM Kanal"
    } else {
        pwm_wert[x] = 255;            // zurueck auf Festwert
    }
    nvsSave();
}
static void luaViewPwmModus(uint8_t, LuaView& v, char*) {
    if (!rcIsCrsf(RC_System_boot)) v.text = "Festwert;(nur CRSF);RC-Kanal";   // MWprop nur bei CRSF
}
static uint8_t luaGetPwm(uint8_t x)            { return (uint8_t)pwm_wert[x]; }
static void    luaSetPwm(uint8_t x, uint8_t v) { pwm_wert[x] = v; nvsSave(); }
// Bei MWprop bleibt "PWM Festwert" ein Zahlenfeld, nur gesperrt (min = max).
// Als Info-Feld wuerde es das ELRS-Lua-Skript nach dem Zurueckstellen auf
// "Festwert" nicht neu laden (es laedt nur Zahlen-/Auswahlfelder nach) - der
// Festwert liess sich dann erst nach Verlassen des Menues einstellen.
static void    luaViewPwm(uint8_t x, LuaView& v, char*) {
    if (getPwmModus(x) == 0) return;
    v.min = v.max = v.value;
    v.hidden = true;   // bei MWprop/Kanal ausgeblendet (Typ bleibt Zahl)
}
// v5.12: PWM aus RC-Kanal 1-16 (pwm_wert 300-315)
static uint8_t luaGetPwmKanal(uint8_t x) {
    return getPwmModus(x) == 2 ? (uint8_t)(pwm_wert[x] - PWM_CHANNEL_OFFSET + 1) : 1;
}
static void    luaSetPwmKanal(uint8_t x, uint8_t v) {
    if (getPwmModus(x) != 2) return;
    pwm_wert[x] = PWM_CHANNEL_OFFSET + constrain((int)v, 1, 16) - 1;
    nvsSave();
}
static void    luaViewPwmKanal(uint8_t x, LuaView& v, char*) { if (getPwmModus(x) != 2) v.hidden = true; }
// v5.12: Failsafe und Leck-Aktion je Ausgang
static uint8_t luaGetFsMode(uint8_t x)            { return fs_mode[x]; }
static void    luaSetFsMode(uint8_t x, uint8_t v) { fs_mode[x] = v < FS_MODE_COUNT ? v : 0; nvsSave(); }
static uint8_t luaGetFsPwm(uint8_t x)             { return fs_pwm[x]; }
static void    luaSetFsPwm(uint8_t x, uint8_t v)  { fs_pwm[x] = v; nvsSave(); }
static void    luaViewFsPwm(uint8_t x, LuaView& v, char*) { if (fs_mode[x] < 2) v.hidden = true; }
static uint8_t luaGetLkMode(uint8_t x)            { return lk_mode[x]; }
static void    luaSetLkMode(uint8_t x, uint8_t v) { lk_mode[x] = v < LK_MODE_COUNT ? v : 0; nvsSave(); }
static uint8_t luaGetLkPwm(uint8_t x)             { return lk_pwm[x]; }
static void    luaSetLkPwm(uint8_t x, uint8_t v)  { lk_pwm[x] = v; nvsSave(); }
static uint8_t luaGetTest(uint8_t)             { return 0; }
static void    luaSetTest(uint8_t x, uint8_t v) {
    if (v) einkanal_Data |=  (1 << x);
    else   einkanal_Data &= ~(1 << x);
}

// ── Ordner "Ausgaenge" (v5.05, wie Ordner "Sounds" der Soundmodule) ──────
// "Ausgang Nr" waehlt nur aus, welcher Ausgang gerade bearbeitet wird (nicht
// gespeichert). Die Felder darunter lesen und schreiben den gewaehlten
// Ausgang ueber die Funktionen oben (Argument = Ausgang 0-7).
static uint8_t luaOutSel = 0;   // 0..7
static uint8_t luaGetOutNr(uint8_t)                  { return luaOutSel; }
static void    luaSetOutNr(uint8_t, uint8_t v)       { if (v < 8) luaOutSel = v; }
static uint8_t luaGetZero(uint8_t)                   { return 0; }
static void luaShowOutName(uint8_t, LuaView& v, char* buf) {
    snprintf(buf, LUA_VIEW_BUF, "%s", Ausgang_Name[luaOutSel]);
    v.text = buf;
    v.max  = 0;
    v.value = 0;
}
static uint8_t luaGetSelQuelle(uint8_t)              { return luaGetQuelle(luaOutSel); }
static void    luaSetSelQuelle(uint8_t, uint8_t v)   { luaSetQuelle(luaOutSel, v); }
static uint8_t luaGetSelNr(uint8_t)                  { return luaGetNr(luaOutSel); }
static void    luaSetSelNr(uint8_t, uint8_t v)       { luaSetNr(luaOutSel, v); }
static void    luaViewSelBitNr(uint8_t, LuaView& v, char* b)   { luaViewBitNr(luaOutSel, v, b); }
static void    luaViewSelKanalNr(uint8_t, LuaView& v, char* b) { luaViewKanalNr(luaOutSel, v, b); }
static uint8_t luaGetSelBlink(uint8_t)               { return luaGetBlink(luaOutSel); }
static void    luaSetSelBlink(uint8_t, uint8_t v)    { luaSetBlink(luaOutSel, v); }
static void    luaViewSelBlinkTime(uint8_t, LuaView& v, char* b) { luaViewBlinkTime(luaOutSel, v, b); }
static uint8_t luaGetSelBlinkOn(uint8_t)             { return luaGetBlinkOn(luaOutSel); }
static void    luaSetSelBlinkOn(uint8_t, uint8_t v)  { luaSetBlinkOn(luaOutSel, v); }
static uint8_t luaGetSelBlinkOff(uint8_t)            { return luaGetBlinkOff(luaOutSel); }
static void    luaSetSelBlinkOff(uint8_t, uint8_t v) { luaSetBlinkOff(luaOutSel, v); }
static uint8_t luaGetSelPwmModus(uint8_t)            { return luaGetPwmModus(luaOutSel); }
static void    luaSetSelPwmModus(uint8_t, uint8_t v) { luaSetPwmModus(luaOutSel, v); }
static uint8_t luaGetSelPwm(uint8_t)                 { return luaGetPwm(luaOutSel); }
static void    luaSetSelPwm(uint8_t, uint8_t v)      { luaSetPwm(luaOutSel, v); }
static void    luaViewSelPwm(uint8_t, LuaView& v, char* b) { luaViewPwm(luaOutSel, v, b); }
static void    luaSetSelTest(uint8_t, uint8_t v)     { luaSetTest(luaOutSel, v); }
// v5.12
static uint8_t luaGetSelPwmKanal(uint8_t)            { return luaGetPwmKanal(luaOutSel); }
static void    luaSetSelPwmKanal(uint8_t, uint8_t v) { luaSetPwmKanal(luaOutSel, v); }
static void    luaViewSelPwmKanal(uint8_t, LuaView& v, char* b) { luaViewPwmKanal(luaOutSel, v, b); }
static uint8_t luaGetSelFsMode(uint8_t)              { return luaGetFsMode(luaOutSel); }
static void    luaSetSelFsMode(uint8_t, uint8_t v)   { luaSetFsMode(luaOutSel, v); }
static uint8_t luaGetSelFsPwm(uint8_t)               { return luaGetFsPwm(luaOutSel); }
static void    luaSetSelFsPwm(uint8_t, uint8_t v)    { luaSetFsPwm(luaOutSel, v); }
static void    luaViewSelFsPwm(uint8_t, LuaView& v, char* b) { luaViewFsPwm(luaOutSel, v, b); }
static uint8_t luaGetSelLkMode(uint8_t)              { return luaGetLkMode(luaOutSel); }
static void    luaSetSelLkMode(uint8_t, uint8_t v)   { luaSetLkMode(luaOutSel, v); }
static uint8_t luaGetSelLkPwm(uint8_t)               { return luaGetLkPwm(luaOutSel); }
static void    luaSetSelLkPwm(uint8_t, uint8_t v)    { luaSetLkPwm(luaOutSel, v); }

// WLAN 17-19 (bis v5.04: 78-80): rein persistierend, wirkt beim naechsten Timeout bzw. Booten
// (kein WLAN-Start aus dem CRSF-Handler, Lehre aus dem Soundmodul v7.15)
static uint8_t luaGetWifiAuto(uint8_t)              { return g_wifi_auto ? 1 : 0; }
static void    luaSetWifiAuto(uint8_t, uint8_t v)   { g_wifi_auto = (v != 0); nvsSave(); }
static uint8_t luaGetWifiTo(uint8_t)                { return (uint8_t)constrain(g_wifi_auto_timeout, 5, 240); }
static void    luaSetWifiTo(uint8_t, uint8_t v)     { g_wifi_auto_timeout = v; nvsSave(); }
static uint8_t luaGetWifiAlways(uint8_t)            { return g_wifi_always_on ? 1 : 0; }
static void    luaSetWifiAlways(uint8_t, uint8_t v) { g_wifi_always_on = (v != 0); nvsSave(); }

// UART B/C 21-24 (bis v5.04: 82-85): wirken nach einem Neustart (UARTs starten in setup())
static uint8_t luaGetRole(uint8_t i)            { return g_port_role[i]; }
static void    luaSetRole(uint8_t i, uint8_t v) { setPortRole(i, v); nvsSave(); }
static uint8_t luaGetBaud(uint8_t i)            { return uartBaudToIndex(g_port_baud[i]); }
// Rollen im Ordnernamen, Baudrate nur bei aktivem Port sichtbar
static void luaShowUartFolder(uint8_t, LuaView& v, char* buf) {
#if defined(UART_C_SERIAL)
    snprintf(buf, LUA_VIEW_BUF, "UART B/C (%s, %s)", uartRoleName(g_port_role[0]), uartRoleName(g_port_role[1]));
#else
    snprintf(buf, LUA_VIEW_BUF, "UART B (%s)", uartRoleName(g_port_role[0]));
#endif
    v.name = buf;
}
static void luaViewBaud(uint8_t i, LuaView& v, char*) {
    if (g_port_role[i] == 0) v.hidden = true;
}
static void luaHideAlways(uint8_t, LuaView& v, char*) { v.hidden = true; }   // Feld ohne Hardware
static void    luaSetBaud(uint8_t i, uint8_t v) { g_port_baud[i] = uartBaudFromIndex(v); nvsSave(); }
// v5.06: S.Port-Sensoren 35-37, wirken sofort; sichtbar, wenn ein Port S.Port ist
static uint8_t luaGetSportId(uint8_t i)            { uint8_t x = sportPollToIndex(g_sport_poll[i]); return x < SPORT_ID_COUNT ? x : 1; }
static void    luaSetSportId(uint8_t i, uint8_t v) { g_sport_poll[i] = sportPollFromIndex(v); nvsSave(); }
static uint8_t luaGetSportSrc(uint8_t)             { return g_sport_src; }
static void    luaSetSportSrc(uint8_t, uint8_t v)  { g_sport_src = sportSourceClamp(v); nvsSave(); }
static void luaViewSport(uint8_t, LuaView& v, char*) {
    bool on = false;
    for (uint8_t i = 0; i < UART_PORT_COUNT; i++) if (g_port_role[i] == UROLE_SPORT) on = true;
#if !defined(UART_B_SERIAL)
    on = false;
#endif
    if (!on) v.hidden = true;
}

// v5.08: Leckagesensor (RC_Common leakLuaAdd), Felder nur sichtbar, wenn
// ein Port die Rolle Leck hat
static bool leakRoleSelected() {
#if defined(UART_B_SERIAL)
    for (uint8_t i = 0; i < UART_PORT_COUNT; i++) if (g_port_role[i] == UROLE_LECK) return true;
#endif
    return false;
}
static void leakSaveHook() { nvsSave(); }
// v5.24: je UART ein Fuehler, Felder nur bei Rolle Leck am jeweiligen UART
static bool leakRoleSelectedB() { return UART_PORT_COUNT > 0 && g_ports[0].ser && g_port_role[0] == UROLE_LECK; }
static bool leakRoleSelectedC() { return UART_PORT_COUNT > 1 && g_port_role[1] == UROLE_LECK; }
static const LeakLuaHooks LEAK_HOOKS  = {&g_leak[0], leakSaveHook, leakRoleSelectedB};
static const LeakLuaHooks LEAK2_HOOKS = {&g_leak[1], leakSaveHook, leakRoleSelectedC};
// v5.12: Leck-Aktion nur sichtbar, wenn ein Port die Rolle Leck hat
static void luaViewSelLkMode(uint8_t, LuaView& v, char*) { if (!leakRoleSelected()) v.hidden = true; }
static void luaViewSelLkPwm(uint8_t, LuaView& v, char*) {
    if (!leakRoleSelected() || lk_mode[luaOutSel] == 0 || lk_mode[luaOutSel] == 5) v.hidden = true;
}
static uint8_t luaGetLeakRun(uint8_t)            { return g_leak_run; }
static void    luaSetLeakRun(uint8_t, uint8_t v) { g_leak_run = v; nvsSave(); }
static void    luaViewLeakRun(uint8_t, LuaView& v, char*) { if (!leakRoleSelected()) v.hidden = true; }

static void buildLuaMenu() {
    LuaMenu& m = luaMenu;
    m.clear();
    m.folder(0, 0, "");
    // v4.07: Text aus Version, damit er nicht mehr veraltet (stand auf v4.05)
    static char luaVersionText[16];
    snprintf(luaVersionText, sizeof(luaVersionText), "v%d.%02d %s", Version / 100, Version % 100, boardName());
    m.info(1, 0, "Version", luaVersionText);
    m.folder(2, 0, "Global")->view = luaShowGlobalFolder;
    m.u8(3, 2, "Switch Addr", 0, 20, "", luaGetAddr, luaSetAddr);
    m.u8(4, 2, "SBUS EK Kanal", 0, 15, "", luaGetCrsfCh, luaSetCrsfCh)->view = luaHideSbusOnly;
#if STATUS_LED_WS2812
    m.select(25, 2, "LED Farbfolge", "RGB (S3-Zero);GRB", luaGetLedRgb, luaSetLedRgb);   // v4.10
#else
    m.info(25, 2, "LED Farbfolge", "keine RGB-LED")->view = luaHideAlways;
#endif
#if BOARD_SELECTABLE
    m.select(26, 2, "Platine (Neustart)", "RC-Modellbauer D1;Nachbau-TXRX-D1", luaGetBoard, luaSetBoard);   // v5.00
#else
    m.info(26, 2, "Platine", BOARD_VARIANT_NAMES[0]);   // v5.00: C3/S3 automatisch
#endif
    // v5.05: ein Ordner "Ausgaenge" mit Auswahl "Ausgang Nr"
    const uint8_t A = OUTS_FI;
    m.folder(A, 0, "Ausgaenge");
    m.select(A + 1, A, "Ausgang Nr", "1;2;3;4;5;6;7;8", luaGetOutNr, luaSetOutNr);
    m.select(A + 2, A, "Name", "-", luaGetZero, nullptr)->view = luaShowOutName;
    m.select(A + 3, A, "Ausgang-Quelle", "Einzelkanal;Kanal_L;Kanal_H;MKan1;MKan2", luaGetSelQuelle, luaSetSelQuelle);
    m.u8(A + 4, A, "Bit Nr", 1, 8, "", luaGetSelNr, luaSetSelNr)->view = luaViewSelBitNr;
    m.u8(A + 5, A, "RC-Kanal Nr", 1, 16, "", luaGetSelNr, luaSetSelNr)->view = luaViewSelKanalNr;   // v5.31
    m.select(A + 6, A, "Blink", "Dauerlicht;Blinken", luaGetSelBlink, luaSetSelBlink);
    m.u8(A + 7, A, "Blink AN *10ms", 1, 250, "", luaGetSelBlinkOn, luaSetSelBlinkOn)->view = luaViewSelBlinkTime;
    m.u8(A + 8, A, "Blink AUS *10ms", 1, 250, "", luaGetSelBlinkOff, luaSetSelBlinkOff)->view = luaViewSelBlinkTime;
    m.select(A + 9, A, "PWM Modus", "Festwert;MWprop (Kanal=Ausgang);RC-Kanal", luaGetSelPwmModus, luaSetSelPwmModus)->view = luaViewPwmModus;
    m.u8(A + 10, A, "PWM Festwert", 0, 255, "", luaGetSelPwm, luaSetSelPwm)->view = luaViewSelPwm;
    m.folder(16, 0, "WLAN");
    m.select(17, 16, "Auto-Failsafe", "Aus;Ein", luaGetWifiAuto, luaSetWifiAuto);
    m.u8(18, 16, "Auto Timeout", 5, 240, "s", luaGetWifiTo, luaSetWifiTo);
    m.select(19, 16, "Dauerhaft an", "Aus;Ein", luaGetWifiAlways, luaSetWifiAlways);
#if defined(UART_B_SERIAL)
    m.folder(20, 0, "UART B/C")->view = luaShowUartFolder;
    m.select(21, 20, "UART B (Neustart)", uartRoleOptions(), luaGetRole, luaSetRole, 0);
#else
    // v5.00: Basis/TXRX ohne UART B/C, Feld-IDs bleiben belegt
    m.folder(20, 0, "UART B/C")->view = luaHideAlways;
    m.info(21, 20, "UART B", "nicht vorhanden")->view = luaHideAlways;
#endif
#if defined(UART_C_SERIAL)
    m.select(22, 20, "UART C (Neustart)", uartRoleOptions(), luaGetRole, luaSetRole, 1);
#else
    m.info(22, 20, "UART C", "nicht vorhanden")->view = luaHideAlways;
#endif
#if defined(UART_B_SERIAL)
    m.select(23, 20, "UART B Baud", uartBaudOptions(), luaGetBaud, luaSetBaud, 0)->view = luaViewBaud;
#else
    m.info(23, 20, "UART B Baud", "nicht vorhanden")->view = luaHideAlways;
#endif
#if defined(UART_C_SERIAL)
    m.select(24, 20, "UART C Baud", uartBaudOptions(), luaGetBaud, luaSetBaud, 1)->view = luaViewBaud;
#else
    m.info(24, 20, "UART C Baud", "nicht vorhanden")->view = luaHideAlways;
#endif
    // v5.01: Funk (ESP-NOW)
    m.folder(27, 0, "Funk")->view = luaShowFunkFolder;
    m.select(28, 27, "Betrieb (Neustart)", "Kabel;Kabel + Funk (Zentrale);Funk (Teilnehmer);Funk (WM-Master)", luaGetFunkMode, luaSetFunkMode);
    m.u8(29, 27, "Kennung (Neustart)", 1, 255, "", luaGetFunk, luaSetFunk, 0)->view = luaViewFunkId;
    m.u8(30, 27, "Kanal (Neustart)", 1, 13, "", luaGetFunk, luaSetFunk, 1)->view = luaViewFunkCh;
    m.select(31, 27, "Leistung (Neustart)", FUNK_PWR_OPTIONS, luaGetFunk, luaSetFunk, 2)->view = luaViewFunkSet;
    m.select(32, 27, "Kanaele alle (Neustart)", FUNK_RATE_OPTIONS, luaGetFunk, luaSetFunk, 3)->view = luaViewFunkRate;
    m.select(33, 27, "Rueckkanal (Neustart)", "Aus;An", luaGetFunk, luaSetFunk, 4)->view = luaViewFunkBack;
    m.info(34, 27, "Verbindung", "")->view = luaViewFunkInfo;
    // v5.06: S.Port LiPo-Sensoren (Ordner UART B/C)
    m.select(35, 20, "LiPo Sensor 1", sportPollOptions(), luaGetSportId, luaSetSportId, 0)->view = luaViewSport;
    m.select(36, 20, "LiPo Sensor 2", sportPollOptions(), luaGetSportId, luaSetSportId, 1)->view = luaViewSport;
    m.select(37, 20, "LiPo Quelle", sportSourceOptions(), luaGetSportSrc, luaSetSportSrc)->view = luaViewSport;
    // v5.07: Ordner "Werkseinstellung" (RC_Common factory_reset.h, 4 IDs)
    factoryLuaAdd(m, 38);
    // v5.08: Leckagesensor (Ordner UART B/C)
    leakLuaAdd(m, 42, 20, &LEAK_HOOKS, 0, 'B');   // 42-47, v5.24: UART B
    // v5.12: PWM Kanal, Failsafe und Leck-Aktion (Ordner Ausgaenge), Nachlauf (UART B/C)
    m.u8(48, A, "PWM Kanal", 1, 16, "", luaGetSelPwmKanal, luaSetSelPwmKanal)->view = luaViewSelPwmKanal;
    m.select(49, A, "Failsafe", FS_MODE_OPTIONS, luaGetSelFsMode, luaSetSelFsMode);
    m.u8(50, A, "Failsafe PWM", 0, 255, "", luaGetSelFsPwm, luaSetSelFsPwm)->view = luaViewSelFsPwm;
    m.select(51, A, "Bei Leck", LK_MODE_OPTIONS, luaGetSelLkMode, luaSetSelLkMode)->view = luaViewSelLkMode;
    m.u8(52, A, "Leck PWM", 0, 255, "", luaGetSelLkPwm, luaSetSelLkPwm)->view = luaViewSelLkPwm;
    m.u8(53, 20, "Leck Nachlauf", 0, 250, "s", luaGetLeakRun, luaSetLeakRun)->view = luaViewLeakRun;
    static_assert(OUTS_FI + 10 + 1 == 16, "Lua-Feldnummern nicht lueckenlos");
    // v5.24: zweiter Leckagesensor an UART C (54-59)
    leakLuaAdd(m, 54, 20, &LEAK2_HOOKS, 1, 'C');
    // v5.27: Neustart (wie CRSF-Router), wirkt 500 ms nach der Antwort
    m.select(60, 0, "Neustart", "Nein;Jetzt", luaGetRestart, luaSetRestart);
    // v5.31: "Test" ans Ende des Ordners Ausgaenge (ID A + 10 ist jetzt PWM Festwert)
    m.select(61, A, "Test", "Aus;Ein", luaGetTest, luaSetSelTest);
    static_assert(42 + LEAK_LUA_FIELDS - 1 + 6 + LEAK_LUA_FIELDS + 1 + 1 == CRSF_PARAM_COUNT, "Lua-Feldnummern nicht lueckenlos");
}

// ======== Webinterface ==========================================





static bool leakActionActive(unsigned long now);   // v5.12, fuer /api/status
#include "webui.h"

// v5.27: einheitlicher Neustart (RC_Common rc_restart.h). Vor dem Neustart
// offene Einstellungen speichern; war der WLAN-AP an, ist er danach sofort
// wieder an (webui_init()).
static const RcRestartConfig RESTART_CFG = {storageSave, nullptr, webui_isApActive};

// ======== WLAN-Auto-Failsafe (NEU v2.00) ========================
// Schaltet NUR ein, nie automatisch wieder aus: einmal aktiviertes WLAN
// bleibt an bis zum manuellen Ausschalten (Web) oder Neustart - ein
// automatisches Wieder-Abschalten wuerde eine gerade laufende Konfiguration
// mitten drin abwuergen, sobald zufaellig kurz ein gueltiges RC-Signal
// hereinkaeme. g_wifi_auto/g_wifi_auto_timeout siehe weiter oben, webui_
// isApActive()/webui_enableAP() in webui.h.
static WifiFailsafe wifiFailsafe;   // RC_Common wifi_failsafe.h (v4.05)
static void wifiFailsafeCheck() {
    // "Dauerhaft an": AP laeuft seit dem Booten (webui_init()), der Timer
    // ist dann wirkungslos. Laeuft der AP schon, ist nichts zu tun.
    if (wifiFailsafe.check(millis(), g_wifi_always_on, g_wifi_auto, g_wifi_auto_timeout,
                           BUS_OK, webui_isApActive())) {
        Serial.printf("Auto-WLAN-Failsafe: %u s ohne gueltiges RC-Signal - schalte WLAN ein.\n",
                      (unsigned)g_wifi_auto_timeout);
        webui_enableAP();
    }
}

// ======== WLAN-Jumper GPIO13 (v5.27) =============================
// Nur Platine 0 "RC-Modellbauer D1" (Setup-Jumper der Ziege-One-Platine).
// Gesteckt (beim Start oder im Betrieb) = WLAN an. Im Betrieb abgezogen =
// die Einstellungen gelten wieder: "Dauerhaft an" laesst den AP an, sonst
// geht er aus und der Auto-Failsafe zaehlt neu. 0,5 s entprellt (RC_Common
// WifiJumper). Auf "Nachbau-TXRX-D1" hat GPIO13 keine Funktion.
#if defined(WIFI_BOOT_PIN)
static WifiJumper wifiJumper;
bool wifiJumperUsed() { return g_board_boot == 0; }
bool wifiJumperOn()   { return wifiJumperUsed() && digitalRead(WIFI_BOOT_PIN) == LOW; }
#endif
static void wifiJumperCheck() {
#if defined(WIFI_BOOT_PIN)
    if (!wifiJumperUsed()) return;
    uint8_t ev = wifiJumper.update(digitalRead(WIFI_BOOT_PIN) == LOW, millis());
    if (ev == WJ_EV_ON && !webui_isApActive()) {
        Serial.println("GPIO13-Jumper gesteckt: WLAN-AP ein");
        webui_enableAP();
    } else if (ev == WJ_EV_OFF && !g_wifi_always_on && webui_isApActive()) {
        Serial.println("GPIO13-Jumper abgezogen: WLAN-AP aus (Einstellungen gelten)");
        webui_disableAP();
    }
#endif
}

// ======== BOOT-Taster (NEU v4.01) ===============================
// v5.07 (RC_Common FactoryButton): es zaehlt das Loslassen. Nach 2-5 s
// schaltet es den WLAN-AP um (sofort, ohne nvsSave() - wie der Sofort-
// Schalter in der Web-UI), nach 10-15 s setzt es auf Werkseinstellung
// zurueck, ueber 15 s passiert nichts. Der Taster ist ein Strapping-Pin
// (beim Reset gedrueckt = Download-Modus), deshalb zaehlt er erst, nachdem
// er nach dem Booten einmal losgelassen war.
static void bootButtonCheck() {
#if defined(WIFI_BOOT_PIN)
    return;   // v5.00: Basis/TXRX ohne BOOT-Taster (D1 Mini hat nur Reset)
#else
    uint8_t ev = bootBtn.update(digitalRead(BOOT_BTN_PIN) == LOW, millis());
    if (ev == FBTN_EV_WIFI) {
        if (webui_isApActive()) {
            Serial.println("BOOT-Taster: WLAN-AP aus");
            webui_disableAP();
        } else {
            Serial.println("BOOT-Taster: WLAN-AP ein");
            webui_enableAP();
        }
    } else if (ev == FBTN_EV_RESET) {
        Serial.println("BOOT-Taster: Werkseinstellung");
        rcFactoryRequest(RC_FACTORY_RESET);
    }
#endif
}

// ======== PWM-Duty aus einem PWM-Wert ermitteln (NEU v0.14) ======
// Unterstützt drei Quellen:
//   pv 0..255               → Festwert (direkt als uint8_t)
//   pv 400..407             → wm_prop_value[pv-400] (MWprop, v5.28)
//   pv >= PWM_CHANNEL_OFFSET → Kanalgesteuert (SBUS/CRSF-Kanal)
// NEU V3.10: nimmt den PWM-Wert direkt entgegen statt intern pwm_wert[x] zu
// lesen - noetig, weil je nach aktiver Konfiguration (1/2/3, siehe Output())
// pwm_wert[x]/pwm_wert2[x]/pwm_wert3[x] gelten kann.
static uint8_t getPwmDuty(int pv) {
    if (pv >= PWM_CHANNEL_OFFSET && pv < PWM_CHANNEL_OFFSET + 16) {
        // Kanal-gemappter PWM-Wert
        // v5.12: auf 0-255 begrenzt (CRSF-Minimum 172 ergab vorher ~252)
        int k = pv - PWM_CHANNEL_OFFSET;
        if (k > 15) return 0;
        long v = map(channel_output[k], SBUS_PWM_MIN, SBUS_PWM_MAX, 0, PWM_MAX);
        return (uint8_t)constrain(v, 0L, (long)PWM_MAX);
    } else if (isMwProp(pv)) {
        // MWprop-Kanal (NEU v0.14, v5.28 Bereich 400-407)
        return wm_prop_value[pv - PWM_MWPROP_OFFSET];
    } else {
        return (uint8_t)pv;
    }
}

// ======== Kanal-Quelle auswerten (NEU V3.10) =====================
// Prueft, ob eine gegebene (Kanal, PWM-Wert)-Konfiguration aktiv ist -
// dieselbe Logik, die vorher direkt inline in Output() stand, jetzt als
// Helfer, damit sie fuer bis zu 3 Konfigurationen pro Ausgang wiederverwendet
// werden kann. k=255 (Konfiguration ungenutzt) faellt aus jedem gueltigen
// Bereich heraus -> liefert false, ausser MWprop (pv 400-407) ist gesetzt.
static bool evalSlotActive(int k, int pv, uint16_t d) {
    if (isMwProp(pv)) return true;            // MWprop: Ausgang immer an
    if (k < 20)                 return bitRead(d, k);
    if (k >= 20 && k < 40)      return (channel_output[k-20] < SBUS_LOW_THRESHOLD);
    if (k >= 40 && k < 60)      return (channel_output[k-40] > SBUS_HIGH_THRESHOLD);
    if (k >= 80 && k <= 95)     return bitRead(einkanal_Flat16, k - 80);  // MKan (V3.00)
    return false;
}

// ======== Ausgang schreiben (NEU v4.00) ==========================
// Einziger Ort mit ledcWrite() auf OutPin[], nur aus Output() aufgerufen.
// Ausgaenge ohne LEDC-Kanal (C3: Ausgang 7/8, OutPwm[x]==false) schalten
// digital: an ab 50 % Duty.
static void outWrite(int x, uint8_t duty) {
    if (OutPwm[x]) ledcWrite(OutPin[x], duty);
    else           digitalWrite(OutPin[x], duty >= 128 ? HIGH : LOW);
}

// ======== Failsafe-/Leck-Muster (v5.12) ==========================
// Muster: 0 aus, 1 an, 2 Blinken langsam 500/500 ms, 3 Blinken schnell
// 100/100 ms, 4 Blitz 100/900 ms. Der Takt laeuft an millis(), damit alle
// Ausgaenge mit gleichem Muster gleichzeitig blinken.
static constexpr uint8_t FS_PATTERN[FS_MODE_COUNT] = {0, 0, 1, 2, 3, 4};   // Index 1 = Halten
static constexpr uint8_t LK_PATTERN[LK_MODE_COUNT] = {0, 1, 2, 3, 4, 0};   // Index 0 = keine Wirkung
static uint8_t patternDuty(uint8_t pattern, uint8_t pwm, unsigned long now) {
    switch (pattern) {
        case 1: return pwm;
        case 2: return (now % 1000) < 500 ? pwm : 0;
        case 3: return (now % 200)  < 100 ? pwm : 0;
        case 4: return (now % 1000) < 100 ? pwm : 0;
        default: return 0;
    }
}
// Leck-Aktion aktiv: Alarm (auch Test-Alarm) oder Nachlauf nach dem Alarm
static bool leakActionActive(unsigned long now) {
    if (leakAlarm(0) || leakAlarm(1)) { g_leak_last_ms = now ? now : 1; return true; }   // v5.24: beide Fuehler
    return g_leak_last_ms != 0 && now - g_leak_last_ms < (unsigned long)g_leak_run * 1000UL;
}

// ======== Output ================================================
// Zentrale Ausgabefunktion – EINZIGER Aufrufer von outWrite().
// v5.12: Reihenfolge Test (manuell) > Leck-Aktion > Failsafe > Normalbetrieb.
// Failsafe "Halten" laeuft mit den letzten gueltigen Werten normal weiter.
static void Output(uint16_t d) {
    unsigned long now = millis();
    if (BUS_OK) g_had_signal = true;
    const bool leakAct = leakActionActive(now);
    for (int x = 0; x < 8; x++) {
        // v5.12: Leck-Aktion und Failsafe mit festem Muster
        if (!g_manual_override[x]) {
            int pattern = -1;
            uint8_t pwm = 0;
            if (leakAct && lk_mode[x] != 0) {
                pattern = LK_PATTERN[lk_mode[x]]; pwm = lk_pwm[x];
            } else if (!BUS_OK && !(fs_mode[x] == 1 && g_had_signal)) {
                pattern = FS_PATTERN[fs_mode[x]]; pwm = fs_pwm[x];
            }
            if (pattern >= 0) {
                Ausgang[x] = (pattern != 0);
                blinkOn[x] = false;
                outWrite(x, patternDuty((uint8_t)pattern, pwm, now));
                continue;
            }
        }
        // NEU V3.10: bis zu 3 Konfigurationen je Ausgang, Prioritaet 1>2>3.
        // activeSlot merkt sich, welche Konfiguration gerade Ausgang[x]
        // bestimmt hat - massgeblich fuer Blink/PWM weiter unten. Default 0
        // (Konfig 1) fuer den manuellen Override, der wie bisher immer
        // mode[x]/pwm_wert[x] nutzt.
        int activeSlot = 0;

        if (g_manual_override[x]) {
            bool newState = g_manual_state[x];
            if (newState && !Ausgang[x]) {
                previousTimeLED[x] = now - 9999;
                blinkOn[x] = false;
            }
            Ausgang[x] = newState;

        } else if (evalSlotActive(Ausgang_Kanal[x], pwm_wert[x], d)) {
            Ausgang[x] = true;  activeSlot = 0;  // Konfig 1
        } else if (evalSlotActive(Ausgang_Kanal2[x], pwm_wert2[x], d)) {
            Ausgang[x] = true;  activeSlot = 1;  // Konfig 2 (NEU V3.10)
        } else if (evalSlotActive(Ausgang_Kanal3[x], pwm_wert3[x], d)) {
            Ausgang[x] = true;  activeSlot = 2;  // Konfig 3 (NEU V3.10)
        } else {
            Ausgang[x] = false;
        }

        if (Ausgang[x]) {
            int curMode, curPwm;
            switch (activeSlot) {
                case 1:  curMode = mode2[x]; curPwm = pwm_wert2[x]; break;
                case 2:  curMode = mode3[x]; curPwm = pwm_wert3[x]; break;
                default: curMode = mode[x];  curPwm = pwm_wert[x];  break;
            }
            int modeH = (curMode >> 8) & 0xFF;
            int modeL =  curMode        & 0xFF;
            if (modeH > 0 && modeL == 0) modeL = modeH;

            uint8_t duty = getPwmDuty(curPwm);

            if (modeH > 0) {
                if (!blinkOn[x]) {
                    if (now - previousTimeLED[x] >= (unsigned long)(10 * modeL)) {
                        previousTimeLED[x] = now;
                        blinkOn[x] = true;
                        outWrite(x, duty);
                    }
                } else {
                    if (now - previousTimeLED[x] >= (unsigned long)(10 * modeH)) {
                        previousTimeLED[x] = now;
                        blinkOn[x] = false;
                        outWrite(x, 0);
                    }
                }
            } else {
                blinkOn[x] = true;
                outWrite(x, duty);
            }
        } else {
            blinkOn[x] = false;
            outWrite(x, 0);
        }
    }
}

// ======== Setup =================================================
void setup() {
    Serial.begin(115200);
    nvsLoad();
    rcFactoryBegin(FACTORY_CFG);   // v5.07
    rcRestartBegin(RESTART_CFG);   // v5.27: liest den WLAN-Merker vom letzten Neustart

    RC_System_boot = RC_System;
    // v5.00: Ausgangspins der gewaehlten Platine
    g_board_boot = g_board;
    for (int i = 0; i < 8; i++) OutPin[i] = BOARD_OUT_PINS[g_board_boot][i];

    if (RC_System_boot == 6) {
        // v5.01: Funk-Teilnehmer, CRSF nur aus dem Funk, UART A bleibt frei
        funk.begin(FUNK_TEILNEHMER, g_funk, g_device_name, crsfAddrFromWM());
        crsf.attach_stream(&funk);
        crsf.setDeviceAddress(crsfAddrFromWM());
        Serial.printf("CRSF aus Funk (Teilnehmer)  Geraeteadresse 0x%02X\n", crsfAddrFromWM());
    } else if (RC_System_boot == 7 && !g_funk.uidSet) {
        // v5.22: WM-Master ohne Bindephrase -> kein Funk (spart ~47 KB fuer
        // WLAN-Client + ESP-NOW), CRSF ueber das Kabel, damit Lua und WebUI
        // erreichbar bleiben (wie Sound-Basis v7.52)
        Serial.println("WM-Master ohne Bindephrase: Funk aus, CRSF ueber Kabel (Bindephrase im WebUI eintragen)");
        crsf.init_crsf(&UART_A_SERIAL, UART_A_RX, UART_A_TX);
        crsf.setDeviceAddress(crsfAddrFromWM());
    } else if (RC_System_boot == 7) {
        // v5.19: Teilnehmer am ESP-NOW-Master von Wilhelm Meier (ELRS-Fork, v5/v6)
        if (!funk.begin(FUNK_WM, g_funk, g_device_name, crsfAddrFromWM()))
            Serial.println("WM-Master: Funk nicht gestartet (Bindephrase im WebUI eintragen)");
        crsf.attach_stream(&funk);
        crsf.setDeviceAddress(crsfAddrFromWM());
        Serial.printf("CRSF aus WM-Master  Geraeteadresse 0x%02X\n", crsfAddrFromWM());
    } else if (rcIsCrsf(RC_System_boot)) {
        // v4.00: CRSF auf UART A (UART0), Pins siehe board_config.h
        crsf.init_crsf(&UART_A_SERIAL, UART_A_RX, UART_A_TX);
        crsf.setDeviceAddress(crsfAddrFromWM());   // eindeutige CRSF-Adresse aus WM-Adresse
        if (RC_System_boot == 5) {
            // v5.01: Funk-Zentrale, Funk als Port D des Routers
            if (funk.begin(FUNK_ZENTRALE, g_funk, g_device_name, crsfAddrFromWM()))
                crsf.attach_funk_stream(&funk);
        }
        Serial.printf("CRSF gestartet (Board %s, RX=%d, TX=%d, 420000 Bd)  Geraeteadresse 0x%02X  Slot %d\n",
                      boardName(), UART_A_RX, UART_A_TX,
                      crsfAddrFromWM(), (uint8_t)constrain(modul_adress,0,15)*2);
    } else {
        sbus_rx.Begin();   // v4.00: ebenfalls UART A
        Serial.printf("SBUS gestartet (Board %s, RX=%d, RC-System=%d)\n",
                      boardName(), UART_A_RX, RC_System_boot);
    }

    // v4.04/v4.05: UART B/C nach Rolle starten (RC_Common uart_ports.h):
    // CRSF als Router fuer die Modulkette (nur bei RC_System 4), S.Port,
    // GPS oder Raw. S.Port, GPS und Raw laufen nur auf einem Port, doppelt
    // gewaehlt bleibt UART C aus.
#if defined(UART_B_SERIAL)
    g_ports[0] = {"UART B", &UART_B_SERIAL, UART_B_RX, UART_B_TX, g_port_role[0], g_port_baud[0]};
#else
    g_ports[0] = {"UART B", nullptr, 0, 0, g_port_role[0], g_port_baud[0]};   // v5.00: Basis/TXRX
#endif
#if defined(UART_C_SERIAL)
    g_ports[1] = {"UART C", &UART_C_SERIAL, UART_C_RX, UART_C_TX, g_port_role[1], g_port_baud[1]};
#endif
    sportLipoUsePollIds(g_sport_poll);       // v5.06: Physical IDs aus Lua/Web
    sportLipoUseSourceIndex(&g_sport_src);   // v5.06: Zellen-Quelle
    leakUseConfig(&g_leak[0], 0);            // v5.08: Leckagesensor UART B
    leakUseConfig(&g_leak[1], 1);            // v5.24: Leckagesensor UART C
    uartPortsBegin(g_ports, UART_PORT_COUNT, crsf, rcIsCrsf(RC_System_boot));
    buildLuaMenu();

    for (int i = 0; i < 8; i++) {
        if (OutPwm[i]) {
            ledcAttach(OutPin[i], PWM_FREQ, PWM_RESOLUTION);
            ledcWrite(OutPin[i], 0);
        } else {
            pinMode(OutPin[i], OUTPUT);   // C3: Ausgang 7/8 ohne LEDC-Kanal
            digitalWrite(OutPin[i], LOW);
        }
    }

#if STATUS_LED_WS2812
    statusLed.begin(STATUS_LED_PIN, true, STATUS_LED_BRIGHTNESS);
#else
    statusLed.begin(STATUS_LED_PIN, false);
#endif
#if defined(WIFI_BOOT_PIN)
    pinMode(WIFI_BOOT_PIN, INPUT_PULLUP);  // v5.00: GND beim Start = AP an, v5.27 nur RC-Modellbauer D1, auch im Betrieb
    delay(2);                              // Pullup einschwingen lassen
    wifiJumper.begin(wifiJumperOn(), millis());
#else
    pinMode(BOOT_BTN_PIN, INPUT_PULLUP);   // v4.01: BOOT-Taster fuer den WLAN-AP
#endif

    webui_init();

    Serial.printf("RC-Multiswitch %s v%d.%02d\n", boardName(), Version / 100, Version % 100);
    Serial.printf("SSID: %s\n", g_wifi_ssid);
    Serial.printf("IP:   %s\n", g_wifi_ip);
}

// ======== Loop ==================================================
void loop() {

    rcFactoryLoop();     // v5.07: Werkseinstellung/Rueckholen, startet danach neu
    rcRestartLoop();     // v5.27: Neustart aus Web/Lua, 500 ms nach der Antwort
    nvsProcessPending();
    wifiFailsafeCheck(); // NEU v2.00 - unbedingt am Loop-Anfang, damit auch der SBUS-Failsafe-Fruehausstieg unten ihn nicht ueberspringt
    bootButtonCheck();   // NEU v4.01 - aus demselben Grund am Loop-Anfang
    wifiJumperCheck();   // v5.27: GPIO13-Jumper (nur RC-Modellbauer D1)
    uartPortsUpdate();   // NEU v4.04 - S.Port/GPS, tut nichts ohne diese Rolle

    if (rcIsCrsf(RC_System_boot)) {
        funk.loop();                                  // v5.01: vor read_packets()
        crsf.read_packets(0);
        crsf.route_packets();                         // v4.01: Modulkette B/C, v5.01 Funk
        if (crsf.isDuplicateAddress()) g_ledConfigError = true;
        for (int i = 0; i < 16; i++)
            channel_output[i] = crsf.get_crfs_channels(i);

        // BUS_OK (v2.00 FIX): jetzt an "wurde gerade ein gueltiger CRSF-Frame
        // geparst" gekoppelt (crsf.getValidFrames() hat sich erhoeht), nicht
        // mehr an "channel_output[0] > 0" - ein Kanalwert von 0 ist legitim
        // und daher kein zuverlaessiger Nachweis fuer einen frischen Frame.
        static uint32_t lastValidFrameCount = 0;
        uint32_t validFrames = crsf.getValidFrames();
        if (validFrames != lastValidFrameCount) {
            lastValidFrameCount = validFrames;
            BUS_OK = true;
            lastCrsfPacket = millis();
        }
        checkCrsfTimeout();
        uartPortsTelemetry(crsf);   // v4.04: S.Port/GPS an den Empfaenger

        // Kein Telemetrie-Dummy: DEVICE_PING / LUA-Pakete werden durch
        // device_info und param-Antworten sichergestellt (keine Dummy-Daten noetig)

        // Bei CRSF: Einkanal-Steuerung NUR ueber WM-Protokoll (einkanalFunctionCRSF).
        // einkanalFunctionSBUS NICHT aufrufen - CRSF-Kanalwerte sind zu gross
        // fuer SBUS-WM-Dekodierung und wuerden einkanal_Data verfaelschen.
        // (Fehler in V1.1: ELSE-Zweig lief auch bei CRSF -> falsches Schalten)
        // ELRS LUA Script: Device Info Antwort auf DEVICE_PING
        if (crsf.getDeviceInfoReplyPending() && (millis() - crsf.getPingTime() >= crsfSlotDelayMs())) {
            crsf.setDeviceInfoReplyPending(false);
            char devName[24];
            snprintf(devName, sizeof(devName), "%s@%d", g_device_name, modul_adress);  // NEU V1.4
            // Firmware-Version als CRSF "Parameter Version Number"
            // mitgeben (war zuvor fest 0x00, siehe Kommentar in
            // crsf_esp32.cpp/send_device_info(); Fix aus v2.03
            // uebernommen) - damit erkennen Konfiguratoren wie TBS Agent
            // eine geaenderte Parameterstruktur zuverlaessig und lesen
            // sie neu ein.
            crsf.send_device_info(devName, luaMenu.maxId(), (uint8_t)(Version & 0xFF));
            g_devInfoSent++;   // v5.02: Debug-Zaehler
        }
        // ELRS LUA Script: Parameter lesen
        if (crsf.getDeviceReadReplyPending()) {
            crsf.setDeviceReadReplyPending(false);
            luaMenu.send(crsf, crsf.getParamReadIndex());
        }
        // ELRS LUA Script: Parameter schreiben + Read-Back (CRSF Standard)
        if (crsf.getDeviceWriteReplyPending()) {
            uint8_t widx = crsf.getParamWriteIndex();
            uint8_t wval = crsf.getParamWriteValue();
            crsf.setDeviceWriteReplyPending(false);
            luaMenu.write(widx, wval);
            // Read-Back: geschriebenen Parameter direkt zuruecksenden
            luaMenu.send(crsf, widx);
        }
        // WM-Protokoll Befehle
        if (crsf.getDeviceCommandReplyPending()) {
            crsf.setDeviceCommandReplyPending(false);
            einkanalFunctionCRSF();
        }
        Data = einkanal_Data;

    } else {
        if (sbus_rx.Read()) {
            sbus_data = sbus_rx.data();
            lastSbusFrameMs = millis();   // v4.00: fuer die Status-LED

            if (sbus_data.failsafe) {
                BUS_OK = false;
                showLed();
                webui_handle();
                return;
            }

            BUS_OK = true;
            for (int i = 0; i < 16; i++)
                channel_output[i] = sbus_data.ch[i];

            if (einkanal_mode != 999 && CRSF_Channel < 16)
                einkanalFunctionSBUS(sbus_data.ch[CRSF_Channel]);
            // NEU V3.00: MKan-Gruppen ueber SBUS (unabhaengig von obiger
            // Einzelkanal-Auswertung - siehe einkanalFunctionSBUSGroup()).
            for (uint8_t g = 0; g < MULTISW_NUM_GROUPS; g++) {
                int c = SBUS_Gruppen_Channel[g];
                if (c >= 0 && c < 16) einkanalFunctionSBUSGroup(g, sbus_data.ch[c]);
            }
            Data = einkanal_Data;
        }
        checkSbusTimeout();   // v4.03
    }

    Output(Data);
    showLed();
    webui_handle();
}
