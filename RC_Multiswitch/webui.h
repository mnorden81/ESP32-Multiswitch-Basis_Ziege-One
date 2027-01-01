/*
 * webui.h  –  WiFi-Weboberfläche für RC-Multiswitch C3/S3/ESP32 (Basis, TXRX)
 * Konfig 2/3 je Ausgang und die MKan-Gruppen sind nur hier in der Web-UI
 * einstellbar, nicht im Lua-Menü. g_port_role[], g_port_baud[] und
 * g_ports[] stehen in RC_Multiswitch.ino vor dem Include dieser Datei.
 * Versionsgeschichte: siehe CHANGELOG.md.
 */

#pragma once

#include <ctype.h>
#include <stdlib.h>
#include <WiFi.h>
#include <WebServer.h>
#include "src/RC_Common/wifi_ap.h"   // RC_Common 1.10.2: DHCP ohne Router, Seite mit Zeitlimit

// ============================================================
//  Forward-Deklarationen
// ============================================================

extern CRSF          crsf;
extern int           RC_System;
extern int           RC_System_boot;
extern int           CRSF_Channel;
extern int           einkanal_mode;
extern int           modul_adress;
extern uint32_t      g_devInfoSent;   // v5.02
extern uint32_t      g_wmCmdCount;    // v5.04
extern uint8_t       g_wmLast[8];     // v5.04
extern bool          g_wmLastHit;     // v5.04
void applyModulAddress();             // v5.02
extern int           Ausgang_Kanal[8];
extern int           pwm_wert[8];
extern int           mode[8];
extern int           Ausgang_Kanal2[8];         // NEU V3.10: Konfig 2 pro Ausgang
extern int           pwm_wert2[8];              // NEU V3.10: Konfig 2 pro Ausgang
extern int           mode2[8];                  // NEU V3.10: Konfig 2 pro Ausgang
extern int           Ausgang_Kanal3[8];         // NEU V3.10: Konfig 3 pro Ausgang
extern int           pwm_wert3[8];              // NEU V3.10: Konfig 3 pro Ausgang
extern int           mode3[8];                  // NEU V3.10: Konfig 3 pro Ausgang
extern int           EK_Gruppen_Adresse[2];      // NEU V3.00: MKan
extern int           SBUS_Gruppen_Channel[2];    // NEU V3.00: MKan
extern int           SBUS_Gruppen_Mode[2];       // NEU V3.00: MKan
extern char          Ausgang_Name[8][17];
extern uint16_t      channel_output[16];
extern uint16_t      einkanal_Data;
extern bool          BUS_OK;
extern bool          Ausgang[8];
extern uint8_t       OutPin[8];            // v5.00: aus BOARD_OUT_PINS der Platine
extern uint8_t       g_board;              // v5.00: gewaehlte Platine (NVS "board")
extern uint8_t       g_board_boot;         // v5.00: beim Start aktive Platine
extern const char*   boardName();
extern char          g_wifi_ssid[33];
extern char          g_wifi_pass[64];
extern char          g_wifi_ip[16];
extern char          g_device_name[24];   // NEU V1.4
extern const uint16_t Version;            // Firmware-Version (z.B. 140 = v1.4)
extern uint8_t       wm_prop_value[8];   // NEU v0.14
extern void          storageSave();
extern void          nvsSave();
extern uint8_t       g_sport_poll[2];    // v5.06: S.Port Poll-Bytes Sensor 1/2
extern uint8_t       g_sport_src;        // v5.06: Index Zellen-Quelle
extern LeakConfig    g_leak[2];          // v5.08: Leckagesensor, v5.24: [1] = UART C
extern void          nvsReset();
extern bool          g_wifi_auto;          // NEU v2.00
extern uint16_t      g_wifi_auto_timeout;  // NEU v2.00
extern bool          g_wifi_always_on;     // NEU v2.02
#if defined(WIFI_BOOT_PIN)
bool wifiJumperUsed();   // .ino, v5.27: GPIO13-Jumper (nur RC-Modellbauer D1)
bool wifiJumperOn();
#endif

// ============================================================
//  Debug
// ============================================================
#ifdef SERIAL_DEBUG
template<typename... A> void _dbg(A... a){ (Serial.print(a),...); Serial.println(); }
#define DBG(...) _dbg(__VA_ARGS__)
#else
#define DBG(...) do{}while(0)
#endif

// ============================================================
//  Manuelle Overrides (Web → Output)
// ============================================================
bool g_manual_override[8] = {};
bool g_manual_state[8]    = {};

// ============================================================
//  WebServer
// ============================================================
static WebServer webServer(80);

// AP-Steuerung (NEU v2.00) - Definitionen weiter unten bei webui_init(),
// hier vorab deklariert, weil handleStatus() (weiter oben im File) den
// aktuellen AP-Status schon mit ausliefert.
bool webui_isApActive();
void webui_enableAP();
void webui_disableAP();

// ============================================================
//  HTML (PROGMEM) – identisch zu v0.13, nur Version aktualisiert
//  v5.24: gesendet wird die gzip-Fassung aus webui_gz.h (erzeugt von
//  webui_gz.py). WEBUI_HTML bleibt die lesbare Quelle (auch fuer den
//  Pruefstand) und kommt ungenutzt nicht in den Flash.
// ============================================================
#include "webui_gz.h"
static const char WEBUI_HTML[] PROGMEM = R"HTML(<!DOCTYPE html>
<html lang="de">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>MultiSwitch</title>
<style>
:root{
  --bg:#0d1117;--surf:#161b22;--surf2:#21262d;
  --border:#30363d;--accent:#4493f8;--green:#3fb950;
  --yellow:#d29922;--red:#f85149;--orange:#e3932a;
  --text:#e6edf3;--sub:#8b949e;--radius:8px;
  --mono:'Courier New',monospace;
}
*{box-sizing:border-box;margin:0;padding:0}
body{background:var(--bg);color:var(--text);font-family:-apple-system,BlinkMacSystemFont,'Segoe UI',sans-serif;font-size:14px;min-height:100vh}
header{background:var(--surf);border-bottom:1px solid var(--border);padding:12px 16px;display:flex;align-items:center;gap:10px;position:sticky;top:0;z-index:50}
header h1{font-size:16px;font-weight:700}
.hv{font-size:11px;color:var(--sub);margin-top:2px}
.dot{width:8px;height:8px;border-radius:50%;background:var(--sub);margin-left:auto;transition:.4s}
.dot.ok{background:var(--green);box-shadow:0 0 6px var(--green)}
.dot.warn{background:var(--yellow)}
.dot.err{background:var(--red)}
nav{background:var(--surf);border-bottom:1px solid var(--border);display:flex;overflow-x:auto;scrollbar-width:none}
nav::-webkit-scrollbar{display:none}
.tab{flex-shrink:0;padding:10px 16px;font-size:12px;font-weight:600;color:var(--sub);cursor:pointer;border-bottom:2px solid transparent;transition:.2s;white-space:nowrap;user-select:none}
.tab:hover{color:var(--text)}
.tab.active{color:var(--accent);border-bottom-color:var(--accent)}
main{max-width:560px;margin:0 auto;padding:20px 14px 60px}
.card{background:var(--surf);border:1px solid var(--border);border-radius:var(--radius);padding:16px;margin-bottom:12px}
.card-title{font-weight:600;font-size:13px;margin-bottom:12px;color:var(--sub);text-transform:uppercase;letter-spacing:.04em}
.row{display:flex;align-items:center;gap:8px;margin-bottom:8px}
.row label{flex:0 0 110px;font-size:13px;color:var(--sub)}
.row input,.row select{flex:1;background:var(--surf2);border:1px solid var(--border);color:var(--text);border-radius:6px;padding:6px 10px;font-size:13px}
.row input:focus,.row select:focus{outline:none;border-color:var(--accent)}
.btn{padding:7px 14px;border:none;border-radius:6px;font-size:13px;font-weight:600;cursor:pointer;transition:.15s}
.btn-primary{background:var(--accent);color:#fff}
.btn-primary:hover{filter:brightness(1.15)}
.btn-danger{background:var(--red);color:#fff}
.btn-ghost{background:transparent;border:1px solid var(--border);color:var(--text)}
.btn-ghost:hover{border-color:var(--accent);color:var(--accent)}
.btn-sm{padding:5px 10px;font-size:12px}
.grid{display:grid;grid-template-columns:repeat(auto-fill,minmax(150px,1fr));gap:8px;margin-bottom:12px}
.tile{background:var(--surf2);border:1px solid var(--border);border-radius:var(--radius);padding:12px 10px;text-align:center;cursor:pointer;transition:.2s;position:relative}
.tile:hover{border-color:var(--accent)}
.tile.on{background:#0d2c16;border-color:var(--green)}
.tile.override{border-color:var(--orange)}
.tile-name{font-size:12px;font-weight:600;margin-bottom:4px;word-break:break-word}
.tile-sub{font-size:10px;color:var(--sub)}
.lock{position:absolute;top:6px;right:8px;font-size:10px;color:var(--orange)}
.badge{display:inline-block;padding:2px 6px;border-radius:4px;font-size:10px;font-weight:700}
.badge-ok{background:#0d2c16;color:var(--green)}
.badge-err{background:#2c0d0d;color:var(--red)}
.badge-warn{background:#2c200d;color:var(--yellow)}
/* NEU Funk */
.funk-head{display:flex;align-items:center;gap:10px;flex-wrap:wrap}
.funk-name{font-size:17px;font-weight:700}
.amp{width:14px;height:14px;border-radius:50%;background:var(--sub);flex:none}
.amp.g{background:var(--green);box-shadow:0 0 8px var(--green)}
.amp.y{background:var(--yellow);box-shadow:0 0 8px var(--yellow)}
.amp.r{background:var(--red);box-shadow:0 0 8px var(--red)}
.fstat{display:grid;grid-template-columns:repeat(3,1fr);gap:6px}
.fstat div{background:var(--surf2);border:1px solid var(--border);border-radius:6px;padding:6px 8px}
.fstat b{display:block;font-family:var(--mono);font-size:15px}
.fstat span{font-size:11px;color:var(--sub)}
.peer{border:1px solid var(--border);border-radius:6px;padding:10px;margin-bottom:8px;background:var(--surf2)}
.peer-top{display:flex;align-items:center;gap:8px;flex-wrap:wrap;margin-bottom:6px}
.peer-grid{display:grid;grid-template-columns:repeat(3,1fr);gap:4px 10px;font-size:12px}
.peer-grid span{color:var(--sub);display:block;font-size:11px}
.peer-grid b{font-family:var(--mono);font-weight:400}
.mac{font-family:var(--mono);font-size:11px;color:var(--sub)}
.sep{border:none;border-top:1px solid var(--border);margin:12px 0}
.mono{font-family:var(--mono);font-size:12px}
/* Output detail */
#out-detail{display:none}
.out-hdr{display:flex;align-items:center;gap:10px;margin-bottom:16px}
.back-btn{background:none;border:none;color:var(--accent);cursor:pointer;font-size:20px;padding:0 4px}
.state-big{font-size:24px;font-weight:700}
.state-on{color:var(--green)}
.state-off{color:var(--sub)}
.action-row{display:flex;gap:8px;margin-bottom:16px}
.tile-btns{display:flex;gap:4px;margin-top:8px;justify-content:center}
.tile-btns button{flex:1;padding:4px 2px;font-size:10px;font-weight:600;border:none;border-radius:4px;cursor:pointer;transition:.15s}
.tile-btn-on{background:var(--green);color:#0d1117}
.tile-btn-off{background:var(--red);color:#fff}
.tile-btn-rel{background:var(--surf);border:1px solid var(--border)!important;color:var(--sub)}
.tile-btn-cfg{background:var(--accent);color:#fff}
</style>
</head>
<body>
<header>
  <div>
    <h1>⚡ MultiSwitch</h1>
    <div class="hv" id="hv">lädt…</div>
  </div>
  <div class="dot" id="dot"></div>
</header>
<nav id="nav">
  <div class="tab active" onclick="showTab('overview')">Übersicht</div>
  <div class="tab" onclick="showTab('outputs')">Ausgänge</div>
  <div class="tab" onclick="showTab('rc')">RC-System</div>
  <div class="tab" id="tab-btn-funk" style="display:none" onclick="showTab('funk')">Funk</div>
  <div class="tab" onclick="showTab('wifi')">WiFi</div>
  <div class="tab" onclick="showTab('debug')">Debug</div>
</nav>
<main>
  <!-- Übersicht -->
  <div id="tab-overview">
    <div class="grid" id="tile-grid"></div>
    <div style="display:flex;gap:8px;flex-wrap:wrap;margin-bottom:12px">
      <button class="btn btn-ghost btn-sm" onclick="releaseAll()">🔓 Alle freigeben</button>
    </div>
    <div class="card" id="card-funk-ov" style="display:none;cursor:pointer" onclick="showTab('funk')">
      <div style="display:flex;align-items:center;gap:8px"><span class="amp" id="ov-funk-amp"></span><span id="ov-funk-text"></span></div>
    </div>
    <div class="card" id="card-channels" style="display:none">
      <div class="card-title">RC-Kanalwerte</div>
      <div id="ch-grid" style="display:grid;grid-template-columns:repeat(4,1fr);gap:6px;font-size:12px;font-family:var(--mono)"></div>
    </div>
  </div>

  <!-- Ausgänge -->
  <div id="tab-outputs" style="display:none">
    <div id="out-list"></div>
    <div id="out-detail">
      <div class="out-hdr">
        <button class="back-btn" onclick="showOutList()">‹</button>
        <span id="out-title" style="font-weight:700;font-size:15px"></span>
        <span id="out-state-big" class="state-big state-off"></span>
      </div>
      <div class="action-row">
        <button class="btn btn-primary" id="btn-on"  onclick="switchOut(true)">Einschalten</button>
        <button class="btn btn-danger"  id="btn-off" onclick="switchOut(false)">Ausschalten</button>
        <button class="btn btn-ghost"   id="btn-rel" onclick="releaseOut()">Freigeben</button>
      </div>
      <div class="card" id="out-cfg"></div>
    </div>
  </div>

  <!-- RC -->
  <div id="tab-rc" style="display:none">
    <!-- NEU v5.00: Platine (nur klassischer ESP32; v5.26: RC-Modellbauer D1 oder Nachbau-TXRX-D1) -->
    <div class="card">
      <div class="card-title">Platine</div>
      <div class="row" id="row-board"><label>Platine</label>
        <select id="sel-board" onchange="onBoardChange()">
          <option value="0">RC-Modellbauer D1 (Ausg&auml;nge GPIO 18&ndash;27)</option>
          <option value="1">Nachbau-TXRX-D1 (Nachbau Ziege-One ESP32D1 Switch)</option>
        </select>
      </div>
      <div class="mono" id="board-pins" style="font-size:12px;line-height:1.7;margin-top:4px"></div>
      <span style="color:var(--sub);font-size:12px;display:block;margin-top:6px" id="board-help"></span>
      <span style="font-size:12px;display:block;margin-top:6px" id="board-hint"></span>
    </div>
    <div class="card">
      <div class="card-title">RC-System</div>

      <!-- RC-Protokoll -->
      <div class="row"><label>RC-Protokoll</label>
        <select id="sel-rc" onchange="onRcChange()">
          <option value="0">FrSky (SBUS)</option>
          <option value="1">FlySky (SBUS)</option>
          <option value="2">ELRS normiert (SBUS)</option>
          <option value="4">CRSF (ELRS/TBS)</option>
          <option value="5">CRSF + Funk senden (Zentrale)</option>
          <option value="6">CRSF aus Funk (Teilnehmer)</option>
          <option value="7">CRSF aus WM-Master (ESP-NOW v5/v6)</option>
        </select>
      </div>

      <!-- SBUS: Einkanal-Kanal (wie RC-Sound: SBUS 1-16 + Deaktiviert) -->
      <div class="row" id="row-sbus-ch" style="display:none"><label>Einkanal-Kanal</label>
        <select id="sel-sbus-ch" onchange="onSbusChChange()">
          <optgroup label="SBUS Kanal">
            <option value="0">SBUS Kanal 01</option>
            <option value="1">SBUS Kanal 02</option>
            <option value="2">SBUS Kanal 03</option>
            <option value="3">SBUS Kanal 04</option>
            <option value="4">SBUS Kanal 05</option>
            <option value="5">SBUS Kanal 06</option>
            <option value="6">SBUS Kanal 07</option>
            <option value="7">SBUS Kanal 08</option>
            <option value="8">SBUS Kanal 09</option>
            <option value="9">SBUS Kanal 10</option>
            <option value="10">SBUS Kanal 11</option>
            <option value="11">SBUS Kanal 12</option>
            <option value="12">SBUS Kanal 13</option>
            <option value="13">SBUS Kanal 14</option>
            <option value="14">SBUS Kanal 15</option>
            <option value="15">SBUS Kanal 16</option>
          </optgroup>
          <optgroup label="Optionen">
            <option value="999">Deaktiviert</option>
          </optgroup>
        </select>
      </div>

      <!-- SBUS: Einkanal-Modus (nur wenn nicht Deaktiviert) -->
      <div class="row" id="row-ek" style="display:none"><label>Einkanal-Modus</label>
        <select id="sel-ek" onchange="onEkChange()">
          <option value="0">Normal</option>
          <option value="10">SBUS WM Adr 0</option>
          <option value="11">SBUS WM Adr 1</option>
          <option value="12">SBUS WM Adr 2</option>
          <option value="13">SBUS WM Adr 3</option>
        </select>
      </div>

      <!-- CRSF: Modul-Adresse (0-20, wie RC-Sound Vorbild) -->
      <div class="row" id="row-adr" style="display:none"><label>Modul-Adresse</label>
        <select id="sel-adr" onchange="onAdrChange()">
          <optgroup label="Modul Adresse">
            <option value="0">0</option>
            <option value="1">1</option>
            <option value="2">2</option>
            <option value="3">3</option>
            <option value="4">4</option>
            <option value="5">5</option>
            <option value="6">6</option>
            <option value="7">7</option>
            <option value="8">8</option>
            <option value="9">9</option>
            <option value="10">10</option>
            <option value="11">11</option>
            <option value="12">12</option>
            <option value="13">13</option>
            <option value="14">14</option>
            <option value="15">15</option>
            <option value="16">16</option>
            <option value="17">17</option>
            <option value="18">18</option>
            <option value="19">19</option>
            <option value="20">20</option>
          </optgroup>
        </select>
      </div>

      <span style="color:var(--sub);font-size:12px;display:block;margin-top:6px" id="rc-hint"></span>
    </div>

    <!-- NEU Funk: Einstellungen, nur bei RC-System 5/6 -->
    <div class="card" id="card-funk-cfg" style="display:none">
      <div class="card-title">Funk (ESP-NOW)</div>
      <div class="row" id="row-funk-phrase" style="display:none"><label>ELRS-Bindephrase</label>
        <input type="text" id="inp-funk-phrase" maxlength="100" placeholder="wie beim Empfänger" autocomplete="off" style="flex:1;min-width:140px">
        <button class="btn btn-ghost btn-sm" onclick="onFunkPhrase()">Übernehmen</button>
        <button class="btn btn-ghost btn-sm" id="btn-funk-phrase-del" onclick="onFunkPhraseDel()">Löschen</button>
      </div>
      <div class="row" id="row-funk-uid" style="display:none"><label>Bindungs-UID</label><span class="mac" id="funk-uid">-</span></div>
      <div class="row" id="row-funk-id"><label>Fahrzeug-Kennung</label>
        <input type="number" id="inp-funk-id" min="1" max="255" onchange="onFunkCfg()" style="width:90px">
      </div>
      <div class="row"><label id="lbl-funk-ch">Funkkanal</label>
        <select id="sel-funk-ch" onchange="onFunkCfg()"></select>
      </div>
      <div class="row"><label>Sendeleistung</label>
        <select id="sel-funk-pwr" onchange="onFunkCfg()">
          <option value="2">2 dBm</option><option value="5">5 dBm</option><option value="8">8 dBm</option>
          <option value="11">11 dBm</option><option value="15">15 dBm</option><option value="20">20 dBm</option>
        </select>
      </div>
      <div class="row" id="row-funk-rate"><label>Kanäle alle</label>
        <select id="sel-funk-rate" onchange="onFunkCfg()">
          <option value="0">jeder Frame</option><option value="5">5 ms</option><option value="10">10 ms</option>
          <option value="20">20 ms</option><option value="50">50 ms</option>
        </select>
      </div>
      <div class="row" id="row-funk-back"><label>Rückkanal</label>
        <select id="sel-funk-back" onchange="onFunkCfg()">
          <option value="1">An (Lua, Telemetrie)</option><option value="0">Aus (nur empfangen)</option>
        </select>
      </div>
      <span style="color:var(--sub);font-size:12px;display:block;margin-top:6px" id="funk-help"></span>
      <span style="font-size:12px;display:block;margin-top:6px" id="funk-hint"></span>
    </div>

    <!-- MKan-Gruppen (NEU V3.00): 2 zusaetzliche, unabhaengige Kanalquellen -->
    <div class="card">
      <div class="card-title">MKan-Gruppen (V3)</div>

      <div class="row" id="row-mkan-adr0" style="display:none"><label>MKan Gruppe 1 Adresse</label>
        <select id="sel-mkan-adr0" onchange="onMkanChange(0)">
          <option value="255">Aus</option>
          <option value="0">0</option><option value="1">1</option><option value="2">2</option>
          <option value="3">3</option><option value="4">4</option><option value="5">5</option>
          <option value="6">6</option><option value="7">7</option><option value="8">8</option>
          <option value="9">9</option><option value="10">10</option><option value="11">11</option>
          <option value="12">12</option><option value="13">13</option><option value="14">14</option>
          <option value="15">15</option><option value="16">16</option><option value="17">17</option>
          <option value="18">18</option><option value="19">19</option><option value="20">20</option>
        </select>
      </div>
      <div class="row" id="row-mkan-adr1" style="display:none"><label>MKan Gruppe 2 Adresse</label>
        <select id="sel-mkan-adr1" onchange="onMkanChange(1)">
          <option value="255">Aus</option>
          <option value="0">0</option><option value="1">1</option><option value="2">2</option>
          <option value="3">3</option><option value="4">4</option><option value="5">5</option>
          <option value="6">6</option><option value="7">7</option><option value="8">8</option>
          <option value="9">9</option><option value="10">10</option><option value="11">11</option>
          <option value="12">12</option><option value="13">13</option><option value="14">14</option>
          <option value="15">15</option><option value="16">16</option><option value="17">17</option>
          <option value="18">18</option><option value="19">19</option><option value="20">20</option>
        </select>
      </div>

      <div class="row" id="row-mkan-ch0" style="display:none"><label>MKan Gruppe 1 SBUS-Kanal</label>
        <select id="sel-mkan-ch0" onchange="onMkanChange(0)">
          <optgroup label="SBUS Kanal">
            <option value="0">SBUS Kanal 01</option><option value="1">SBUS Kanal 02</option>
            <option value="2">SBUS Kanal 03</option><option value="3">SBUS Kanal 04</option>
            <option value="4">SBUS Kanal 05</option><option value="5">SBUS Kanal 06</option>
            <option value="6">SBUS Kanal 07</option><option value="7">SBUS Kanal 08</option>
            <option value="8">SBUS Kanal 09</option><option value="9">SBUS Kanal 10</option>
            <option value="10">SBUS Kanal 11</option><option value="11">SBUS Kanal 12</option>
            <option value="12">SBUS Kanal 13</option><option value="13">SBUS Kanal 14</option>
            <option value="14">SBUS Kanal 15</option><option value="15">SBUS Kanal 16</option>
          </optgroup>
          <optgroup label="Optionen"><option value="999">Deaktiviert</option></optgroup>
        </select>
      </div>
      <div class="row" id="row-mkan-mode0" style="display:none"><label>MKan Gruppe 1 Modus</label>
        <select id="sel-mkan-mode0" onchange="onMkanChange(0)">
          <option value="0">Normal</option>
          <option value="10">SBUS WM Adr 0</option><option value="11">SBUS WM Adr 1</option>
          <option value="12">SBUS WM Adr 2</option><option value="13">SBUS WM Adr 3</option>
        </select>
      </div>
      <div class="row" id="row-mkan-ch1" style="display:none"><label>MKan Gruppe 2 SBUS-Kanal</label>
        <select id="sel-mkan-ch1" onchange="onMkanChange(1)">
          <optgroup label="SBUS Kanal">
            <option value="0">SBUS Kanal 01</option><option value="1">SBUS Kanal 02</option>
            <option value="2">SBUS Kanal 03</option><option value="3">SBUS Kanal 04</option>
            <option value="4">SBUS Kanal 05</option><option value="5">SBUS Kanal 06</option>
            <option value="6">SBUS Kanal 07</option><option value="7">SBUS Kanal 08</option>
            <option value="8">SBUS Kanal 09</option><option value="9">SBUS Kanal 10</option>
            <option value="10">SBUS Kanal 11</option><option value="11">SBUS Kanal 12</option>
            <option value="12">SBUS Kanal 13</option><option value="13">SBUS Kanal 14</option>
            <option value="14">SBUS Kanal 15</option><option value="15">SBUS Kanal 16</option>
          </optgroup>
          <optgroup label="Optionen"><option value="999">Deaktiviert</option></optgroup>
        </select>
      </div>
      <div class="row" id="row-mkan-mode1" style="display:none"><label>MKan Gruppe 2 Modus</label>
        <select id="sel-mkan-mode1" onchange="onMkanChange(1)">
          <option value="0">Normal</option>
          <option value="10">SBUS WM Adr 0</option><option value="11">SBUS WM Adr 1</option>
          <option value="12">SBUS WM Adr 2</option><option value="13">SBUS WM Adr 3</option>
        </select>
      </div>
      <span style="color:var(--sub);font-size:12px;display:block;margin-top:6px">Zusaetzlich zur Einzelkanal-Adresse oben: bis zu 16 weitere, unabhaengige Trigger-Bits fuer die Ausgangs-Kanalquelle "MKan1"/"MKan2".</span>
    </div>

    <!-- UART B/C (NEU v4.04): Rolle je Zusatz-UART, wie beim Soundmodul -->
    <div class="card">
      <div class="card-title">UART B/C</div>
      <div id="portb-none" style="display:none;color:var(--sub);font-size:13px">Auf dieser Platine sind keine Pins f&uuml;r UART B/C herausgef&uuml;hrt.</div>
      <div id="port-rows">
      <div class="row"><label>UART B</label>
        <select id="sel-portb" onchange="onPortChange()"></select>
      </div>
      <div class="row" id="row-portc"><label>UART C</label>
        <select id="sel-portc" onchange="onPortChange()"></select>
      </div>
      <div class="row"><label>UART B Baud</label>
        <select id="sel-portb-baud" onchange="onPortChange()"></select>
      </div>
      <div class="row" id="row-portc-baud"><label>UART C Baud</label>
        <select id="sel-portc-baud" onchange="onPortChange()"></select>
      </div>
      <div id="sport-rows" style="display:none">
      <div class="row"><label>LiPo Sensor 1</label>
        <select id="sel-sport0" onchange="onSportChange()"></select>
      </div>
      <div class="row"><label>LiPo Sensor 2</label>
        <select id="sel-sport1" onchange="onSportChange()"></select>
      </div>
      <div class="row"><label>LiPo Quelle</label>
        <select id="sel-sport-src" onchange="onSportChange()"></select>
      </div>
      <span style="color:var(--sub);font-size:12px;display:block;margin-top:6px">FrSky FLVSS ab Werk: ID 2 (A1). Jeder Sensor am selben Kabel braucht eine eigene ID. LiPo Sensor 1/2 legt fest, welcher Sensor Pack 1 und Pack 2 wird; weitere FLVSS findet das Modul selbst (Pack 3 bis 6). LiPo Quelle: Nummer der Zellspannungen von Pack 1 im Sender, die weiteren Packs zählen hoch. Haben mehrere Module LiPo-Sensoren, jedem Modul eine eigene Quelle geben. Wirkt sofort.</span>
      </div>
      <div id="leak-rows" style="display:none"></div><!-- v5.08: Leckagesensor, Zeilen aus rc_common.js (rcLeakRows) -->
      <div id="leak-rows2" style="display:none"></div><!-- v5.24: zweiter Leckagesensor an UART C -->
      <span style="color:var(--yellow);font-size:12px;display:none;margin-top:6px" id="portc-dup">UART C ist aus: S.Port, GPS und Raw laufen nur auf einem Port.</span>
      <span style="color:var(--sub);font-size:12px;display:block;margin-top:6px">CRSF = Modulkette zum naechsten Modul. S.Port = FrSky LiPo-Sensoren (FLVSS/MLVSS), GPS = NMEA-Empfaenger, Raw = UART offen ohne Auswertung. Beim Wechsel der Rolle wird die passende Baudrate vorgeschlagen. Bei CRSF gehen Zellspannungen und GPS als Telemetrie an den Sender. Wirkt nach einem Neustart.</span>
      <span style="font-size:12px;display:block;margin-top:6px" id="port-hint"></span>
      </div>
    </div>
  </div>

  <!-- WiFi -->
  <!-- NEU Funk: Verbindungsqualitaet, jede Sekunde neu -->
  <div id="tab-funk" style="display:none">
    <div class="card">
      <div class="funk-head">
        <span class="amp" id="f-amp"></span>
        <span class="funk-name" id="f-name"></span>
        <span class="badge" id="f-role"></span>
        <span class="badge" id="f-state"></span>
      </div>
      <div class="mac" id="f-sub" style="margin-top:6px"></div>
      <div id="f-warn" style="display:none;margin-top:8px;color:var(--yellow);font-size:12px"></div>
    </div>
    <div class="card">
      <div class="card-title">Dieses Modul, pro Sekunde</div>
      <div class="fstat" id="f-own"></div>
    </div>
    <div class="card">
      <div class="card-title" id="f-peers-title">Gegenstellen</div>
      <div id="f-peers"></div>
      <div style="display:flex;gap:8px;margin-top:4px">
        <button class="btn btn-ghost btn-sm" onclick="funkReset()">Zähler zurücksetzen</button>
      </div>
      <span style="color:var(--sub);font-size:12px;display:block;margin-top:8px">Ampel: grün = Verlust unter 1 % und RSSI über −75 dBm, gelb = bis 5 % oder bis −85 dBm, rot = schlechter.</span>
    </div>
  </div>

  <div id="tab-wifi" style="display:none">
    <div class="card">
      <div class="card-title">Zugangspunkt</div>
      <div class="row"><label>Ger&auml;tename (TBS Agent)</label><input type="text" id="inp-dnam" maxlength="23" placeholder="MultiSwitch"></div>
      <div class="row"><label>SSID</label><input type="text" id="inp-ssid" maxlength="32"></div>
      <div class="row"><label>Passwort</label><input type="text" id="inp-pass" maxlength="63"></div>
      <div class="row"><label>IP-Adresse</label>
        <input type="text" id="inp-ip" maxlength="15" placeholder="192.168.1.1"
          pattern="^((25[0-5]|2[0-4]\d|[01]?\d\d?)\.){3}(25[0-5]|2[0-4]\d|[01]?\d\d?)$">
      </div>
      <button class="btn btn-primary" style="margin-top:8px" onclick="saveWifi()">Speichern &amp; Neustart</button>
    </div>
    <div class="card">
      <div class="card-title">WLAN dauerhaft aktiv (empfohlen)</div>
      <div class="row"><label>Dauerhaft an</label>
        <select id="sel-wifi-always" onchange="onWifiAlwaysOnChange()">
          <option value="0">Aus</option>
          <option value="1">Ein</option>
        </select>
      </div>
      <span style="color:var(--sub);font-size:12px;display:block">Schaltet den Access Point beim Booten immer ein und nie wieder aus - unabh&auml;ngig vom Auto-Failsafe unten. Wirkt erst nach dem n&auml;chsten Neustart. Default AN.</span>
    </div>
    <div class="card">
      <div class="card-title">WLAN jetzt</div>
      <div class="row"><label>Access Point</label>
        <span id="wifi-ap-state" style="font-weight:600">–</span>
        <button class="btn btn-ghost btn-sm" onclick="toggleWifi(true)">Einschalten</button>
        <button class="btn btn-ghost btn-sm" onclick="toggleWifi(false)">Ausschalten</button>
      </div>
      <div class="row"><label>Auto bei Signalverlust</label>
        <select id="sel-wifi-auto" onchange="saveWifiAuto()">
          <option value="0">Aus</option>
          <option value="1">Ein</option>
        </select>
      </div>
      <div class="row"><label>Timeout (s)</label>
        <input type="number" id="inp-wifi-auto-to" min="5" max="240" step="1" onchange="saveWifiAuto()">
      </div>
      <span style="color:var(--sub);font-size:12px;display:block">Schaltet den Access Point automatisch ein, wenn so lange kein g&uuml;ltiges RC-Signal anliegt (z.&nbsp;B. Sender aus). Schaltet nie automatisch wieder aus.</span>
      <span id="wifi-auto-overridden-hint" style="color:var(--yellow);font-size:12px;display:none;margin-top:4px">&#9888; Wirkungslos, solange "WLAN dauerhaft aktiv" oben eingeschaltet ist - der AP l&auml;uft dann bereits seit dem Booten.</span>
    </div>
    <div class="card">
      <div class="card-title">Konfiguration sichern/wiederherstellen</div>
      <div style="display:flex;gap:8px;flex-wrap:wrap;margin-bottom:8px">
        <button class="btn btn-ghost btn-sm" onclick="exportConfig()">&#8681; Als Datei exportieren</button>
        <button class="btn btn-ghost btn-sm" onclick="document.getElementById('cfg-import-file').click()">&#8679; Aus Datei importieren</button>
        <input type="file" id="cfg-import-file" accept="application/json" style="display:none" onchange="importConfigFile(this.files[0])">
      </div>
      <span style="color:var(--sub);font-size:12px;display:block">Sichert alle Ausg&auml;nge und Einstellungen als JSON-Datei im Browser (kein SD-Slot n&ouml;tig). Import ersetzt die aktuelle Konfiguration inkl. WLAN-Zugangsdaten.</span>
      <div style="border-top:1px solid var(--border);margin:10px 0 8px"></div>
      <div style="display:flex;gap:8px;flex-wrap:wrap;margin-bottom:8px">
        <button class="btn btn-ghost btn-sm" onclick="flashBackupSave()">&#128190; Im Modul sichern</button>
        <button class="btn btn-ghost btn-sm" onclick="flashBackupList()">&#8679; Aus Modul laden</button>
      </div>
      <div id="fb-list" style="display:none;margin-bottom:8px">
        <select id="fb-select" style="width:100%;margin-bottom:6px"></select>
        <div style="display:flex;gap:8px;flex-wrap:wrap">
          <button class="btn btn-ghost btn-sm" onclick="flashBackupRestore()">Wiederherstellen</button>
          <button class="btn btn-ghost btn-sm" onclick="flashBackupDelete()">L&ouml;schen</button>
        </div>
      </div>
      <div id="fb-status" style="font-size:12px;margin-bottom:6px"></div>
      <span style="color:var(--sub);font-size:12px;display:block">Sichert dieselben Daten im Flash des Moduls &ndash; ohne PC oder Handy-Datei. Es bleiben die letzten 5 eigenen Sicherungen und 3 automatische (vor jedem Import und Firmware-Update). &Uuml;bersteht Flashen und OTA, nicht aber &bdquo;Erase All Flash&ldquo; oder ein anderes Partitionsschema &ndash; f&uuml;r den Ernstfall zus&auml;tzlich als Datei exportieren.</span>
    </div>
    <div class="card" id="c-ota">
      <div class="card-title">Firmware-Update (OTA)</div>
      <span style="color:var(--sub);font-size:12px;display:block;margin-bottom:8px">Spielt eine mit der Arduino-IDE gebaute .bin-Datei direkt per WLAN auf – Ausbauen und USB-Flashen ist damit nicht mehr n&ouml;tig. Setzt eine OTA-f&auml;hige Partitionstabelle voraus (siehe README).</span>
      <button class="btn btn-ghost btn-sm" onclick="document.getElementById('ota-file').click()">&#8679; Firmware-Datei w&auml;hlen (.bin)</button>
      <input type="file" id="ota-file" accept=".bin,application/octet-stream" style="display:none" onchange="uploadOtaFile(this.files[0])">
      <div style="margin-top:8px;font-size:12px" id="ota-status"></div>
      <span style="color:var(--yellow);font-size:12px;display:block;margin-top:8px">&#9888; W&auml;hrend des Uploads die Spannungsversorgung des Moduls NICHT unterbrechen. Update m&ouml;glichst bei &uuml;ber ESC/Akku bestromtem Modul durchf&uuml;hren, nicht nur &uuml;ber USB – manche USB-Anschl&uuml;sse liefern beim Flash-Schreiben nicht genug Strom, ein dadurch ausgel&ouml;ster Reset bricht den Upload ab. Nach Erfolg startet das Modul automatisch neu, die WLAN-Verbindung bricht dabei kurz ab – das ist normal.</span>
    </div>
    <div class="card">
      <div class="card-title">Neustart</div>
      <button class="btn btn-ghost btn-sm" onclick="rcRestart('restart-msg')">&#8635; Modul neu starten</button>
      <div id="restart-msg" style="margin-top:8px;font-size:12px"></div>
      <span style="color:var(--sub);font-size:12px;display:block;margin-top:8px">Speichert offene Einstellungen und startet das Modul neu (auch im Lua-Men&uuml;: &bdquo;Neustart&ldquo;). Ein eingeschaltetes WLAN ist danach sofort wieder an, die Seite l&auml;dt neu, sobald das Modul antwortet.</span>
    </div>
    <div class="card">
      <div class="card-title">Werkseinstellungen</div>
      <div id="rc-factory"></div>
    </div>
  </div>

  <!-- Debug -->
  <div id="tab-debug" style="display:none">
    <div class="card">
      <div class="card-title">Live-Status</div>
      <div id="debug-body" class="mono" style="line-height:1.8"></div>
    </div>
    <div class="card">
      <div class="card-title">CRSF-Diagnose</div>
      <div id="crsf-diag-body" class="mono" style="line-height:1.8"></div>
    </div>
    <div class="card">
      <div class="card-title">UART B/C</div>
      <div id="port-diag-body" class="mono" style="line-height:1.8"></div>
    </div>
    <div class="card">
      <div class="card-title">MWprop-Kanalwerte</div>
      <div id="prop-body" class="mono" style="line-height:1.8"></div>
    </div>
  </div>
</main>

<script src="/rc_common.js"></script>
<script>
// v5.07: Werkseinstellung (RC_Common 1.7.0, factory_reset.h)
rcFactoryCard(document.getElementById('rc-factory'),{btn:'btn btn-danger',btn2:'btn btn-ghost',
  items:['Ausgänge: Kanal, Modus, PWM, Namen','Adresse, Gruppen, RC-System','UART B/C, LiPo-Sensoren','WLAN-Name, Passwort, Gerätename','Funk-Kopplung, LED-Farbfolge'],
  keep:'Platine, Flash-Backups'});
</script>
<script>
let state={},curOut=-1,pollTimer=null;
const $ = id => document.getElementById(id);

const TABS=['overview','outputs','rc','funk','wifi','debug'];   // NEU Funk
function showTab(t){
  TABS.forEach(n=>{
    $('tab-'+n).style.display=(n===t?'block':'none');
  });
  document.querySelectorAll('nav .tab').forEach((el,i)=>{
    el.classList.toggle('active',TABS[i]===t);
  });
  if(t==='debug') startPoll(); else stopPoll();
  if(t==='funk') startFunkPoll(); else stopFunkPoll();
  if(t==='overview'||t==='outputs'||t==='wifi') fetchStatus();
  if(t==='rc'||t==='wifi') fetchConfig();
}

async function api(path,opts={}){
  try{const r=await fetch(path,opts);return r.ok?r.json():null;}catch{return null;}
}

async function fetchStatus(){
  const d=await api('/api/status');
  if(!d)return;
  state=d;
  const dot=$('dot');
  dot.className='dot '+(d.bus_ok?'ok':'err');
  $('hv').textContent=(d.version||'v?')+' · '+d.rc_system_name+(d.bus_ok?' · Signal OK':' · Kein Signal');
  const apEl=$('wifi-ap-state');
  if(apEl) apEl.textContent=d.wifi_ap_active?'an':'aus';
  renderTiles(d);
  if(curOut>=0) renderOutDetail(d,curOut);
  showFunkSummary(d.funk);   // NEU Funk
  // Kanalwerte auf Startseite
  if(d.channels && d.bus_ok){
    $('card-channels').style.display='';
    $('ch-grid').innerHTML=d.channels.map((v,i)=>
      `<div style="background:var(--surf2);border:1px solid var(--border);border-radius:4px;padding:4px 6px">
       <span style="color:var(--sub)">CH${i+1}</span> ${v}</div>`
    ).join('');
  } else {
    $('card-channels').style.display='none';
  }
}

function renderTiles(d){
  const g=$('tile-grid');
  g.innerHTML='';
  d.outputs.forEach((o,i)=>{
    const t=document.createElement('div');
    t.className='tile'+(o.on?' on':'')+(o.override?' override':'');
    t.innerHTML=
      `<div class="tile-name" style="cursor:pointer" onclick="showOutTab(${i})">${o.name}</div>`+
      `<div class="tile-sub">${o.on
        ?'<span class="badge badge-ok">AN</span>'
        :'<span class="badge badge-err">AUS</span>'}</div>`+
      (o.override?'<span class="lock">🔒</span>':'')+
      `<div class="tile-btns">`+
      `<button class="tile-btn-on"  onclick="event.stopPropagation();tileSwitch(${i},true)">AN</button>`+
      `<button class="tile-btn-off" onclick="event.stopPropagation();tileSwitch(${i},false)">AUS</button>`+
      `<button class="tile-btn-rel" onclick="event.stopPropagation();tileRelease(${i})">Frei</button>`+
      `<button class="tile-btn-cfg" onclick="event.stopPropagation();showOutTab(${i})">Cfg</button>`+
      `</div>`;
    g.appendChild(t);
  });
}

async function tileSwitch(i,on){
  await api('/api/switch',{method:'POST',headers:{'Content-Type':'application/json'},
    body:JSON.stringify({ch:i,on})});
  fetchStatus();
}
async function tileRelease(i){
  await api('/api/switch',{method:'POST',headers:{'Content-Type':'application/json'},
    body:JSON.stringify({ch:i,release:true})});
  fetchStatus();
}
function showOutTab(i){
  showTab('outputs');
  showOut(i);
}

function showOutList(){
  $('out-list').style.display='';
  $('out-detail').style.display='none';
  curOut=-1;
}
function showOut(i){
  curOut=i;
  $('out-list').style.display='none';
  $('out-detail').style.display='block';
  if(state.outputs) renderOutDetail(state,i);
  fetchStatus();
}
// NEU V3.10: Kanal-Quelle-Dropdown fuer einen Slot (1/2/3) aufbauen. Slot 2/3
// bekommen zusaetzlich die Option "Nicht verwendet" (255) - Konfig1 ist immer
// aktiv, Konfig2/3 sind optional (siehe evalSlotActive() in der .ino: k=255
// matched keinen der Bereiche und ist damit automatisch "nie aktiv").
function kanalOptionsHtml(slot,val){
  const kGrp=[{l:'Einzelkanal',v:Array.from({length:8},(_,n)=>n)},
              {l:'Kanal_L (<800)',v:Array.from({length:16},(_,n)=>20+n)},
              {l:'Kanal_H (>1200)',v:Array.from({length:16},(_,n)=>40+n)},
              {l:'MKan1',v:Array.from({length:8},(_,n)=>80+n)},   // NEU V3.00
              {l:'MKan2',v:Array.from({length:8},(_,n)=>88+n)}];  // NEU V3.00
  let h=`<select id="sel-kanal${slot}" style="width:100%" onchange="saveOutKanal(${slot})">`;
  if(slot>1){
    h+=`<optgroup label="Optionen"><option value="255"${val===255?' selected':''}>Nicht verwendet</option></optgroup>`;
  }
  kGrp.forEach(g=>{
    h+=`<optgroup label="${g.l}">`;
    // NEU V3.00: Nummerierung ueber die Position IN der Gruppe (idx), nicht
    // mehr ueber v%20 - das war nur zufaellig korrekt, solange alle Gruppen
    // bei einem Vielfachen von 20 anfingen (MKan2 beginnt bei 88).
    g.v.forEach((v,idx)=>{
      const n=(idx+1).toString().padStart(2,'0');
      h+=`<option value="${v}"${val===v?' selected':''}>${g.l.split(' ')[0]} ${n}</option>`;
    });
    h+='</optgroup>';
  });
  h+='</select>';
  return h;
}

// NEU V3.10: kompletten Konfig-Block (Kanal/Blink/PWM) fuer einen Slot
// (1/2/3) eines Ausgangs aufbauen - Slot 1 = bisheriges Verhalten (immer
// aktiv), Slot 2/3 = zusaetzliche, optionale Konfigurationen mit eigener
// Kanal-Quelle. Prioritaet bei mehreren aktiven Slots: 1 > 2 > 3 (siehe
// Output() in der .ino).
function buildSlotConfigHtml(slot,i,kanalVal,modeVal,pwmVal,isCrsf){
  const kHtml=kanalOptionsHtml(slot,kanalVal);

  const bv=[[0,'Dauerlicht'],[1,'0,01s'],[2,'0,02s'],[3,'0,03s'],[5,'0,05s'],
    [10,'0,1s'],[25,'0,25s'],[50,'0,5s'],[75,'0,75s'],[100,'1s'],
    [150,'1,5s'],[200,'2s'],[210,'2,1s'],[220,'2,2s'],[230,'2,3s'],[240,'2,4s'],[250,'2,5s']];
  const mInt=modeVal||0;
  const mH=(mInt>>8)&0xFF, mL=mInt&0xFF;
  let mAnHtml=`<select id="sel-mode-an${slot}" style="width:100%" onchange="saveOutMode(${slot})">`;
  bv.forEach(([v,l])=>mAnHtml+=`<option value="${v}"${mH===v?' selected':''}>${v===0?l:'Blinken '+l+' an'}</option>`);
  mAnHtml+='</select>';
  let mAusRow='';
  if(mH>0){
    let h=`<select id="sel-mode-aus${slot}" style="width:100%" onchange="saveOutMode(${slot})">`;
    bv.filter(([v])=>v>0).forEach(([v,l])=>h+=`<option value="${v}"${mL===v?' selected':''}>${'Blinken '+l+' aus'}</option>`);
    h+='</select>';
    mAusRow=`<div class="row"><label>Blink AUS-Zeit</label>${h}</div>`;
  }

  // PWM-Quelle: MWprop nur bei CRSF
  // v5.12: zusaetzlich "RC-Kanal 1-16" (Helligkeit folgt Poti/Schieber, 300-315)
  const pwm=pwmVal;
  const isMW=(pwm>=400&&pwm<=407);   // v5.28: MWprop 400-407
  const isCh=(pwm>=300&&pwm<=315);
  const isFest=!isMW&&!isCh;
  let pHtml=`<select id="sel-pwm-src${slot}" style="width:100%" onchange="saveOutPwmSrc(${slot})">`;
  pHtml+=`<option value="255"${isFest?' selected':''}>Festwert (0-255)</option>`;
  if(isCrsf){
    pHtml+=`<option value="${400+i}"${isMW?' selected':''}>MWprop (Kanal=${i+1}, auto)</option>`;
  }
  for(let c=0;c<16;c++) pHtml+=`<option value="${300+c}"${pwm===300+c?' selected':''}>RC-Kanal ${c+1} (Poti/Schieber)</option>`;
  pHtml+='</select>';

  // PWM-Slider (bei Festwert)
  const sv=isFest?pwm:255;
  const slRow=isFest?`<div class="row"><label>PWM-Wert: <b id="pwm-val${slot}">${sv}</b></label>
    <input type="range" min="0" max="255" step="5" value="${sv}" style="width:100%;margin-top:4px"
      oninput="$('pwm-val${slot}').textContent=this.value" onchange="saveOutPwm(${slot},this.value)"></div>`:'';

  return `
    <div class="row"><label>Kanal-Quelle</label>${kHtml}</div>
    <div class="row"><label>Blink AN-Zeit</label>${mAnHtml}</div>
    ${mAusRow}
    <div class="row"><label>PWM-Quelle</label>${pHtml}</div>
    ${slRow}`;
}

function renderOutDetail(d,i){
  const o=d.outputs[i];
  $('out-title').textContent=o.name;
  const sb=$('out-state-big');
  sb.textContent=o.on?'AN':'AUS';
  sb.className='state-big '+(o.on?'state-on':'state-off');
  const isCrsf=(state&&state.rc_system_boot>=4);   // NEU Funk

  // NEU V3.10: bis zu 3 Konfigurationen pro Ausgang, Prioritaet 1>2>3 -
  // Konfig1 = bisheriges kanal/mode/pwm, Konfig2/3 = kanal2/mode2/pwm2 bzw.
  // kanal3/mode3/pwm3 (jeweils optional, Default "Nicht verwendet"=255).
  const slot1Html=buildSlotConfigHtml(1,i,o.kanal,o.mode,o.pwm,isCrsf);
  const slot2Html=buildSlotConfigHtml(2,i,o.kanal2,o.mode2,o.pwm2,isCrsf);
  const slot3Html=buildSlotConfigHtml(3,i,o.kanal3,o.mode3,o.pwm3,isCrsf);

  $('out-cfg').innerHTML=`
    <div class="card-title">Konfig 1 – ${o.name} (h&ouml;chste Priorit&auml;t)</div>
    ${slot1Html}
    <hr class="sep">
    <div class="card-title">Konfig 2 (optional)</div>
    ${slot2Html}
    <hr class="sep">
    <div class="card-title">Konfig 3 (optional, niedrigste Priorit&auml;t)</div>
    ${slot3Html}
    <hr class="sep">
    ${specialHtml(o,d)}
    <hr class="sep">
    <div class="row"><label>Override</label><span>${o.override?'<b>Aktiv</b>':'Inaktiv'}</span></div>
    <div class="row" style="margin-top:6px">
      <button class="btn btn-primary" onclick="saveOutName()">Name ändern</button>
    </div>`;
}
// v5.12: Failsafe und Leck-Aktion je Ausgang
const FS_OPTS=['Aus','Halten (letzter Zustand)','An','Blinken langsam','Blinken schnell','Blitz'];
const LK_OPTS=['Keine Wirkung','An (z. B. Pumpe)','Blinken langsam','Blinken schnell','Blitz','Aus (z. B. Motor-Relais)'];
function pwmSlider(id,val,key){
  return `<div class="row"><label>PWM-Wert: <b id="${id}-v">${val}</b></label>
    <input type="range" min="0" max="255" step="5" value="${val}" style="width:100%;margin-top:4px"
      oninput="$('${id}-v').textContent=this.value" onchange="saveOutSpecial('${key}',this.value)"></div>`;
}
function specialHtml(o,d){
  const fm=o.fs_mode||0, lm=o.lk_mode||0;
  let h=`<div class="card-title">Bei Signalverlust (Failsafe)</div>
    <div class="row"><label>Verhalten</label><select id="sel-fs" style="width:100%" onchange="saveOutSpecial('fs_mode',this.value)">`+
    FS_OPTS.map((t,k)=>`<option value="${k}"${k===fm?' selected':''}>${t}</option>`).join('')+'</select></div>';
  if(fm>=2) h+=pwmSlider('fs-pwm',o.fs_pwm,'fs_pwm');
  if(d.leak_role){
    h+=`<hr class="sep"><div class="card-title">Bei Leck-Alarm</div>
      <div class="row"><label>Verhalten</label><select id="sel-lk" style="width:100%" onchange="saveOutSpecial('lk_mode',this.value)">`+
      LK_OPTS.map((t,k)=>`<option value="${k}"${k===lm?' selected':''}>${t}</option>`).join('')+'</select></div>';
    if(lm>=1&&lm<=4) h+=pwmSlider('lk-pwm',o.lk_pwm,'lk_pwm');
    h+=`<div class="row"><label>Nachlauf (alle)</label><select id="sel-lkrun" style="width:100%" onchange="saveLeakRun(this.value)">`+
      [0,10,30,60,120,180,250].map(v=>`<option value="${v}"${v===d.leak_run?' selected':''}>${v} s</option>`).join('')+
      (([0,10,30,60,120,180,250].includes(d.leak_run))?'':`<option value="${d.leak_run}" selected>${d.leak_run} s</option>`)+'</select></div>';
    h+=`<div class="row"><span style="color:var(--sub);font-size:12px">Wirkt immer, auch ohne Signal, und vor dem Failsafe. Nach dem Trocknen l&auml;uft die Aktion noch die Nachlaufzeit weiter.${d.leak_act?' <b>Gerade aktiv.</b>':''}</span></div>`;
  }
  return h;
}
async function saveOutSpecial(key,val){
  if(curOut<0)return;
  const body={ch:curOut}; body[key]=parseInt(val);
  await api('/api/output',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(body)});
  fetchStatus();
}
async function saveLeakRun(val){
  await api('/api/config',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({leak_run:parseInt(val)})});
  fetchStatus();
}
// NEU V3.10: slot 1/2/3 -> jeweils eigenes JSON-Feld (kanal/kanal2/kanal3)
function slotField(base,slot){ return slot===1?base:base+slot; }
async function saveOutKanal(slot){
  if(curOut<0)return;
  const body={ch:curOut};
  body[slotField('kanal',slot)]=parseInt($('sel-kanal'+slot).value);
  await api('/api/output',{method:'POST',headers:{'Content-Type':'application/json'},
    body:JSON.stringify(body)});
  fetchStatus();
}
async function saveOutMode(slot){
  if(curOut<0)return;
  const an=parseInt($('sel-mode-an'+slot).value);
  const ausEl=$('sel-mode-aus'+slot);
  const aus=ausEl?parseInt(ausEl.value):an;
  const body={ch:curOut};
  body[slotField('mode',slot)]=(an<<8)|aus;
  await api('/api/output',{method:'POST',headers:{'Content-Type':'application/json'},
    body:JSON.stringify(body)});
  fetchStatus();
}
async function saveOutPwmSrc(slot){
  if(curOut<0)return;
  const body={ch:curOut};
  body[slotField('pwm',slot)]=parseInt($('sel-pwm-src'+slot).value);
  await api('/api/output',{method:'POST',headers:{'Content-Type':'application/json'},
    body:JSON.stringify(body)});
  fetchStatus();
}
async function saveOutPwm(slot,val){
  if(curOut<0)return;
  const body={ch:curOut};
  body[slotField('pwm',slot)]=parseInt(val);
  await api('/api/output',{method:'POST',headers:{'Content-Type':'application/json'},
    body:JSON.stringify(body)});
}
async function saveOutName(){
  if(curOut<0)return;
  const nm=prompt('Neuer Name (max. 16 Zeichen):',state.outputs[curOut].name);
  if(!nm)return;
  await api('/api/output',{method:'POST',headers:{'Content-Type':'application/json'},
    body:JSON.stringify({ch:curOut,name:nm.substring(0,16)})});
  fetchStatus();
}

async function switchOut(on){
  if(curOut<0)return;
  await api('/api/switch',{method:'POST',headers:{'Content-Type':'application/json'},
    body:JSON.stringify({ch:curOut,on})});
  fetchStatus();
}
async function releaseOut(){
  if(curOut<0)return;
  await api('/api/switch',{method:'POST',headers:{'Content-Type':'application/json'},
    body:JSON.stringify({ch:curOut,release:true})});
  fetchStatus();
}
async function releaseAll(){
  for(let i=0;i<8;i++)
    await api('/api/switch',{method:'POST',headers:{'Content-Type':'application/json'},
      body:JSON.stringify({ch:i,release:true})});
  fetchStatus();
}

// NEU v5.00: Platine. Chip (C3/S3/ESP32) erkennt die Firmware selbst,
// beim klassischen ESP32 waehlt man hier die Platine (v5.26: RC-Modellbauer D1
// oder Nachbau-TXRX-D1, wirkt nach Neustart).
function showBoard(d){
  $('row-board').style.display=d.board_select?'':'none';
  if(d.board_select) $('sel-board').value=d.board;
  const b=d.board_info||{};
  $('board-pins').innerHTML=`Aktiv: <b>${b.name||'?'}</b> (${b.chip||''})<br>`+
    `CRSF/SBUS: RX ${b.rx} / TX ${b.tx}<br>Ausg&auml;nge 1&ndash;8: GPIO ${(b.out||[]).join(', ')}<br>`+
    `Status-LED: ${b.led}<br>WLAN beim Start: ${b.wifi}`;
  $('board-help').textContent=d.board_select
    ?'Der Chip wird automatisch erkannt. RC-Modellbauer D1 und Nachbau-TXRX-D1 haben denselben Chip, deshalb hier wählen. Die Ausgangspins wechseln nach einem Neustart.'
    :'Diese Platine erkennt die Firmware automatisch am Chip.';
}
async function onBoardChange(){
  await api('/api/config',{method:'POST',headers:{'Content-Type':'application/json'},
    body:JSON.stringify({board:parseInt($('sel-board').value)})});
  $('board-hint').innerHTML='Gespeichert, wirkt nach Neustart. <a href="#" onclick="restartForPorts();return false">Jetzt neu starten</a>';
}

// ─── NEU Funk (RC_Common 1.5.0 funk_link) ───────────────────────────
function funkAmp(loss,rssi,ok){
  if(!ok) return 'r';
  if(loss<1&&rssi>-75) return 'g';
  if(loss<=5&&rssi>=-85) return 'y';
  return 'r';
}
function fmtLoss(v){return v.toFixed(1).replace('.',',')+' %';}
function showFunkSummary(f){
  const on=!!(f&&f.role);
  $('tab-btn-funk').style.display=on?'':'none';
  $('card-funk-ov').style.display=on?'':'none';
  if(!on) return;
  const n=f.peers;
  $('ov-funk-amp').className='amp '+funkAmp(f.loss,f.rssi,f.connected);
  $('ov-funk-text').textContent=f.connected
    ?`Funk (${f.role}): verbunden, ${n} ${n===1?'Gegenstelle':'Gegenstellen'}, ${fmtLoss(f.loss)} Verlust`
    :`Funk (${f.role}): keine Funk-Verbindung`;
}
function fillFunkCfg(d){
  const s=$('sel-funk-ch');
  if(!s.options.length) for(let c=1;c<=13;c++) s.add(new Option('Kanal '+c+([1,6,11].includes(c)?' (empfohlen)':''),c));
  $('inp-funk-id').value=d.funk_id; s.value=d.funk_ch;
  $('sel-funk-pwr').value=d.funk_pwr; $('sel-funk-rate').value=d.funk_rate;
  $('sel-funk-back').value=d.funk_back?1:0;
  $('funk-uid').textContent=d.funk_uid||(d.rc_system==7?'keine (WM-Master braucht sie)':'keine (Kennung gilt)');   // v5.19
}
function showFunkCfg(rc){
  const wm=rc===7;   // v5.19: Wilhelm Meiers ESP-NOW-Master
  $('card-funk-cfg').style.display=(rc>=5&&rc<=7)?'':'none';
  $('row-funk-rate').style.display=rc===5?'':'none';
  $('row-funk-back').style.display=(rc===6||wm)?'':'none';
  $('row-funk-id').style.display=wm?'none':'';
  $('row-funk-phrase').style.display=(rc>=5&&rc<=7)?'':'none';   // v5.20: auch Zentrale/Teilnehmer (optional)
  $('row-funk-uid').style.display=(rc>=5&&rc<=7)?'':'none';
  $('btn-funk-phrase-del').style.display=wm?'none':'';
  $('lbl-funk-ch').textContent=wm?'Startkanal (Suche)':'Funkkanal';
  $('funk-help').textContent=rc===5
    ?'Zentrale: Kanäle kommen vom Empfänger am Kabel und gehen zusätzlich in den Funk. Pro Fahrzeug genau eine Zentrale.'
    :wm?'WM-Master: Der ELRS-Empfänger mit Wilhelm Meiers ESP-NOW-Master (ELRS-Fork, Protokoll v5/v6) schickt Kanäle und Lua direkt per Funk. Bindephrase wie beim Empfänger eintragen. Den Kanal sucht das Modul selbst (Vorgabe beim Master: Kanal 1). Bis zu 4 Module je Master, der Kabel-Eingang (UART A) bleibt frei.'
    :'Teilnehmer: Kanäle kommen aus dem Funk, der Kabel-Eingang (UART A) bleibt frei. Kennung und Kanal wie bei der Zentrale einstellen.';
  if(!wm) $('funk-help').textContent+=' Optional: Mit Bindephrase (z. B. dieselbe wie bei ELRS) zählt statt der Kennung die UID daraus; dann bei allen Teilen dieselbe Phrase eintragen, auch am CRSF-Link. Diese Phrase ist getrennt von der WM-Master-Phrase.';
}
async function onFunkPhraseDel(){   // v5.20: Bindephrase entfernen, dann gilt wieder die Kennung
  await api('/api/config',{method:'POST',headers:{'Content-Type':'application/json'},
    body:JSON.stringify({funk_phrase_clear:true})});
  const d=await api('/api/config');
  if(d) $('funk-uid').textContent=d.funk_uid||'keine (Kennung gilt)';
  const h=$('funk-hint');
  h.innerHTML='Bindephrase gelöscht, es gilt wieder die Kennung (nach Neustart). <a href="#" onclick="restartForPorts();return false">Jetzt neu starten</a>';
  h.style.color='var(--green)';
}
async function onFunkPhrase(){   // v5.19: UID rechnet das Modul (MD5 wie ELRS), die Phrase wird nicht gespeichert
  const ph=$('inp-funk-phrase').value;
  if(!ph.trim()){alert('Bitte die Bindephrase eintragen.');return;}
  const r=await api('/api/config',{method:'POST',headers:{'Content-Type':'application/json'},
    body:JSON.stringify({funk_phrase:ph})});
  $('inp-funk-phrase').value='';
  const d=await api('/api/config');
  if(d) $('funk-uid').textContent=d.funk_uid||'-';
  const h=$('funk-hint');
  h.innerHTML='Bindephrase übernommen, wirkt nach Neustart. <a href="#" onclick="restartForPorts();return false">Jetzt neu starten</a>';
  h.style.color='var(--green)';
}
async function onFunkCfg(){
  const id=Math.max(1,Math.min(255,parseInt($('inp-funk-id').value)||1));
  $('inp-funk-id').value=id;
  await api('/api/config',{method:'POST',headers:{'Content-Type':'application/json'},
    body:JSON.stringify({funk_id:id,funk_ch:parseInt($('sel-funk-ch').value),
      funk_pwr:parseInt($('sel-funk-pwr').value),funk_rate:parseInt($('sel-funk-rate').value),
      funk_back:$('sel-funk-back').value==='1'})});
  const h=$('funk-hint');
  h.innerHTML='Gespeichert, wirkt nach Neustart. <a href="#" onclick="restartForPorts();return false">Jetzt neu starten</a>';
  h.style.color='var(--green)';
}
let funkTimer=null;
function startFunkPoll(){fetchFunk();funkTimer=setInterval(fetchFunk,1000);}
function stopFunkPoll(){clearInterval(funkTimer);}
async function funkReset(){await api('/api/funk/reset',{method:'POST'});fetchFunk();}
async function fetchFunk(){
  const f=await api('/api/funk');
  if(!f) return;
  const ok=f.connected;
  $('f-amp').className='amp '+funkAmp(f.loss,f.rssi,ok);
  $('f-name').textContent=f.name+' @'+f.addr_nr;
  $('f-role').textContent=f.role; $('f-role').className='badge badge-ok';
  $('f-state').textContent=ok?'Funk-Verbindung da':'keine Funk-Verbindung';
  $('f-state').className='badge '+(ok?'badge-ok':'badge-err');
  $('f-sub').textContent=`Kennung ${f.id} · Kanal ${f.ch} · ${f.pwr} dBm · CRSF-Adresse ${f.addr} · MAC ${f.mac}`;
  const w=[];
  if(f.conflict) w.push('⚠ Funk-Konflikt: eine zweite Zentrale mit derselben Kennung ist im Funk. Pro Fahrzeug nur eine Zentrale.');
  if(f.dup_addr) w.push('⚠ Adresskonflikt: eine Gegenstelle hat dieselbe CRSF-Adresse ('+f.addr+'). Ihre Lua-Menüs stören sich. Modul-Adresse im Reiter RC-System ändern.');
  if(f.wm){   // v5.19: WM-Master
    if(!f.wm.uid) w.push('Keine Bindephrase eingestellt: Reiter RC-System, Karte Funk.');
    else if(!f.wm.found) w.push('Suche den WM-Master (UID '+f.wm.uid+'), gerade Kanal '+f.ch+(f.wm.scan?'':' (keine Suche, solange das WLAN an ist: Startkanal muss zum Master passen)')+'.');
    else if(f.wm.slot<0) w.push('Master gefunden, Anmeldung läuft ('+f.wm.joins+' Anmeldungen gesendet, '+f.wm.missed+' Sendefenster verpasst, RSSI '+f.rssi+' dBm).');
    else if(!f.wm.valid) w.push('Master meldet: ELRS-Link weg. Ausgänge im Failsafe.');
  }
  if(!ok&&(f.role==='Teilnehmer'||f.role==='WM-Teilnehmer')) w.push('Failsafe: seit '+(f.lost_ms/1000).toFixed(1).replace('.',',')+' s nichts von der Zentrale. Ausgänge im Failsafe, an UART B/C geht nichts weiter.');
  $('f-warn').style.display=w.length?'':'none'; $('f-warn').innerHTML=w.join('<br>');
  const o=f.own, Z=(f.role==='Zentrale');
  const tiles=Z
    ?[[o.ch_cable,'Kanäle vom Kabel'],[o.frames_out,'Frames in den Funk'],[o.frames_in,'Antworten aus Funk'],
      [o.sent,'Pakete gesendet'],[o.noack,'nicht zugestellt'],[o.qfull,'Warteschlange voll']]
    :[[o.ch_funk,'Kanäle aus Funk'],[o.frames_in,'Frames aus Funk'],[o.frames_out,'Antworten in den Funk'],
      [o.sent,'Pakete gesendet'],[o.noack,'nicht zugestellt'],[o.qfull,'Warteschlange voll']];
  $('f-own').innerHTML=tiles.map(t=>`<div><b>${t[0]}</b><span>${t[1]}</span></div>`).join('')
    // v5.02: Gesamtzaehler fuer die Fehlersuche
    +(f.total?`<div style="grid-column:1/-1;font-size:12px;color:var(--sub)">Gesamt: ${Z?'Frames in den Funk':'Antworten in den Funk'} ${f.total.frames_out} · gesendet ${f.total.sent} · aus Funk ${f.total.frames_in} · Bytes geschrieben ${f.total.wr_bytes} · verworfen: ohne Gegenstelle ${f.total.no_peer}, Rückkanal aus ${f.total.back_drop}, Rahmenfehler ${f.total.wr_resync} · Sendefehler ${o.senderr}</div>`:'');
  $('f-peers-title').textContent='Gegenstellen ('+f.peers.length+')';
  $('f-peers').innerHTML=f.peers.length?f.peers.map(p=>{
    const a=funkAmp(p.loss,p.rssi,p.alive);
    return `<div class="peer"><div class="peer-top"><span class="amp ${a}"></span><b>${p.name}</b>`+
      `<span class="badge ${p.role==='Zentrale'?'badge-warn':'badge-ok'}">${p.role}</span>`+
      `<span class="mac">${p.addr} · ${p.mac}</span></div>`+
      `<div class="peer-grid">`+
      `<div><span>${Z?'Antworten/s':'Pakete/s'}</span><b>${p.pps}</b></div>`+
      `<div><span>Verlust</span><b>${fmtLoss(p.loss)}</b></div>`+
      `<div><span>RSSI</span><b>${p.rssi} dBm</b></div>`+
      `<div><span>Aussetzer &gt;200 ms</span><b>${p.drops}</b></div>`+
      `<div><span>längste Lücke</span><b>${p.gap} ms</b></div>`+
      `<div><span>verbunden seit</span><b>${p.up}</b></div></div></div>`;
  }).join(''):'<div style="color:var(--sub);font-size:13px">Noch keine Gegenstelle gefunden. Kennung und Funkkanal müssen bei allen Teilen gleich sein.</div>';
}

async function fetchConfig(){
  const d=await api('/api/config');
  if(!d)return;
  $('sel-rc').value=d.rc_system;
  // SBUS: Einkanal-Kanal (crsf_channel wird fuer SBUS als Einkanal-Kanal genutzt)
  // Wenn einkanal_mode==999 -> Deaktiviert im Kanal-Dropdown
  const ek=parseInt(d.einkanal_mode);
  $('sel-sbus-ch').value=(ek===999)?999:parseInt(d.crsf_channel);
  $('sel-ek').value=(ek===999)?0:ek;
  // CRSF: Modul-Adresse
  $('sel-adr').value=d.modul_adress;
  // NEU V3.00: MKan-Gruppen
  $('sel-mkan-adr0').value=d.ek_gadr0;
  $('sel-mkan-adr1').value=d.ek_gadr1;
  $('sel-mkan-ch0').value=d.sbus_gch0;
  $('sel-mkan-mode0').value=d.sbus_gmode0;
  $('sel-mkan-ch1').value=d.sbus_gch1;
  $('sel-mkan-mode1').value=d.sbus_gmode1;
  $('inp-dnam').value=d.dnam;
  $('inp-ssid').value=d.ssid;
  $('inp-pass').value=d.pass;
  $('inp-ip').value=d.ip;
  $('sel-wifi-auto').value=d.wifi_auto?1:0;
  $('inp-wifi-auto-to').value=d.wifi_auto_timeout;
  $('sel-wifi-always').value=d.wifi_always_on?1:0;
  updateWifiAlwaysOnHint();
  // NEU v4.04: UART B/C
  rcFillSelect($('sel-portb'),d.port_roles||RC_ROLES,d.portb_role);
  rcFillSelect($('sel-portc'),d.port_roles||RC_ROLES,d.portc_role);
  fillBaud($('sel-portb-baud'),d.portb_baud);
  fillBaud($('sel-portc-baud'),d.portc_baud);
  window._portRole=[d.portb_role,d.portc_role];
  rcFillSportId($('sel-sport0'),d.sport_poll0);   // v5.06
  rcFillSportId($('sel-sport1'),d.sport_poll1);
  rcFillSelect($('sel-sport-src'),RC_SPORT_SRC,d.sport_src);
  showSportRows();
  // v5.08: Leckagesensor (RC_Common rcLeak*), Status jede Sekunde im RC-Reiter
  if(!$('leak-rows')._leak){   // v5.24: je UART ein Fuehler (UART C: leak2_*)
    rcLeakRows($('leak-rows'),{title:'Leck UART B',post:onLeakChange});
    rcLeakRows($('leak-rows2'),{title:'Leck UART C',pre:'leak2_',post:onLeakChange});
    rcLeakPoll($('leak-rows'),'/api/status',st=>st.ports&&st.ports.leak);
    rcLeakPoll($('leak-rows2'),'/api/status',st=>st.ports&&st.ports.leak2);
  }
  rcLeakFill($('leak-rows'),d);
  rcLeakFill($('leak-rows2'),d);
  $('row-portc').style.display=d.has_portc?'':'none';
  $('row-portc-baud').style.display=d.has_portc?'':'none';
  $('portc-dup').style.display=d.portc_dup?'block':'none';
  // NEU v5.00: Platine + UART B nur, wenn vorhanden
  $('portb-none').style.display=d.has_portb===false?'block':'none';
  $('port-rows').style.display=d.has_portb===false?'none':'';
  showBoard(d);
  fillFunkCfg(d);   // NEU Funk
  updateRcRows(d.rc_system, ek);
  window._rcBoot=parseInt(d.rc_system);
}

// Sichtbarkeit der Rows je nach RC-System und Einkanal-Status
// RC-Sound Logik: CRSF -> nur Modul-Adresse; SBUS -> Kanal + (wenn aktiv) Modus
function updateRcRows(rc, ek){
  const isCrsf=(parseInt(rc)>=4);   // NEU Funk: 5/6 sind CRSF
  showFunkCfg(parseInt(rc));
  const ekAktiv=(ek!==999);
  $('row-sbus-ch').style.display=isCrsf?'none':'';
  $('row-ek').style.display=(isCrsf||!ekAktiv)?'none':'';
  $('row-adr').style.display=isCrsf?'':'none';
  // NEU V3.00: MKan-Gruppen - Adresse bei CRSF, Kanal+Modus bei SBUS
  $('row-mkan-adr0').style.display=isCrsf?'':'none';
  $('row-mkan-adr1').style.display=isCrsf?'':'none';
  $('row-mkan-ch0').style.display=isCrsf?'none':'';
  $('row-mkan-mode0').style.display=isCrsf?'none':'';
  $('row-mkan-ch1').style.display=isCrsf?'none':'';
  $('row-mkan-mode1').style.display=isCrsf?'none':'';
}

// RC-System Wechsel: sofort speichern, bei SBUS<->CRSF Wechsel: Neustart
async function onRcChange(){
  const newRc=parseInt($('sel-rc').value);
  const curEk=parseInt($('sel-ek').value)||0;
  updateRcRows(newRc, $('sel-sbus-ch').value==999?999:curEk);
  const oldRc=window._rcBoot||newRc;
  const needsRestart=(newRc!==oldRc)&&(newRc>=4||oldRc>=4);   // NEU Funk: startet beim Booten
  await api('/api/config',{method:'POST',headers:{'Content-Type':'application/json'},
    body:JSON.stringify({rc_system:newRc})});
  const hint=$('rc-hint');
  if(needsRestart){
    rcRestart(hint);   // v5.27: wartet, bis das Modul wieder antwortet
  } else {
    hint.textContent='Gespeichert.'; hint.style.color='var(--green)';
    setTimeout(()=>{hint.textContent='';},2000);
  }
}

// SBUS Einkanal-Kanal: speichert crsf_channel; Deaktiviert -> einkanal_mode=999
async function onSbusChChange(){
  const v=parseInt($('sel-sbus-ch').value);
  const deakt=(v===999);
  // Einkanal-Modus Row ein/ausblenden
  $('row-ek').style.display=deakt?'none':'';
  if(deakt){
    await api('/api/config',{method:'POST',headers:{'Content-Type':'application/json'},
      body:JSON.stringify({einkanal_mode:999,crsf_channel:parseInt($('sel-sbus-ch').value)})});
  } else {
    // Setzt crsf_channel auf gewaehlten SBUS Kanal; einkanal_mode bleibt
    await api('/api/config',{method:'POST',headers:{'Content-Type':'application/json'},
      body:JSON.stringify({crsf_channel:v,einkanal_mode:parseInt($('sel-ek').value)||0})});
  }
}

// Einkanal-Modus (Normal / WM Adr 0-3)
async function onEkChange(){
  await api('/api/config',{method:'POST',headers:{'Content-Type':'application/json'},
    body:JSON.stringify({einkanal_mode:parseInt($('sel-ek').value)})});
}

// CRSF Modul-Adresse
// v4.05: Baudraten-Auswahl (Liste aus /rc_common.js mit "Auto", eigener
// Wert bleibt erhalten)
function fillBaud(sel,cur){ rcFillBaud(sel,cur); }
// NEU v4.04: Rolle UART B/C speichern, wirkt nach Neustart. v4.05: neue
// Rolle schlaegt ihre Baudrate vor (Raw/Aus behalten die bisherige).
async function onPortChange(){
  const r=[parseInt($('sel-portb').value),parseInt($('sel-portc').value)];
  [['sel-portb-baud',0],['sel-portc-baud',1]].forEach(([id,i])=>{
    const b=rcRoleDefaultBaud(r[i]);
    if(window._portRole&&r[i]!==window._portRole[i]&&b&&r[i]!==4) fillBaud($(id),b);
  });
  window._portRole=r;
  showSportRows();
  await api('/api/config',{method:'POST',headers:{'Content-Type':'application/json'},
    body:JSON.stringify({portb_role:r[0],portc_role:r[1],
      portb_baud:parseInt($('sel-portb-baud').value),
      portc_baud:parseInt($('sel-portc-baud').value)})});
  const h=$('port-hint');
  h.innerHTML='Gespeichert, wirkt nach Neustart. <a href="#" onclick="restartForPorts();return false">Jetzt neu starten</a>';
  h.style.color='var(--green)';
}
// v5.06: LiPo-Felder nur bei Rolle S.Port, Aenderung wirkt sofort
function showSportRows(){
  const r=[parseInt($('sel-portb').value),parseInt($('sel-portc').value)];
  $('sport-rows').style.display=(r[0]===2||($('row-portc').style.display!=='none'&&r[1]===2))?'':'none';
  const lb=r[0]===5,lc=$('row-portc').style.display!=='none'&&r[1]===5;   // v5.24: je UART ein Fuehler
  $('leak-rows').style.display=lb?'':'none';   // v5.08
  $('leak-rows2').style.display=lc?'':'none';
  const hint=$('leak-rows2').querySelector('div[style]'); if(hint) hint.style.display=lb?'none':'';
}
async function onLeakChange(o){   // v5.08
  await api('/api/config',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(o)});
  const h=$('port-hint'); h.textContent=(o.leak_test||o.leak2_test)?'Test-Alarm 10 s: Telemetrie meldet Alarm.':'Leckagesensor gespeichert.'; h.style.color='var(--green)';
}
async function onSportChange(){
  await api('/api/config',{method:'POST',headers:{'Content-Type':'application/json'},
    body:JSON.stringify({sport_poll0:parseInt($('sel-sport0').value),
      sport_poll1:parseInt($('sel-sport1').value),
      sport_src:parseInt($('sel-sport-src').value)})});
  const h=$('port-hint'); h.textContent='LiPo-Einstellung gespeichert.'; h.style.color='var(--green)';
}
// v5.27: gemeinsamer Neustart (rc_common.js): Seite laedt neu, sobald das
// Modul wieder antwortet; ein eingeschaltetes WLAN bleibt an
function restartForPorts(){ rcRestart($('port-hint')); }
async function onAdrChange(){
  await api('/api/config',{method:'POST',headers:{'Content-Type':'application/json'},
    body:JSON.stringify({modul_adress:parseInt($('sel-adr').value)})});
}
// NEU V3.00: MKan-Gruppe g (0 oder 1) - Adresse (CRSF) bzw. Kanal+Modus (SBUS)
async function onMkanChange(g){
  const isCrsf=(parseInt($('sel-rc').value)>=4);
  const body={};
  if(isCrsf){
    body['ek_gadr'+g]=parseInt($('sel-mkan-adr'+g).value);
  } else {
    body['sbus_gch'+g]=parseInt($('sel-mkan-ch'+g).value);
    body['sbus_gmode'+g]=parseInt($('sel-mkan-mode'+g).value);
  }
  await api('/api/config',{method:'POST',headers:{'Content-Type':'application/json'},
    body:JSON.stringify(body)});
}
async function saveWifi(){
  const ip=$('inp-ip').value.trim();
  await api('/api/config',{method:'POST',headers:{'Content-Type':'application/json'},
    body:JSON.stringify({dnam:$('inp-dnam').value,ssid:$('inp-ssid').value,pass:$('inp-pass').value,ip:ip})});
  api('/api/restart',{method:'POST'});
  let s=5;
  const t=setInterval(()=>{
    if(--s<0){clearInterval(t);window.location.href='http://'+ip;}
  },1000);
  alert('WiFi gespeichert. Verbinde in 5s mit '+ip+'…');
}

// ─── WLAN jetzt (NEU v2.00) ────────────────────────────────────────────
// Wirkt sofort, ohne Neustart und ohne die Konfiguration zu speichern
// (siehe handleWifi() in webui.h) - unabhängig vom Auto-Failsafe unten.
async function toggleWifi(enable){
  await api('/api/wifi',{method:'POST',headers:{'Content-Type':'application/json'},
    body:JSON.stringify({enable})});
  fetchStatus();
}
async function saveWifiAuto(){
  await api('/api/config',{method:'POST',headers:{'Content-Type':'application/json'},
    body:JSON.stringify({
      wifi_auto:$('sel-wifi-auto').value==='1',
      wifi_auto_timeout:parseInt($('inp-wifi-auto-to').value)||60
    })});
}

// ─── WLAN dauerhaft aktiv (NEU v2.02) ──────────────────────────────────
// Rein persistierend, wirkt erst ab dem naechsten Neustart (siehe
// webui_init()/wifiFailsafeCheck() in der .ino) - bewusst kein sofortiges
// toggleWifi() hier, analog zum Soundmodul-Projekt seit dessen v7.15.
async function onWifiAlwaysOnChange(){
  await api('/api/config',{method:'POST',headers:{'Content-Type':'application/json'},
    body:JSON.stringify({wifi_always_on:$('sel-wifi-always').value==='1'})});
  updateWifiAlwaysOnHint();
}
function updateWifiAlwaysOnHint(){
  $('wifi-auto-overridden-hint').style.display=($('sel-wifi-always').value==='1')?'block':'none';
}

// ─── Konfiguration Export/Import (NEU v2.00) ──────────────────────────
// Export: liest /api/config (globale Einstellungen) + /api/status (Ausgänge)
// und bietet das Ergebnis als Datei zum Download an - ganz normaler
// Browser-Download, da der Webserver direkt auf dem Modul läuft. Kein SD-
// Slot nötig/vorhanden - bewusst rein Browser-basiert.
// v4.06: Konfiguration einsammeln, gemeinsam fuer Export als Datei und
// Backup im Flash. null = Geraet nicht erreichbar.
async function collectConfig(){
  const cfg=await api('/api/config');
  const st=await api('/api/status');
  if(!cfg||!st) return null;
  return {
    device:'ESP32-MultiSwitch', version:st.version||'', exported:new Date().toISOString(),
    settings:cfg,
    outputs:st.outputs.map((o,i)=>({ch:i,name:o.name,kanal:o.kanal,pwm:o.pwm,mode:o.mode,
      kanal2:o.kanal2,pwm2:o.pwm2,mode2:o.mode2,     // NEU V3.10
      kanal3:o.kanal3,pwm3:o.pwm3,mode3:o.mode3,     // NEU V3.10
      fs_mode:o.fs_mode,fs_pwm:o.fs_pwm,lk_mode:o.lk_mode,lk_pwm:o.lk_pwm}))   // v5.12
  };
}
async function exportConfig(){
  const data=await collectConfig();
  if(!data){ alert('Export fehlgeschlagen (Gerät nicht erreichbar).'); return; }
  const cfg=data.settings;
  const text=JSON.stringify(data,null,2);
  let name='multiswitch-config';
  if(cfg.dnam) name+='-'+String(cfg.dnam).replace(/[^A-Za-z0-9_-]+/g,'_');
  name+='.json';
  const blob=new Blob([text],{type:'application/json'});
  const url=URL.createObjectURL(blob);
  const a=document.createElement('a');
  a.href=url; a.download=name;
  document.body.appendChild(a); a.click(); document.body.removeChild(a);
  setTimeout(()=>URL.revokeObjectURL(url),1000);
}

// Import: Datei einlesen, grob validieren, bestätigen lassen (WLAN-
// Zugangsdaten werden überschrieben), dann Schritt für Schritt über die
// bestehenden POST-Endpunkte einspielen und zum Schluss ohne Neustart
// speichern (/api/save).
function importConfigFile(file){
  if(!file) return;
  const reader=new FileReader();
  reader.onload=function(){
    let data;
    try{ data=JSON.parse(reader.result); }catch(e){ alert('Ungültige JSON-Datei.'); return; }
    if(!data||!data.settings||!Array.isArray(data.outputs)){
      alert('Datei enthält keine gültige MultiSwitch-Konfiguration.'); return;
    }
    if(!confirm('Aktuelle Konfiguration (inkl. WLAN-Zugangsdaten) durch die Datei ersetzen?')) return;
    importConfigData(data);
  };
  reader.onerror=function(){ alert('Datei konnte nicht gelesen werden.'); };
  reader.readAsText(file);
  // Sonst laesst sich dieselbe Datei kein zweites Mal auswaehlen (onchange
  // feuert bei unveraendertem value nicht erneut).
  $('cfg-import-file').value='';
}
const MWPROP_NEU_AB=528;   // v5.28: ab dieser Version MWprop 400-407
async function importConfigData(data){
  // v4.06: bisherigen Stand vorher automatisch im Flash sichern
  await rcBackupSnapshot(collectConfig);
  const s=data.settings||{};
  await api('/api/config',{method:'POST',headers:{'Content-Type':'application/json'},
    body:JSON.stringify({
      rc_system:s.rc_system, crsf_channel:s.crsf_channel, einkanal_mode:s.einkanal_mode,
      modul_adress:s.modul_adress, dnam:s.dnam, ssid:s.ssid, pass:s.pass, ip:s.ip,
      wifi_auto:s.wifi_auto, wifi_auto_timeout:s.wifi_auto_timeout,
      wifi_always_on:s.wifi_always_on,
      portb_role:s.portb_role, portc_role:s.portc_role,   // NEU v4.04
      portb_baud:s.portb_baud, portc_baud:s.portc_baud,   // v4.05
      sport_poll0:s.sport_poll0, sport_poll1:s.sport_poll1, sport_src:s.sport_src,  // v5.06
      leak_run:s.leak_run   // v5.12
    })});
  // v5.28: MWprop liegt auf 400-407. Dateien von aelteren Versionen
  // (MWprop 200-207) beim Import umrechnen.
  const vm=/v(\d+)\.(\d+)/.exec(data.version||'');
  const altMw=!vm||(+vm[1]*100+ +vm[2])<MWPROP_NEU_AB;
  const mw=p=>(altMw&&p>=200&&p<=207)?p+200:p;
  for(const o of (data.outputs||[])){
    if(o.ch===undefined) continue;
    o.pwm=mw(o.pwm); o.pwm2=mw(o.pwm2); o.pwm3=mw(o.pwm3);
    await api('/api/output',{method:'POST',headers:{'Content-Type':'application/json'},
      body:JSON.stringify({ch:o.ch,kanal:o.kanal,pwm:o.pwm,mode:o.mode,name:o.name,
        kanal2:o.kanal2,pwm2:o.pwm2,mode2:o.mode2,     // NEU V3.10
        kanal3:o.kanal3,pwm3:o.pwm3,mode3:o.mode3,     // NEU V3.10
        fs_mode:o.fs_mode,fs_pwm:o.fs_pwm,lk_mode:o.lk_mode,lk_pwm:o.lk_pwm})}); // v5.12
  }
  await api('/api/save',{method:'POST'});
  alert('Konfiguration importiert. Seite wird neu geladen…');
  window.location.reload();
}

// ─── Firmware-Update per WLAN (OTA, NEU v2.00) ─────────────────────────
// Echtes multipart/form-data an /api/otaupdate (RC_Common web_common.cpp) - Fortschritt per XHR-upload.onprogress,
// da fetch() das (noch) nicht zuverlaessig unterstuetzt. Bei Erfolg startet
// das Modul selbst neu; die Antwort trifft trotzdem noch ein, bevor die
// Verbindung tatsaechlich abbricht.
function uploadOtaFile(file){
  // v4.05: gemeinsamer Upload aus /rc_common.js (ab RC_Common 1.8.0 mit
  // Seitensperre, Erfolgsmeldung und Pruefung auf Komplett-Image)
  rcOtaUpload(file,$('ota-status'),$('ota-file'),function(ok,err){
    if(!ok) alert('Update fehlgeschlagen ('+rcErrText(err)+').');
  },()=>rcBackupSnapshot(collectConfig));   // v4.06: vorher Backup im Flash
}

// ─── Backup im Flash des Moduls (v4.06, RC_Common config_backup) ───────
function fbStatus(t,err){ const e=$('fb-status'); e.textContent=t; e.style.color=err?'var(--red)':'var(--green)'; }
async function flashBackupSave(){
  const data=await collectConfig();
  if(!data){ fbStatus('Gerät nicht erreichbar',1); return; }
  const r=await rcBackupSave(data,false);
  if(r.ok){ fbStatus('Im Modul gesichert'); if($('fb-list').style.display!=='none') flashBackupList(); }
  else fbStatus('Sichern fehlgeschlagen: '+rcErrText(r.error),1);
}
async function flashBackupList(){
  const r=await rcBackupList();
  if(!r.ok){ fbStatus('Fehler: '+rcErrText(r.error),1); return; }
  const n=rcBackupFill($('fb-select'),r.files);
  $('fb-list').style.display=n?'':'none';
  fbStatus(n?n+' Backup(s) im Modul':'Keine Backups im Modul',!n);
}
async function flashBackupRestore(){
  const name=$('fb-select').value;
  if(!name) return;
  const data=await rcBackupGet(name);
  if(!data||!data.settings||!Array.isArray(data.outputs)){ fbStatus('Backup ist keine gültige MultiSwitch-Konfiguration',1); return; }
  if(!confirm('Aktuelle Konfiguration (inkl. WLAN-Zugangsdaten) durch dieses Backup ersetzen?\n'+$('fb-select').selectedOptions[0].textContent)) return;
  importConfigData(data);
}
async function flashBackupDelete(){
  const name=$('fb-select').value;
  if(!name||!confirm('Backup im Modul löschen?\n'+$('fb-select').selectedOptions[0].textContent)) return;
  const r=await rcBackupDelete(name);
  if(r.ok) flashBackupList(); else fbStatus('Löschen fehlgeschlagen: '+rcErrText(r.error),1);
}

function startPoll(){pollTimer=setInterval(pollDebug,800);}
function stopPoll(){clearInterval(pollTimer);}
async function pollDebug(){
  const d=await api('/api/status');
  if(!d)return;
  let html='';
  html+=`BUS_OK: <b>${d.bus_ok?'JA':'NEIN'}</b> | RC: ${d.rc_system_name}<br>`;
  d.outputs.forEach((o,i)=>{
    html+=`Ausgang ${i+1} (${o.name}): ${o.on?'<b>AN</b>':'AUS'}`;
    if(o.override)html+=' 🔒';
    html+='<br>';
  });
  html+=`Einkanal-Data: 0x${d.einkanal_data_hex}<br>`;
  html+=`Kanäle: ${d.channels.map((v,i)=>`ch${i+1}=${v}`).join(' ')}<br>`;
  html+=`WLAN-AP: ${d.wifi_ap_active?'<b>an</b>':'aus'}<br>`;
  $('debug-body').innerHTML=html;

  // CRSF-Diagnose (NEU v2.00) - bei SBUS bleiben die Zaehler auf 0
  if(d.crsf_diag){
    const c=d.crsf_diag;
    let ch='';
    ch+=`Rohe Bytes: ${c.raw_bytes}<br>`;
    ch+=`Gültige Frames: ${c.valid_frames}<br>`;
    ch+=`CRC-Fehler: ${c.crc_errors}<br>`;
    ch+=`DEVICE_PING empfangen: ${c.device_pings}<br>`;
    ch+=`PARAMETER_READ empfangen: ${c.param_reads}<br>`;
    ch+=`PARAMETER_WRITE empfangen: ${c.param_writes}<br>`;
    if(c.devinfo_sent!==undefined)ch+=`DEVICE_INFO gesendet: ${c.devinfo_sent}<br>`;
    if(c.wm_cmds!==undefined){const w=c.wm_last,h=v=>'0x'+v.toString(16).toUpperCase().padStart(2,'0');
      ch+=`WM-Befehle empfangen: ${c.wm_cmds}<br>`;
      if(c.wm_cmds)ch+=`Letzter: Ziel ${h(w[0])}, Quelle ${h(w[1])}, Code ${h(w[2])}, Befehl ${h(w[3])}, Adresse im Befehl ${w[4]} (eigene ${c.wm_own}) &rarr; ${c.wm_hit?'<b>übernommen</b>':'nicht für dieses Modul'}<br>`;}
    if(c.fwd_down!==undefined){
      ch+=`Router A&rarr;B/C: ${c.fwd_down}, B/C&rarr;A: ${c.fwd_up}, verworfen: ${c.fwd_dropped}, CRC-Fehler B/C: ${c.down_crc}<br>`;
      if(c.dup_addr) ch+=`<b style="color:#c00">Doppelte Modul-Adresse in der Kette erkannt!</b><br>`;
    }
    $('crsf-diag-body').innerHTML=ch;
  } else {
    $('crsf-diag-body').innerHTML='Keine Daten';
  }

  // NEU v4.04: UART B/C
  if(d.ports){
    const p=d.ports;
    let ph2=`UART B: ${p.b}`+(p.has_c?` | UART C: ${p.c}`:'')+'<br>';
    if(p.c_dup) ph2+='<b style="color:#c00">UART C aus: gleiche Rolle wie UART B</b><br>';
    if(p.sport){
      p.sport.forEach((s,i)=>{
        ph2+=`LiPo ${i+1}`+(s.id?` (ID ${s.id})`:'')+': '+(s.online?`${s.cells}S, ${s.total.toFixed(2)} V, min. Zelle ${s.min.toFixed(2)} V`:'keine Antwort')+'<br>';
      });
      ph2+=`S.Port Polls: ${p.sport_polls}, Bytes: ${p.sport_bytes}, Frames: ${p.sport_frames}, CRC-Fehler: ${p.sport_crc}<br>`;
      // v5.15: weitere S.Port-Werte (GPS, Vario, FAS ...) und Bus-Scan, Zeilen aus rc_common.js
      rcSportBusRows(p.sport_bus).forEach(r=>{ph2+=`S.Port ${r[0]}: ${r[1]}<br>`;});
      const sr=rcSportScanRows(p.sport_scan);
      if(sr.length){ph2+='S.Port Bus-Scan:<br>';sr.forEach(r=>{ph2+=`&nbsp;&nbsp;${r[0]}: ${r[1]}<br>`;});}
    }
    [['leak','UART B'],['leak2','UART C']].forEach(([k,n])=>{if(!p[k])return;   // v5.08, v5.24: zwei Fuehler
      const l=p[k];
      ph2+=`Leckagesensor ${n}: <b style="color:${l.alarm?'#c00':'inherit'}">${l.state}</b>`+(l.mv>=0?`, ${l.mv} mV`:'')+`, nasse Messungen in Folge ${l.wet_count}, Alarme ${l.alarms}<br>`;
    });
    if(p.gps){
      const g=p.gps;
      ph2+=`GPS: ${g.fix?'Fix':'kein Fix'}, ${g.sats} Sat., ${g.kmh.toFixed(1)} km/h<br>`;
    }
    $('port-diag-body').innerHTML=ph2;
  }

  // MWprop
  let ph='';
  if(d.wm_prop){
    d.wm_prop.forEach((v,i)=>{ ph+=`Prop ${i+1}: ${v} (${Math.round(v/255*100)}%)<br>`; });
  }
  $('prop-body').innerHTML=ph||'Keine Daten';
}

// Init
fetchStatus();
showOutList();
</script>
</body>
</html>)HTML";

// ============================================================
//  JSON-Helfer
// ============================================================
static void sendJson(const String& json) {
    webServer.sendHeader("Cache-Control","no-cache");
    webServer.send(200, "application/json", json);
}
static void sendOk()  { sendJson("{\"ok\":true}"); }
static void send404() { webServer.send(404,"application/json","{\"error\":\"not found\"}"); }

// v4.05: JSON-Helfer aus RC_Common (webJsonEscape/-Int/-Bool/-String)

// ============================================================
//  RC-System-Name
// ============================================================
// v4.05: Rolle und Baudrate eines UARTs fuer den Debug-Tab, GPS mit "Auto"
static String portStateText(const UartPort& p) {
  String t = uartRoleName(p.activeRole);
  if (p.activeRole == UROLE_OFF) return t;
  if (p.activeRole == UROLE_GPS && gpsBaudAuto())
    return t + " Auto " + (gpsBaudLocked() ? String(gpsGetBaud()) : String("(sucht)"));
  return t + " " + String(p.baud);
}

static const char* rcName(int sys) {
    switch(sys) {
        case 0: return "FrSky SBUS";
        case 1: return "FlySky SBUS";
        case 2: return "ELRS SBUS";
        case 4: return "CRSF";
        case 5: return "CRSF + Funk (Zentrale)";   // v5.01
        case 6: return "CRSF aus Funk (Teilnehmer)";
        case 7: return "CRSF aus WM-Master";       // v5.19
        default: return "Unbekannt";
    }
}

// ============================================================
//  API: /api/status
// ============================================================
static void handleStatus() {
    String j = "{";
    // Firmware-Version dynamisch aus Version-Konstante (z.B. 140 -> "v1.40")
    j += "\"version\":\"v" + String(Version / 100) + "." + String(Version % 100 < 10 ? "0" : "") + String(Version % 100) + " " + String(boardName()) + "\",";   // v5.00: mit Platine
    j += "\"bus_ok\":" + String(BUS_OK ? "true" : "false") + ",";
    j += "\"rc_system\":" + String(RC_System_boot) + ",";
  j += "\"rc_system_name\":\"" + webJsonEscape(rcName(RC_System_boot)) + "\",";
        j += "\"rc_system_boot\":" + String(RC_System_boot) + ",";

    // Einkanal
    char hex[8]; snprintf(hex, sizeof(hex), "%02X", einkanal_Data);
    j += "\"einkanal_data_hex\":\"" + String(hex) + "\",";

    // Ausgänge
    j += "\"outputs\":[";
    for (int i = 0; i < 8; i++) {
        if (i) j += ",";
        j += "{";
        j += "\"name\":\"" + webJsonEscape(Ausgang_Name[i]) + "\",";
        j += "\"on\":"    + String(Ausgang[i] ? "true" : "false") + ",";
        j += "\"override\":" + String(g_manual_override[i] ? "true" : "false") + ",";
        j += "\"kanal\":" + String(Ausgang_Kanal[i]) + ",";
        j += "\"pwm\":"   + String(pwm_wert[i]) + ",";
        char mhex[6]; snprintf(mhex, sizeof(mhex), "0x%04X", mode[i]);
        j += "\"mode_hex\":\"" + String(mhex) + "\",";
        j += "\"mode\":" + String(mode[i]) + ",";
        // NEU V3.10: Konfig 2/3 pro Ausgang (optional, Prioritaet 1>2>3)
        j += "\"kanal2\":" + String(Ausgang_Kanal2[i]) + ",";
        j += "\"pwm2\":"   + String(pwm_wert2[i]) + ",";
        j += "\"mode2\":"  + String(mode2[i]) + ",";
        j += "\"kanal3\":" + String(Ausgang_Kanal3[i]) + ",";
        j += "\"pwm3\":"   + String(pwm_wert3[i]) + ",";
        j += "\"mode3\":"  + String(mode3[i]) + ",";
        // v5.12: Failsafe und Leck-Aktion
        j += "\"fs_mode\":" + String(fs_mode[i]) + ",";
        j += "\"fs_pwm\":"  + String(fs_pwm[i])  + ",";
        j += "\"lk_mode\":" + String(lk_mode[i]) + ",";
        j += "\"lk_pwm\":"  + String(lk_pwm[i]);
        j += "}";
    }
    j += "],";
    // v5.12: Leck-Aktion (Rolle Leck gewaehlt, Nachlauf, gerade aktiv)
    j += "\"leak_role\":" + String(leakRoleSelected() ? "true" : "false") + ",";
    j += "\"leak_run\":"  + String(g_leak_run) + ",";
    j += "\"leak_act\":"  + String(leakActionActive(millis()) ? "true" : "false") + ",";

    // Rohkanäle (erste 8)
    j += "\"channels\":[";
    for (int i = 0; i < 8; i++) { if(i)j+=","; j+=channel_output[i]; }
    j += "],";

    // MWprop-Werte (NEU v0.14)
    j += "\"wm_prop\":[";
    for (int i = 0; i < 8; i++) { if(i)j+=","; j+=wm_prop_value[i]; }
    j += "],";

    // CRSF-Diagnose-Zaehler (NEU v2.00) - bei SBUS bleiben sie auf 0
    j += "\"crsf_diag\":{";
    j += "\"raw_bytes\":"    + String(crsf.getRawBytesRx())  + ",";
    j += "\"valid_frames\":" + String(crsf.getValidFrames()) + ",";
    j += "\"crc_errors\":"   + String(crsf.getCrcErrors())   + ",";
    j += "\"device_pings\":" + String(crsf.getDevicePings()) + ",";
    j += "\"param_reads\":"  + String(crsf.getParamReads())  + ",";
    j += "\"param_writes\":" + String(crsf.getParamWrites()) + ",";
    j += "\"devinfo_sent\":" + String(g_devInfoSent) + ",";   // v5.02
    {   // v5.04: letztes WM-/CRSF-Kommando
        char wb[96];
        snprintf(wb, sizeof(wb), "\"wm_cmds\":%lu,\"wm_hit\":%s,\"wm_own\":%d,\"wm_last\":[%u,%u,%u,%u,%u,%u,%u,%u],",
                 (unsigned long)g_wmCmdCount, g_wmLastHit ? "true" : "false", modul_adress,
                 g_wmLast[0], g_wmLast[1], g_wmLast[2], g_wmLast[3], g_wmLast[4], g_wmLast[5], g_wmLast[6], g_wmLast[7]);
        j += wb;
    }
    // v4.01: Router-Zaehler
    j += "\"fwd_down\":"    + String(crsf.getFwdDown())    + ",";
    j += "\"fwd_up\":"      + String(crsf.getFwdUp())      + ",";
    j += "\"fwd_dropped\":" + String(crsf.getFwdDropped()) + ",";
    j += "\"down_crc\":"    + String(crsf.getDownCrcErrors()) + ",";
    j += "\"dup_addr\":"    + String(crsf.isDuplicateAddress() ? "true" : "false");
    j += "},";
    // NEU v4.04: UART B/C (Stand beim Booten) + S.Port/GPS-Daten
    j += "\"ports\":{";
    j += "\"b\":\"" + portStateText(g_ports[0]) + "\",";
    j += "\"c\":\"" + portStateText(g_ports[1]) + "\",";
#if defined(UART_C_SERIAL)
    j += "\"has_c\":true,";
#else
    j += "\"has_c\":false,";
#endif
    j += "\"c_dup\":" + String(g_ports[1].duplicate ? "true" : "false");
    if (sportLipoIsActive()) {
        j += ",\"sport\":[";
        // v5.15: Pack 1/2 immer, Pack 3-6 nur wenn ein weiterer FLVSS erkannt wurde
        for (int i = 0; i < SPORT_NUM_SENSORS; i++) {
            if (i >= 2 && !sportPackPoll(i)) continue;
            if (i) j += ",";
            j += "{\"id\":" + String(sportPollToIndex(sportPackPoll(i)) + 1);
            j += ",\"online\":" + String(lipoSensor[i].online ? "true" : "false");
            j += ",\"cells\":" + String(lipoSensor[i].cellCount);
            j += ",\"total\":" + String(lipoSensor[i].totalVoltage, 2);
            j += ",\"min\":"   + String(lipoSensor[i].minCell, 2) + "}";
        }
        j += "],\"sport_polls\":" + String(sportGetPollsSent());
        j += ",\"sport_bytes\":"  + String(sportGetRawBytesRx());
        j += ",\"sport_frames\":" + String(sportGetValidFrames());
        j += ",\"sport_crc\":"    + String(sportGetCrcErrors());
        j += ",\"sport_bus\":"    + sportBusJson();    // v5.15: S.Port komplett (RC_Common 1.9.x)
        j += ",\"sport_scan\":"   + sportScanJson();
    }
    if (leakIsActive(0)) j += "," + leakStatusJson(0);   // v5.08: Leckagesensor UART B (RC_Common)
    if (leakIsActive(1)) j += "," + leakStatusJson(1);   // v5.24: Leckagesensor UART C
    if (gpsIsActive()) {
        j += ",\"gps\":{\"fix\":" + String(gpsHasFix() ? "true" : "false");
        j += ",\"sats\":" + String(gpsGetSatellites());
        j += ",\"kmh\":"  + String(gpsGetSpeedKmh(), 1) + "}";
    }
    j += "},";
    j += "\"wifi_ap_active\":" + String(webui_isApActive() ? "true" : "false") + ",";
    j += "\"funk\":" + funk.summaryJson();   // v5.01: Funk (null ohne Funk)

    j += "}";
    sendJson(j);
}

// ============================================================
//  API: /api/config (GET + POST)
// ============================================================
static void handleConfig() {
    if (webServer.method() == HTTP_GET) {
        String j = "{";
        j += "\"rc_system\":"     + String(RC_System)      + ",";
        j += "\"crsf_channel\":"  + String(CRSF_Channel)   + ",";
        j += "\"einkanal_mode\":" + String(einkanal_mode)  + ",";
        j += "\"modul_adress\":"  + String(modul_adress)   + ",";
        j += "\"ek_gadr0\":"    + String(EK_Gruppen_Adresse[0])   + ",";  // NEU V3.00
        j += "\"ek_gadr1\":"    + String(EK_Gruppen_Adresse[1])   + ",";  // NEU V3.00
        j += "\"sbus_gch0\":"   + String(SBUS_Gruppen_Channel[0]) + ",";  // NEU V3.00
        j += "\"sbus_gch1\":"   + String(SBUS_Gruppen_Channel[1]) + ",";  // NEU V3.00
        j += "\"sbus_gmode0\":" + String(SBUS_Gruppen_Mode[0])    + ",";  // NEU V3.00
        j += "\"sbus_gmode1\":" + String(SBUS_Gruppen_Mode[1])    + ",";  // NEU V3.00
      j += "\"dnam\":\""        + webJsonEscape(g_device_name)  + "\",";
      j += "\"ssid\":\""        + webJsonEscape(g_wifi_ssid)    + "\",";
      j += "\"pass\":\""        + webJsonEscape(g_wifi_pass)    + "\",";
      j += "\"ip\":\""          + webJsonEscape(g_wifi_ip)      + "\",";
        j += "\"wifi_auto\":"      + String(g_wifi_auto ? "true" : "false") + ",";
        j += "\"wifi_auto_timeout\":" + String(g_wifi_auto_timeout) + ",";
        j += "\"wifi_always_on\":" + String(g_wifi_always_on ? "true" : "false") + ",";
        // NEU v4.04: Rollen UART B/C
        j += "\"port_roles\":\"" + String(uartRoleOptions()) + "\",";
        j += "\"portb_role\":" + String(g_port_role[0]) + ",";
        j += "\"portc_role\":" + String(g_port_role[1]) + ",";
        j += "\"portb_baud\":" + String(g_port_baud[0]) + ",";   // v4.05
        j += "\"portc_baud\":" + String(g_port_baud[1]) + ",";
        j += "\"sport_poll0\":" + String(g_sport_poll[0]) + ",";   // v5.06
        j += "\"sport_poll1\":" + String(g_sport_poll[1]) + ",";
        j += "\"sport_src\":" + String(g_sport_src) + ",";
        j += leakConfigJson(g_leak[0], 0) + ",";   // v5.08: Leckagesensor UART B (RC_Common)
        j += leakConfigJson(g_leak[1], 1) + ",";   // v5.24: Leckagesensor UART C
        j += "\"leak_run\":" + String(g_leak_run) + ",";   // v5.12: Nachlauf der Leck-Aktion
#if defined(UART_C_SERIAL)
        j += "\"has_portc\":true,";
#else
        j += "\"has_portc\":false,";
#endif
        j += "\"portc_dup\":" + String(g_ports[1].duplicate ? "true" : "false") + ",";
#if defined(UART_B_SERIAL)
        j += "\"has_portb\":true,";
#else
        j += "\"has_portb\":false,";
#endif
        // NEU v5.00: Platine (board = gespeicherte Wahl, board_info = aktiv seit Start)
        j += "\"board\":" + String(g_board) + ",";
        j += "\"board_select\":" + String(BOARD_SELECTABLE ? "true" : "false") + ",";
        j += "\"board_info\":{\"name\":\"" + String(boardName()) + "\",\"chip\":\"" BOARD_CHIP "\",";
        j += "\"rx\":" + String(UART_A_RX) + ",\"tx\":" + String(UART_A_TX) + ",\"out\":[";
        for (int i = 0; i < 8; i++) { if (i) j += ","; j += String(OutPin[i]); }
#if defined(WIFI_BOOT_PIN)
        // v5.27: GPIO13-Jumper nur auf RC-Modellbauer D1
        j += "],\"led\":\"" BOARD_LED_TEXT "\",\"wifi\":\"" + String(wifiJumperUsed()
             ? "Jumper GPIO 13 auf GND (beim Start oder im Betrieb), Dauerhaft an oder Auto-WLAN"
             : "Dauerhaft an oder Auto-WLAN") + "\"},";
#else
        j += "],\"led\":\"" BOARD_LED_TEXT "\",\"wifi\":\"" BOARD_WIFI_TEXT "\"},";
#endif
        // v5.01: Funk (wirkt nach Neustart)
        j += "\"funk_id\":" + String(g_funk.id) + ",\"funk_ch\":" + String(g_funk.ch);
        j += ",\"funk_pwr\":" + String(g_funk.pwr) + ",\"funk_rate\":" + String(g_funk.rateMs);
        j += ",\"funk_back\":" + String(g_funk.back ? "true" : "false");
        { char u[18]; funkUidText(g_funk, u, RC_System == 7); j += ",\"funk_uid\":\"" + String(u) + "\""; }   // v5.19
        j += "}";
        sendJson(j);
        return;
    }
    // POST
    if (!webServer.hasArg("plain")) { send404(); return; }
    String body = webServer.arg("plain");
    bool changed = false;

    int v = 0;
    // NEU v5.00: Platine (nur klassischer ESP32), wirkt nach Neustart
    if (webJsonInt(body, "board", v) && v >= 0 && v < BOARD_VARIANT_COUNT && v != g_board) {
      g_board = (uint8_t)v; changed = true;
    }
    if (webJsonInt(body, "rc_system", v)) {
      v = constrain(v, 0, 7);   // v5.01: 5 = Funk-Zentrale, 6 = Funk-Teilnehmer, v5.19: 7 = WM-Master
      if (v == 3) v = 0;        // v5.21: HoTT entfernt
      if (v != RC_System) { RC_System = v; changed = true; }
    }
    // v5.01: Funk-Einstellungen (wirken nach Neustart)
    {
      FunkConfig fc = g_funk;
      bool fb = fc.back;
      if (webJsonInt(body, "funk_id", v))   fc.id     = (uint8_t)constrain(v, 1, 255);
      if (webJsonInt(body, "funk_ch", v))   fc.ch     = (uint8_t)constrain(v, 1, 13);
      if (webJsonInt(body, "funk_pwr", v))  fc.pwr    = (uint8_t)constrain(v, 2, 20);
      if (webJsonInt(body, "funk_rate", v)) fc.rateMs = (uint8_t)constrain(v, 0, 50);
      if (webJsonBool(body, "funk_back", fb)) fc.back = fb;
      funkConfigClamp(fc);
      String phrase;   // v5.19: Bindephrase -> UID (wie ELRS), die Phrase selbst wird nicht gespeichert
      if (webJsonString(body, "funk_phrase", phrase) && phrase.length()) {
        uint8_t u[6];
        wmUidFromPhrase(phrase.c_str(), u);
        funkSetPhraseUid(fc, RC_System == 7, u);   // RC_Common 1.12.2: WM-Phrase getrennt von der eigenen
      }
      bool clr;   // v5.20: Bindephrase loeschen -> wieder Kennung (Zentrale/Teilnehmer)
      if (webJsonBool(body, "funk_phrase_clear", clr) && clr) funkSetPhraseUid(fc, RC_System == 7, nullptr);
      if (fc.id != g_funk.id || fc.ch != g_funk.ch || fc.pwr != g_funk.pwr ||
          fc.rateMs != g_funk.rateMs || fc.back != g_funk.back ||
          fc.uidSet != g_funk.uidSet || memcmp(fc.uid, g_funk.uid, 6) ||
          fc.ownUidSet != g_funk.ownUidSet || memcmp(fc.ownUid, g_funk.ownUid, 6)) { g_funk = fc; changed = true; }
    }
    if (webJsonInt(body, "crsf_channel", v)) {
      if ((v >= 0 && v <= 15) || v == 999) {
        if (v != CRSF_Channel) { CRSF_Channel = v; changed = true; }
      }
    }
    if (webJsonInt(body, "einkanal_mode", v)) {
      bool valid = (v == 0 || v == 999 || (v >= 10 && v <= 13));
      if (valid && v != einkanal_mode) { einkanal_mode = v; changed = true; }
    }
    if (webJsonInt(body, "modul_adress", v)) {
      v = constrain(v, 0, 20);
      if (v != modul_adress) { modul_adress = v; applyModulAddress(); changed = true; }   // v5.02: sofort
    }
    // NEU V3.00: MKan-Gruppen (CRSF-Adresse bzw. SBUS-Kanal/-Modus je Gruppe)
    if (webJsonInt(body, "ek_gadr0", v)) {
      v = (v == 255) ? 255 : constrain(v, 0, 20);
      if (v != EK_Gruppen_Adresse[0]) { EK_Gruppen_Adresse[0] = v; changed = true; }
    }
    if (webJsonInt(body, "ek_gadr1", v)) {
      v = (v == 255) ? 255 : constrain(v, 0, 20);
      if (v != EK_Gruppen_Adresse[1]) { EK_Gruppen_Adresse[1] = v; changed = true; }
    }
    if (webJsonInt(body, "sbus_gch0", v)) {
      v = (v == 999) ? 999 : constrain(v, 0, 15);
      if (v != SBUS_Gruppen_Channel[0]) { SBUS_Gruppen_Channel[0] = v; changed = true; }
    }
    if (webJsonInt(body, "sbus_gch1", v)) {
      v = (v == 999) ? 999 : constrain(v, 0, 15);
      if (v != SBUS_Gruppen_Channel[1]) { SBUS_Gruppen_Channel[1] = v; changed = true; }
    }
    if (webJsonInt(body, "sbus_gmode0", v)) {
      bool valid = (v == 0 || (v >= 10 && v <= 13));
      if (valid && v != SBUS_Gruppen_Mode[0]) { SBUS_Gruppen_Mode[0] = v; changed = true; }
    }
    if (webJsonInt(body, "sbus_gmode1", v)) {
      bool valid = (v == 0 || (v >= 10 && v <= 13));
      if (valid && v != SBUS_Gruppen_Mode[1]) { SBUS_Gruppen_Mode[1] = v; changed = true; }
    }

    // NEU v2.00: WLAN-Auto-Failsafe
    bool bv = false;
    if (webJsonBool(body, "wifi_auto", bv)) {
      if (bv != g_wifi_auto) { g_wifi_auto = bv; changed = true; }
    }
    if (webJsonInt(body, "wifi_auto_timeout", v)) {
      v = constrain(v, 5, 240);
      if ((uint16_t)v != g_wifi_auto_timeout) { g_wifi_auto_timeout = (uint16_t)v; changed = true; }
    }
    // NEU v2.02: WLAN dauerhaft an
    if (webJsonBool(body, "wifi_always_on", bv)) {
      if (bv != g_wifi_always_on) { g_wifi_always_on = bv; changed = true; }
    }
    // NEU v4.04: Rollen UART B/C, v4.05: Baudrate je UART (wirken nach Neustart)
    const char* roleKey[2] = {"portb_role", "portc_role"};
    const char* baudKey[2] = {"portb_baud", "portc_baud"};
    for (uint8_t i = 0; i < 2; i++) {
      if (webJsonInt(body, roleKey[i], v) && v >= 0 && v < UROLE_COUNT && v != g_port_role[i]) {
        setPortRole(i, (uint8_t)v); changed = true;
      }
      if (webJsonInt(body, baudKey[i], v) && v > 0 && uartBaudValid((uint32_t)v) && (uint32_t)v != g_port_baud[i]) {
        g_port_baud[i] = (uint32_t)v; changed = true;
      }
    }

    // v5.06: S.Port Poll-Bytes und Zellen-Quelle (wirken sofort)
    const char* spKey[2] = {"sport_poll0", "sport_poll1"};
    for (uint8_t i = 0; i < 2; i++) {
      if (webJsonInt(body, spKey[i], v) && v >= 0 && v <= 255 && sportPollToIndex((uint8_t)v) < SPORT_ID_COUNT
          && (uint8_t)v != g_sport_poll[i]) { g_sport_poll[i] = (uint8_t)v; changed = true; }
    }
    if (webJsonInt(body, "sport_src", v) && v >= 0 && v < SPORT_SRC_COUNT && (uint8_t)v != g_sport_src) {
      g_sport_src = (uint8_t)v; changed = true;
    }
    // v5.08: Leckagesensor (wirkt sofort), leak_test = 10 s Test-Alarm
    if (leakConfigApply(body, g_leak[0], 0)) changed = true;
    if (leakConfigApply(body, g_leak[1], 1)) changed = true;   // v5.24: UART C (leak2_*)
    // v5.12: Nachlauf der Leck-Aktion in s
    if (webJsonInt(body, "leak_run", v) && v >= 0 && v <= 250 && (uint8_t)v != g_leak_run) {
      g_leak_run = (uint8_t)v; changed = true;
    }

    String s;
    if (webJsonString(body, "dnam", s)) {
      s = s.substring(0, sizeof(g_device_name) - 1);
      if (strncmp(g_device_name, s.c_str(), sizeof(g_device_name) - 1) != 0) {
        strncpy(g_device_name, s.c_str(), sizeof(g_device_name) - 1);
        g_device_name[sizeof(g_device_name) - 1] = '\0';
        changed = true;
      }
    }
    if (webJsonString(body, "ssid", s)) {
      s = s.substring(0, sizeof(g_wifi_ssid) - 1);
      if (strncmp(g_wifi_ssid, s.c_str(), sizeof(g_wifi_ssid) - 1) != 0) {
        strncpy(g_wifi_ssid, s.c_str(), sizeof(g_wifi_ssid) - 1);
        g_wifi_ssid[sizeof(g_wifi_ssid) - 1] = '\0';
        changed = true;
      }
    }
    if (webJsonString(body, "pass", s)) {
      s = s.substring(0, sizeof(g_wifi_pass) - 1);
      if (strncmp(g_wifi_pass, s.c_str(), sizeof(g_wifi_pass) - 1) != 0) {
        strncpy(g_wifi_pass, s.c_str(), sizeof(g_wifi_pass) - 1);
        g_wifi_pass[sizeof(g_wifi_pass) - 1] = '\0';
        changed = true;
      }
    }
    if (webJsonString(body, "ip", s)) {
      IPAddress ip;
      if (ip.fromString(s)) {
        s = s.substring(0, sizeof(g_wifi_ip) - 1);
        if (strncmp(g_wifi_ip, s.c_str(), sizeof(g_wifi_ip) - 1) != 0) {
          strncpy(g_wifi_ip, s.c_str(), sizeof(g_wifi_ip) - 1);
          g_wifi_ip[sizeof(g_wifi_ip) - 1] = '\0';
          changed = true;
        }
      }
    }

    if (changed) nvsSave();
    sendOk();
}

// ============================================================
//  API: /api/switch
// ============================================================
static void handleSwitch() {
    if (webServer.method() != HTTP_POST) { send404(); return; }
    if (!webServer.hasArg("plain")) { send404(); return; }
    String body = webServer.arg("plain");

    // ch
    int ch = -1;
    webJsonInt(body, "ch", ch);
    if (ch < 0 || ch > 7) { send404(); return; }

    // release
    bool release = false;
    if (webJsonBool(body, "release", release) && release) {
        g_manual_override[ch] = false;
        sendOk(); return;
    }

    // on/off
    bool on = false;
    if (!webJsonBool(body, "on", on)) { send404(); return; }
    g_manual_override[ch] = true;
    g_manual_state[ch]    = on;
    sendOk();
}

// ============================================================
//  API: /api/output
// ============================================================
static void handleOutput() {
    if (webServer.method() != HTTP_POST) { send404(); return; }
    if (!webServer.hasArg("plain")) { send404(); return; }
    String body = webServer.arg("plain");
    int ch = -1;
    webJsonInt(body, "ch", ch);
    if (ch < 0 || ch > 7) { send404(); return; }
    bool changed = false;
    int val = 0;
    if (webJsonInt(body, "kanal", val)) {
      if (val >= 0 && val <= 95 && val != Ausgang_Kanal[ch]) {  // NEU V3.00: MKan bis 95
        Ausgang_Kanal[ch] = val;
        changed = true;
      }
    }
    int pwm_old = pwm_wert[ch];
    if (webJsonInt(body, "pwm", val)) {
      bool validPwm = (val >= 0 && val <= 255) || (val >= 300 && val <= 315) || (val >= 400 && val <= 407);   // v5.28: MWprop 400-407
      if (validPwm && val != pwm_wert[ch]) {
        pwm_wert[ch] = val;
        changed = true;
      }
    }
    // MWprop aktiviert -> Ausgang automatisch einschalten
    if (isMwProp(pwm_wert[ch]) && !isMwProp(pwm_old)) {
        einkanal_Data |= (1 << ch);
    }
    if (webJsonInt(body, "mode", val)) {
      val = constrain(val, 0, 0xFFFF);
      if (val != mode[ch]) {
        mode[ch] = val;
        changed = true;
      }
    }

    // NEU V3.10: Konfig 2 pro Ausgang (optional - 255 = "nicht verwendet")
    if (webJsonInt(body, "kanal2", val)) {
      if ((val == 255 || (val >= 0 && val <= 95)) && val != Ausgang_Kanal2[ch]) {
        Ausgang_Kanal2[ch] = val;
        changed = true;
      }
    }
    if (webJsonInt(body, "pwm2", val)) {
      bool validPwm = (val >= 0 && val <= 255) || (val >= 300 && val <= 315) || (val >= 400 && val <= 407);   // v5.28: MWprop 400-407
      if (validPwm && val != pwm_wert2[ch]) {
        pwm_wert2[ch] = val;
        changed = true;
      }
    }
    if (webJsonInt(body, "mode2", val)) {
      val = constrain(val, 0, 0xFFFF);
      if (val != mode2[ch]) {
        mode2[ch] = val;
        changed = true;
      }
    }

    // NEU V3.10: Konfig 3 pro Ausgang (optional - 255 = "nicht verwendet")
    if (webJsonInt(body, "kanal3", val)) {
      if ((val == 255 || (val >= 0 && val <= 95)) && val != Ausgang_Kanal3[ch]) {
        Ausgang_Kanal3[ch] = val;
        changed = true;
      }
    }
    if (webJsonInt(body, "pwm3", val)) {
      bool validPwm = (val >= 0 && val <= 255) || (val >= 300 && val <= 315) || (val >= 400 && val <= 407);   // v5.28: MWprop 400-407
      if (validPwm && val != pwm_wert3[ch]) {
        pwm_wert3[ch] = val;
        changed = true;
      }
    }
    if (webJsonInt(body, "mode3", val)) {
      val = constrain(val, 0, 0xFFFF);
      if (val != mode3[ch]) {
        mode3[ch] = val;
        changed = true;
      }
    }

    // v5.12: Failsafe und Leck-Aktion
    if (webJsonInt(body, "fs_mode", val) && val >= 0 && val < FS_MODE_COUNT && val != fs_mode[ch]) {
      fs_mode[ch] = (uint8_t)val; changed = true;
    }
    if (webJsonInt(body, "fs_pwm", val) && val >= 0 && val <= 255 && val != fs_pwm[ch]) {
      fs_pwm[ch] = (uint8_t)val; changed = true;
    }
    if (webJsonInt(body, "lk_mode", val) && val >= 0 && val < LK_MODE_COUNT && val != lk_mode[ch]) {
      lk_mode[ch] = (uint8_t)val; changed = true;
    }
    if (webJsonInt(body, "lk_pwm", val) && val >= 0 && val <= 255 && val != lk_pwm[ch]) {
      lk_pwm[ch] = (uint8_t)val; changed = true;
    }

    String nm;
    if (webJsonString(body, "name", nm)) {
      nm = nm.substring(0, 16);
      if (strncmp(Ausgang_Name[ch], nm.c_str(), 16) != 0) {
        strncpy(Ausgang_Name[ch], nm.c_str(), 16);
        Ausgang_Name[ch][16] = '\0';
        changed = true;
      }
    }
    if (changed) nvsSave();
    sendOk();
}

// ============================================================
//  API: /api/restart
// ============================================================
// v5.27: RC_Common rc_restart.h - Antwort geht hinaus, 500 ms spaeter
// speichert rcRestartLoop() und startet neu (WLAN-AP bleibt an, wenn er an war)
static void handleRestart() {
    sendOk();
    rcRestartRequest();
}

// ============================================================
//  API: /api/save  (NEU v2.00)
// ============================================================
// Schreibt die Konfiguration sofort auf Flash, OHNE neu zu starten - anders
// als /api/restart. Wird vom Config-Import gebraucht, der mehrere /api/
// config- und /api/output-Aufrufe hintereinander macht und erst am Ende
// einmal sichern will (statt bei jedem einzelnen Schritt neu zu starten).
static void handleSave() {
    storageSave();
    sendOk();
}

// ============================================================
//  API: /api/wifi  (NEU v2.00)
// ============================================================
// Manueller WLAN-Schalter: wirkt SOFORT ueber webui_enableAP()/
// webui_disableAP(), absichtlich OHNE nvsSave() - wie der bisherige "Test"-
// Schalter fuer Ausgaenge ist das nur ein Laufzeit-Zustand, kein Teil der
// gespeicherten Konfiguration. Fuer dauerhaftes Verhalten siehe wifi_auto/
// wifi_auto_timeout in /api/config.
static void handleWifi() {
    if (webServer.method() != HTTP_POST) { send404(); return; }
    if (!webServer.hasArg("plain")) { send404(); return; }
    String body = webServer.arg("plain");
    bool enable = false;
    if (!webJsonBool(body, "enable", enable)) { send404(); return; }
    if (enable) webui_enableAP(); else webui_disableAP();
    sendOk();
}

// ============================================================
//  webui_init / webui_handle
// ============================================================
// AP-Start/-Stop als eigene Funktionen (NEU v2.00, uebernommen aus dem
// Soundmodul-Projekt) - vorher direkt in webui_init() und damit nur beim
// Booten (GPIO13 == LOW) moeglich. Jetzt auch zur Laufzeit aufrufbar: manuell
// per /api/wifi oder automatisch per wifiFailsafeCheck() in der .ino.
static bool g_apActive = false;

bool webui_isApActive() { return g_apActive; }

void webui_enableAP() {
    if (g_apActive) return;
    IPAddress apIP, gw, subnet(255,255,255,0);
    if (!apIP.fromString(g_wifi_ip)) apIP.fromString("192.168.1.1");
    gw = apIP;
    WiFi.softAPConfig(apIP, gw, subnet);
    // v5.01: mit Funk auf dessen Kanal (ein Funkteil fuer beides)
    WiFi.softAP(g_wifi_ssid, g_wifi_pass, funk.active() ? funk.channel() : 1);
    funk.wifiChanged();
    rcApDhcpOhneRouter();   // RC_Common 1.10.2: Windows trennt sonst nach einigen Minuten
    g_apActive = true;
    Serial.printf("AP gestartet (Heap frei: %u Bytes), IP: %s\n",
                  (unsigned)ESP.getFreeHeap(), WiFi.softAPIP().toString().c_str());
}

void webui_disableAP() {
    if (!g_apActive) return;
    WiFi.softAPdisconnect(true);   // mit Funk bleibt die STA-Seite (ESP-NOW) an
    funk.wifiChanged();
    g_apActive = false;
    Serial.println("AP gestoppt.");
}

void webui_init() {
    // FIX v2.00: WiFi-Treiber (LWIP/Netif) MUSS initialisiert sein, bevor
    // webServer.begin() unten laeuft - sonst existieren dessen interne
    // FreeRTOS-Queues noch nicht und es kommt beim Anlegen des Server-Sockets
    // zum Absturz ("assert failed: xQueueSemaphoreTake").
    // v5.23: Treiber nur noch im STA-Modus starten (ohne Anmelden, sendet
    // nichts). Vorher WiFi.mode(WIFI_AP): das startete den Access Point mit dem
    // im ESP32 gespeicherten Zugang sofort sichtbar, auch bei "Dauerhaft an"
    // = aus. Den AP schaltet jetzt wirklich nur webui_enableAP() ein
    // (softAP() fuegt AP zu STA hinzu, softAPdisconnect(true) nimmt ihn wieder
    // weg). Mit Funk laeuft STA ohnehin schon (ESP-NOW, funk.begin()).
    WiFi.setSleep(false);
    WiFi.mode(WIFI_STA);

    // NEU v2.02: WLAN dauerhaft an (g_wifi_always_on) uebersteuert den
    // GPIO13-Bootpin vollstaendig - siehe Kommentar bei g_wifi_always_on
    // in der .ino. Default AN, siehe Migrations-Default in nvsLoad().
    // v4.00: WifiPin (GPIO13) entfaellt auf den C3/S3-Platinen.
    // v4.01: Umschalten zur Laufzeit per BOOT-Taster (bootButtonCheck() in der .ino).
    // v5.00: Basis/TXRX wieder mit GPIO13 (WIFI_BOOT_PIN, beim Start auf GND = AP an).
    // v5.27: nach einem gewollten Neustart mit eingeschaltetem AP (Web, Lua,
    // Update) sofort wieder an (RC_Common rc_restart.h)
    if (g_wifi_always_on || rcRestartKeepAp()) {
        webui_enableAP();
    }
#if defined(WIFI_BOOT_PIN)
    else if (wifiJumperOn()) {   // v5.27: nur RC-Modellbauer D1
        webui_enableAP();
    }
#endif
    webServer.on("/",            HTTP_GET,  []{ rcSendPage(webServer,"text/html",WEBUI_HTML_GZ,WEBUI_HTML_GZ_LEN,true); });   // RC_Common 1.10.2: 3 s Zeitlimit, v5.24: gzip
    webServer.on("/api/status",  HTTP_GET,  handleStatus);
    webServer.on("/api/config",  HTTP_GET,  handleConfig);
    webServer.on("/api/config",  HTTP_POST, handleConfig);
    webServer.on("/api/switch",  HTTP_POST, handleSwitch);
    webServer.on("/api/output",  HTTP_POST, handleOutput);
    webServer.on("/api/restart", HTTP_POST, handleRestart);
    webServer.on("/api/save",    HTTP_POST, handleSave);
    webServer.on("/api/wifi",    HTTP_POST, handleWifi);
    // v4.05: /api/otaupdate, /rc_common.js, /api/uartroles aus RC_Common
    webCommonRegister(webServer, storageSave);
    // v4.06: Einstellungs-Backups im Flash (/api/backup/*, RC_Common)
    cfgBackupRegister(webServer);
    // v5.01: /api/funk, /api/funk/reset (RC_Common funk_link)
    funk.registerWeb(webServer);
    // v5.07: /api/factory, /api/factory/reset, /api/factory/undo (RC_Common)
    rcFactoryRegister(webServer);
    // WebServer.begin() bewusst unabhaengig vom AP-Status: der Server lauscht
    // so schon, sobald der AP spaeter per Auto-Failsafe/manuell aktiviert wird
    // (kein erneutes .begin() noetig).
    webServer.begin();
    Serial.println("WebServer gestartet.");
}

void webui_handle() {
    webServer.handleClient();
}
