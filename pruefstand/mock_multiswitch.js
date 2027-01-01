// Simuliertes RC-Multiswitch-Modul (Firmware RC_Multiswitch, C3/S3/ESP32).
// Antworten wie webui.h; Pins, Namen und Vorgaben kommen aus dem Code
// (config.json "export"). Gleiche Datei in RC-Multiswitch-ESP32-C3/-S3 und
// ESP32-Multiswitch-Basis_Ziege-One.
PST.register('mock_multiswitch', function (variant, ctx) {
  var K = ctx.variant.consts || {};
  var chip = variant === 'v2' ? 'esp32' : variant;   // 's3' | 'c3' | 'esp32' | 'v2' (MultiSwitch_ESP32 V2)
  var RC_NAMES = ['FrSky', 'FlySky', 'ELRS SBUS', '(frei)', 'ELRS CRSF', 'CRSF + Funk', 'CRSF aus Funk', 'CRSF aus WM-Master'];
  var names = (K.Ausgang_Name || []).slice();
  for (var n = names.length; n < 8; n++) names.push('Ausgang ' + (n + 1));
  function fresh() {
    return {
      rc_system: 4, crsf_channel: 999, einkanal_mode: 0, modul_adress: 0,
      ek_gadr0: 255, ek_gadr1: 255, sbus_gch0: 999, sbus_gch1: 999, sbus_gmode0: 0, sbus_gmode1: 0,
      dnam: 'MultiSwitch', ssid: 'MultiSwitch', pass: '123456789', ip: '192.168.4.1',
      wifi_auto: false, wifi_auto_timeout: 60, wifi_always_on: true,
      portb_role: 1, portc_role: 1, portb_baud: 420000, portc_baud: 420000,
      board: 0, funk_id: 1, funk_ch: 1, funk_pwr: 20, funk_rate: 10, funk_back: true, funk_uid: '',
      led_rgb: true,
      sport_poll0: 0xA1, sport_poll1: 0x22, sport_src: 0,   // v5.06
      leak_mode: 0, leak_sec: 3, leak_tid: 5, leak_thr: 4,   // v5.08/v5.10
      leak2_mode: 0, leak2_sec: 3, leak2_tid: 6, leak2_thr: 4,   // v5.24: UART C
      leak_run: 30,   // v5.12: Nachlauf der Leck-Aktion
      out: names.map(function (nm, i) {
        return { name: nm, kanal: (K.Ausgang_Kanal || [])[i] != null ? K.Ausgang_Kanal[i] : i, pwm: 255, mode: 0,
          kanal2: 255, pwm2: 255, mode2: 0, kanal3: 255, pwm3: 255, mode3: 0, on: false, override: false, manual: false,
          fs_mode: 0, fs_pwm: 255, lk_mode: 0, lk_pwm: 255 };   // v5.12
      })
    };
  }
  var c = fresh();
  // Werkseinstellung (RC_Common factory_reset), die Platine bleibt
  var fdef = {
    save: function () { return JSON.parse(JSON.stringify(c)); },
    load: function (x) { c = x; },
    reset: function () { var keep = c.board; c = fresh(); if (sample) Object.keys(c).forEach(function (k) { if (k !== 'out' && sample[k] != null && typeof sample[k] === typeof c[k]) c[k] = sample[k]; }); c.board = keep; }
  };
  // Leckagesensor (RC_Common 1.8.0)
  // v5.24: je UART ein Fuehler, UART B = leak_*, UART C = leak2_* (nur UART C hat ADC)
  function leakSel() { return hasB && (c.portb_role === 5 || (hasC && c.portc_role === 5)); }
  var leak = PST.leak({ slots: [
    { cfg: c, selected: function () { return hasB && c.portb_role === 5; }, active: function () { return !!boot.leakB; }, adc: function () { return false; } },
    { cfg: c, selected: function () { return hasC && c.portc_role === 5; }, active: function () { return !!boot.leakC; }, adc: function () { return true; } }] });
  var factory = PST.factory({ ap: 'MultiSwitch', sounds: false, save: fdef.save, load: fdef.load, reset: fdef.reset });
  // Startwerte aus dem Code, wenn build.py handleConfig() ausgewertet hat
  var sample = ctx.variant.api && ctx.variant.api['GET /api/config'];
  if (sample) Object.keys(c).forEach(function (k) { if (k !== 'out' && sample[k] != null && typeof sample[k] === typeof c[k]) c[k] = sample[k]; });
  var boot = { rc: c.rc_system, board: c.board };
  var ekData = 0, apActive = true, outSel = 0;
  var hasB = !!K.UART_B_RX || chip !== 'esp32', hasC = chip === 's3';
  function boardName() { if (variant === 'v2') return 'V2'; return chip === 'esp32' ? (K.BOARD_VARIANT_NAMES || ['Basis', 'TXRX'])[boot.board] : (chip === 's3' ? 'S3' : 'C3'); }
  function pins() {
    var p = K.BOARD_OUT_PINS || K.OutPin || [];
    return Array.isArray(p[0]) ? p[boot.board] : p;
  }
  function verText() { return 'v' + ctx.variant.version + (variant === 'v2' ? '' : ' ' + boardName()); }
  var common = PST.common({
    name: function () { return c.dnam; }, addr: function () { return c.modul_adress; },
    funkRole: function () { return boot.rc === 5 ? 'Zentrale' : (boot.rc === 6 ? 'Teilnehmer' : (boot.rc === 7 ? 'WM-Teilnehmer' : null)); },
    funkUid: function () { return c.funk_uid; },   // v5.19
    funkCfg: function () { return { id: c.funk_id, ch: c.funk_ch, pwr: c.funk_pwr, rate: c.funk_rate, back: c.funk_back }; },
    backupData: function () { return config(); }
  });
  function config() {
    var j = {};
    ['rc_system', 'crsf_channel', 'einkanal_mode', 'modul_adress', 'ek_gadr0', 'ek_gadr1', 'sbus_gch0', 'sbus_gch1', 'sbus_gmode0', 'sbus_gmode1',
      'dnam', 'ssid', 'pass', 'ip', 'wifi_auto', 'wifi_auto_timeout', 'wifi_always_on'].forEach(function (k) { j[k] = c[k]; });
    j.port_roles = 'Aus;CRSF;S.Port;GPS;Raw;Leck';   // wie uartRoleOptions() (RC_Common 1.8.0)
    j.portb_role = c.portb_role; j.portc_role = c.portc_role; j.portb_baud = c.portb_baud; j.portc_baud = c.portc_baud;
    j.has_portc = hasC; j.portc_dup = false; j.has_portb = hasB;
    j.board = c.board; j.board_select = variant === 'esp32';
    j.board_info = { name: boardName(), chip: K.BOARD_CHIP || chip, rx: K.UART_A_RX, tx: K.UART_A_TX, out: pins(), led: K.BOARD_LED_TEXT || '', wifi: K.BOARD_WIFI_TEXT || '' };
    j.sport_poll0 = c.sport_poll0; j.sport_poll1 = c.sport_poll1; j.sport_src = c.sport_src;   // v5.06
    j.leak_mode = c.leak_mode; j.leak_sec = c.leak_sec; j.leak_tid = c.leak_tid; j.leak_thr = c.leak_thr;   // v5.08
    j.leak2_mode = c.leak2_mode; j.leak2_sec = c.leak2_sec; j.leak2_tid = c.leak2_tid; j.leak2_thr = c.leak2_thr;   // v5.24
    j.leak_run = c.leak_run;   // v5.12
    j.funk_id = c.funk_id; j.funk_ch = c.funk_ch; j.funk_pwr = c.funk_pwr; j.funk_rate = c.funk_rate; j.funk_back = c.funk_back;
    j.funk_uid = c.funk_uid;   // v5.19
    return j;
  }
  function status() {
    var t = Date.now() / 1000;
    var ch = [992, 992, 172 + Math.round(800 * (1 + Math.sin(t / 2))), 992, 1811, 172, 992, 992];
    var outs = c.out.map(function (o, i) {
      var on = o.manual ? o.on : !!(ekData & (1 << i));
      return { name: o.name, on: on, override: o.manual, kanal: o.kanal, pwm: o.pwm,
        mode_hex: '0x' + ('000' + o.mode.toString(16).toUpperCase()).slice(-4), mode: o.mode,
        kanal2: o.kanal2, pwm2: o.pwm2, mode2: o.mode2, kanal3: o.kanal3, pwm3: o.pwm3, mode3: o.mode3,
        fs_mode: o.fs_mode, fs_pwm: o.fs_pwm, lk_mode: o.lk_mode, lk_pwm: o.lk_pwm };   // v5.12
    });
    var j = { version: verText(), bus_ok: boot.rc < 6, rc_system: boot.rc, rc_system_name: RC_NAMES[boot.rc] || '?', rc_system_boot: boot.rc,
      einkanal_data_hex: ('0' + ekData.toString(16).toUpperCase()).slice(-2), outputs: outs,
      leak_role: leakSel(), leak_run: c.leak_run, leak_act: false,   // v5.12
      channels: ch, wm_prop: [0, 0, 0, 0, 0, 0, 0, 0],
      crsf_diag: { raw_bytes: Math.round(t * 1450) % 1e7, valid_frames: Math.round(t * 150) % 1e6, crc_errors: 0, device_pings: 3, param_reads: 41, param_writes: 2,
        devinfo_sent: 3, wm_cmds: 12, wm_hit: true, wm_own: c.modul_adress, wm_last: [0xC8, 0xEA, 0xA0, 0x01, c.modul_adress, 0, 0, 0],
        fwd_down: 0, fwd_up: 0, fwd_dropped: 0, down_crc: 0, dup_addr: false },
      ports: { b: hasB ? (c.portb_role ? 'aktiv' : 'aus') : 'nicht vorhanden', c: hasC ? (c.portc_role ? 'aktiv' : 'aus') : 'nicht vorhanden', has_c: hasC, c_dup: false },
      wifi_ap_active: apActive, funk: common.funkSummary() };
    if (c.portb_role === 2 || c.portc_role === 2) {
      j.ports.sport = [{ id: 2, online: true, cells: 3, total: 11.82, min: 3.93 }, { id: 3, online: true, cells: 3, total: 11.79, min: 3.92 }];
      // v5.15: S.Port komplett (Beispiel: 2 FLVSS + GPS-Koordinator an einer Leitung)
      j.ports.sport_bus = { gps: { lat: 51.2277, lon: 6.7735, alt: 38, kmh: 4.2, crs: 87.5 }, sats: 9 };
      j.ports.sport_scan = { polls: 900, ids: [{ id: 2, poll: 'A1', age: 40, frames: 310, d: [['0300', 310, '0C4D3122']] },
        { id: 3, poll: '22', age: 70, frames: 305, d: [['0300', 305, '0C4A3122']] },
        { id: 4, poll: '83', age: 90, frames: 120, d: [['0800', 60, '1E9F4B40'], ['0410', 15, '0000005B']] }] }; j.ports.sport_polls = 1200; j.ports.sport_bytes = 9600; j.ports.sport_frames = 400; j.ports.sport_crc = 0;
    }
    var lk = leak.status(0); if (lk) j.ports.leak = lk;   // v5.08: Rolle Leck (aktiv nach Neustart)
    var lk2 = leak.status(1); if (lk2) j.ports.leak2 = lk2;   // v5.24: UART C
    if (c.portb_role === 3 || c.portc_role === 3) j.ports.gps = { fix: true, sats: 9, kmh: 12.4 };
    return j;
  }
  function body(b) { return PST.parseBody(b); }
  // Felder, die nur die Firmware kennt, aus der Beispielantwort (build.py) ergaenzen
  function withSample(route, o) {
    var s = ctx.variant.api && ctx.variant.api[route];
    if (!s) return o;
    Object.keys(s).forEach(function (k) { if (!(k in o)) o[k] = s[k]; });
    return o;
  }
  var NUMKEYS = ['rc_system', 'crsf_channel', 'einkanal_mode', 'modul_adress', 'ek_gadr0', 'ek_gadr1', 'sbus_gch0', 'sbus_gch1', 'sbus_gmode0', 'sbus_gmode1',
    'wifi_auto_timeout', 'portb_role', 'portc_role', 'portb_baud', 'portc_baud', 'board', 'funk_id', 'funk_ch', 'funk_pwr', 'funk_rate',
    'sport_poll0', 'sport_poll1', 'sport_src', 'leak_mode', 'leak_sec', 'leak_tid', 'leak_thr', 'leak_run',
    'leak2_mode', 'leak2_sec', 'leak2_tid', 'leak2_thr'];
  function handle(m, path, q, b) {
    var r = common.handle(m, path, q, b); if (r) return r;
    if (path === '/api/status') return PST.json(withSample('GET /api/status', status()));
    if (path === '/api/config' && m === 'GET') return PST.json(withSample('GET /api/config', config()));
    if (path === '/api/config') {
      var d = body(b);
      NUMKEYS.forEach(function (k) { if (d[k] != null) c[k] = parseInt(d[k], 10); });
      if (d.leak_test != null) leak.test(+d.leak_test, 0);   // v5.08
      if (d.leak2_test != null) leak.test(+d.leak2_test, 1);   // v5.24
      if (d.funk_phrase) {   // v5.19: im Modul MD5 wie ELRS; hier nur fuer das Beispiel
        var h = 0; for (var i = 0; i < d.funk_phrase.length; i++) h = (h * 31 + d.funk_phrase.charCodeAt(i)) >>> 0;
        c.funk_uid = d.funk_phrase === 'Meine Bindphrase' ? '8f:34:b8:30:45:7a'
          : [h >>> 24, (h >>> 16) & 255, (h >>> 8) & 255, h & 255, 0x45, 0x7a].map(function (x) { return ('0' + x.toString(16)).slice(-2); }).join(':');
      }
      ['wifi_auto', 'wifi_always_on', 'funk_back'].forEach(function (k) { if (d[k] != null) c[k] = d[k] === true || d[k] === 'true' || d[k] === 1; });
      ['dnam', 'ssid', 'pass', 'ip'].forEach(function (k) { if (d[k] != null) c[k] = String(d[k]); });
      return PST.json({ ok: true });
    }
    if (path === '/api/switch') {
      var s = body(b), o = c.out[s.ch]; if (!o) return PST.text('Not found', 404);
      if (s.release) o.manual = false; else { o.manual = true; o.on = !!s.on; }
      return PST.json({ ok: true });
    }
    if (path === '/api/output') {
      var p = body(b), x = c.out[p.ch]; if (!x) return PST.text('Not found', 404);
      ['kanal', 'pwm', 'mode', 'kanal2', 'pwm2', 'mode2', 'kanal3', 'pwm3', 'mode3', 'fs_mode', 'fs_pwm', 'lk_mode', 'lk_pwm'].forEach(function (k) { if (p[k] != null) x[k] = parseInt(p[k], 10); });
      if (p.name != null) x.name = String(p.name).slice(0, 16);
      return PST.json({ ok: true });
    }
    if (path === '/api/save') return PST.json({ ok: true });
    if (path === '/api/wifi') { var w = body(b); if (w.on != null) apActive = !!w.on; return PST.json({ ok: true }); }
    var fr = factory.handle(m, path, q); if (fr) return fr;   // Werkseinstellung (RC_Common 1.7.0)
    if (path === '/api/restart') { setTimeout(PST.reboot, 300); return PST.json({ ok: true }); }
    return null;
  }
  // ── Lua, gleiche Funktionsnamen wie in RC_Multiswitch.ino ──
  function q(x) { var k = c.out[x].kanal; return k < 20 ? 0 : k < 40 ? 1 : k < 60 ? 2 : k < 88 ? 3 : 4; }
  function nr(x) { var k = c.out[x].kanal; return k < 20 ? k + 1 : k < 40 ? k - 19 : k < 60 ? k - 39 : k < 88 ? k - 79 : k - 87; }
  function setQN(x, qq, n) { var i = Math.max(0, n - 1); c.out[x].kanal = [Math.min(i, 7), 20 + Math.min(i, 15), 40 + Math.min(i, 15), 80 + Math.min(i, 7), 88 + Math.min(i, 7)][qq]; }
  function pwmModus(x) { var p = c.out[x].pwm; return p >= 300 && p <= 315 ? 2 : (p >= 400 && p <= 407 ? 1 : 0); }   // v5.12
  function blink(x) { return (c.out[x].mode >> 8) & 0xFF ? 1 : 0; }
  var funkCfg = { get id() { return c.funk_id; }, set id(v) { c.funk_id = v; }, get ch() { return c.funk_ch; }, set ch(v) { c.funk_ch = v; },
    get pwr() { return c.funk_pwr; }, set pwr(v) { c.funk_pwr = v; }, get rate() { return c.funk_rate; }, set rate(v) { c.funk_rate = v; },
    get back() { return c.funk_back; }, set back(v) { c.funk_back = v; } };
  // v5.06: Poll-Bytes der Physical IDs 1..28 (RC_Common uart_roles.cpp)
  var SP_POLL = [0x00, 0xA1, 0x22, 0x83, 0xE4, 0x45, 0xC6, 0x67, 0x48, 0xE9, 0x6A, 0xCB, 0xAC, 0x0D,
    0x8E, 0x2F, 0xD0, 0x71, 0xF2, 0x53, 0x34, 0x95, 0x16, 0xB7, 0x98, 0x39, 0xBA, 0x1B];
  var lua = PST.mergeLua({
    get: {
      luaGetAddr: function () { return c.modul_adress; }, luaGetCrsfCh: function () { return c.crsf_channel === 999 ? 0 : c.crsf_channel; },
      luaGetLedRgb: function () { return c.led_rgb ? 0 : 1; }, luaGetBoard: function () { return c.board; },
      luaGetOutNr: function () { return outSel; }, luaGetZero: function () { return 0; },
      luaGetSelQuelle: function () { return q(outSel); }, luaGetSelNr: function () { return nr(outSel); },
      luaGetSelBlink: function () { return blink(outSel); },
      luaGetSelBlinkOn: function () { return ((c.out[outSel].mode >> 8) & 0xFF) || 10; },
      luaGetSelBlinkOff: function () { return (c.out[outSel].mode & 0xFF) || 10; },
      luaGetSelPwmModus: function () { return pwmModus(outSel); },
      luaGetSelPwmKanal: function () { return pwmModus(outSel) === 2 ? c.out[outSel].pwm - 299 : 1; },   // v5.12
      luaGetSelFsMode: function () { return c.out[outSel].fs_mode; }, luaGetSelFsPwm: function () { return c.out[outSel].fs_pwm; },
      luaGetSelLkMode: function () { return c.out[outSel].lk_mode; }, luaGetSelLkPwm: function () { return c.out[outSel].lk_pwm; },
      luaGetLeakRun: function () { return c.leak_run; },
      luaGetSelPwm: function () { return Math.min(255, c.out[outSel].pwm); }, luaGetTest: function () { return 0; },
      // bis v5.04 / V2: ein Ordner je Ausgang (Argument = Ausgang)
      luaGetQuelle: function (x) { return q(x); }, luaGetNr: function (x) { return nr(x); }, luaGetBlink: function (x) { return blink(x); },
      luaGetBlinkOn: function (x) { return ((c.out[x].mode >> 8) & 0xFF) || 10; }, luaGetBlinkOff: function (x) { return (c.out[x].mode & 0xFF) || 10; },
      luaGetPwmModus: function (x) { var p = c.out[x].pwm; return p >= 400 && p <= 407 ? 1 : 0; }, luaGetPwm: function (x) { return Math.min(255, c.out[x].pwm); },
      luaGetWifiAuto: function () { return c.wifi_auto ? 1 : 0; }, luaGetWifiTo: function () { return c.wifi_auto_timeout; },
      luaGetWifiAlways: function () { return c.wifi_always_on ? 1 : 0; },
      luaGetRole: function (i) { return i ? c.portc_role : c.portb_role; },
      luaGetSportId: function (i) { var x = SP_POLL.indexOf(i ? c.sport_poll1 : c.sport_poll0); return x < 0 ? 1 : x; },
      luaGetSportSrc: function () { return c.sport_src; },
      luaGetBaud: function (i) { var b = i ? c.portc_baud : c.portb_baud; var L = [1, 9600, 19200, 38400, 57600, 115200, 230400, 420000]; return Math.max(0, L.indexOf(b)); }
    },
    set: {
      luaSetAddr: function (a, v) { c.modul_adress = v; }, luaSetCrsfCh: function (a, v) { c.crsf_channel = v; },
      luaSetLedRgb: function (a, v) { c.led_rgb = v === 0; }, luaSetBoard: function (a, v) { c.board = v; },
      luaSetOutNr: function (a, v) { outSel = v; },
      luaSetSelQuelle: function (a, v) { setQN(outSel, v, nr(outSel)); }, luaSetSelNr: function (a, v) { setQN(outSel, q(outSel), v); },
      luaSetSelBlink: function (a, v) { var o = c.out[outSel]; if (!v) o.mode = 0; else o.mode = (((o.mode >> 8) & 0xFF) || 10) << 8 | ((o.mode & 0xFF) || 10); },
      luaSetSelBlinkOn: function (a, v) { var o = c.out[outSel]; o.mode = (v << 8) | (o.mode & 0xFF); },
      luaSetSelBlinkOff: function (a, v) { var o = c.out[outSel]; o.mode = (o.mode & 0xFF00) | v; },
      luaSetSelPwmModus: function (a, v) { var o = c.out[outSel]; if (v === pwmModus(outSel)) return; if (v === 1) { if (boot.rc < 4) return; o.pwm = 400 + outSel; ekData |= 1 << outSel; } else if (v === 2) o.pwm = 300; else o.pwm = 255; },
      luaSetSelPwmKanal: function (a, v) { if (pwmModus(outSel) === 2) c.out[outSel].pwm = 299 + Math.max(1, Math.min(16, v)); },   // v5.12
      luaSetSelFsMode: function (a, v) { c.out[outSel].fs_mode = v; }, luaSetSelFsPwm: function (a, v) { c.out[outSel].fs_pwm = v; },
      luaSetSelLkMode: function (a, v) { c.out[outSel].lk_mode = v; }, luaSetSelLkPwm: function (a, v) { c.out[outSel].lk_pwm = v; },
      luaSetLeakRun: function (a, v) { c.leak_run = v; },
      luaSetSelPwm: function (a, v) { c.out[outSel].pwm = v; },
      luaSetSelTest: function (a, v) { if (v) ekData |= 1 << outSel; else ekData &= ~(1 << outSel); },
      luaSetQuelle: function (x, v) { setQN(x, v, nr(x)); }, luaSetNr: function (x, v) { setQN(x, q(x), v); },
      luaSetBlink: function (x, v) { var o = c.out[x]; if (!v) o.mode = 0; else o.mode = (((o.mode >> 8) & 0xFF) || 10) << 8 | ((o.mode & 0xFF) || 10); },
      luaSetBlinkOn: function (x, v) { var o = c.out[x]; o.mode = (v << 8) | (o.mode & 0xFF); },
      luaSetBlinkOff: function (x, v) { var o = c.out[x]; o.mode = (o.mode & 0xFF00) | v; },
      luaSetPwmModus: function (x, v) { var o = c.out[x]; if (v) { o.pwm = 400 + x; ekData |= 1 << x; } else if (o.pwm >= 400 && o.pwm <= 407) o.pwm = 255; },
      luaSetPwm: function (x, v) { c.out[x].pwm = v; },
      luaSetTest: function (x, v) { if (v) ekData |= 1 << x; else ekData &= ~(1 << x); },
      luaSetWifiAuto: function (a, v) { c.wifi_auto = !!v; }, luaSetWifiTo: function (a, v) { c.wifi_auto_timeout = v; },
      luaSetWifiAlways: function (a, v) { c.wifi_always_on = !!v; },
      luaSetRole: function (i, v) { if (i) c.portc_role = v; else c.portb_role = v; },
      luaSetSportId: function (i, v) { var b = SP_POLL[v] != null ? SP_POLL[v] : 0xA1; if (i) c.sport_poll1 = b; else c.sport_poll0 = b; },
      luaSetSportSrc: function (a, v) { c.sport_src = v; },
      luaSetBaud: function (i, v) { var L = [1, 9600, 19200, 38400, 57600, 115200, 230400, 420000]; if (i) c.portc_baud = L[v]; else c.portb_baud = L[v]; }
    },
    views: {
      luaShowGlobalFolder: function (it, v) { v.name = 'Global (Adr ' + c.modul_adress + ')'; },
      luaHideSbusOnly: function (it, v) { if (boot.rc >= 4) v.hidden = true; },
      luaShowOutName: function (it, v) { v.text = c.out[outSel].name; v.max = 0; v.value = 0; },
      luaViewSelBitNr: function (it, v) { var qq = q(outSel); if (qq === 1 || qq === 2) v.hidden = true; },
      luaViewSelKanalNr: function (it, v) { var qq = q(outSel); if (qq !== 1 && qq !== 2) v.hidden = true; },
      luaShowOutFolder: function (it, v) { var Q = ['Bit', 'Kanal_L', 'Kanal_H', 'MKan1 Bit', 'MKan2 Bit']; v.name = c.out[it.arg].name + ' (' + Q[q(it.arg)] + ' ' + nr(it.arg) + ')'; },
      luaViewBitNr: function (it, v) { var qq = q(it.arg); if (qq === 1 || qq === 2) v.hidden = true; },
      luaViewKanalNr: function (it, v) { var qq = q(it.arg); if (qq !== 1 && qq !== 2) v.hidden = true; },
      luaViewBlinkTime: function (it, v) { if (!blink(it.arg)) v.hidden = true; },
      luaViewPwm: function (it, v) { var p = c.out[it.arg].pwm; if (p >= 400 && p <= 407) { v.min = v.max = v.value; v.hidden = true; } },
      luaViewSelBlinkTime: function (it, v) { if (!blink(outSel)) v.hidden = true; },
      luaViewPwmModus: function (it, v) { if (boot.rc < 4) v.text = 'Festwert;(nur CRSF);RC-Kanal'; },
      luaViewSelPwm: function (it, v) { if (pwmModus(outSel)) { v.min = v.max = v.value; v.hidden = true; } },
      luaViewSelPwmKanal: function (it, v) { if (pwmModus(outSel) !== 2) v.hidden = true; },   // v5.12
      luaViewSelFsPwm: function (it, v) { if (c.out[outSel].fs_mode < 2) v.hidden = true; },
      luaViewSelLkMode: function (it, v) { if (!leakSel()) v.hidden = true; },
      luaViewSelLkPwm: function (it, v) { var m = c.out[outSel].lk_mode; if (!leakSel() || m === 0 || m === 5) v.hidden = true; },
      luaViewLeakRun: function (it, v) { if (!leakSel()) v.hidden = true; },
      luaShowUartFolder: function (it, v) { var R = ['Aus', 'CRSF', 'S.Port', 'GPS', 'Raw', 'Leck']; v.name = hasC ? 'UART B/C (' + R[c.portb_role] + ', ' + R[c.portc_role] + ')' : 'UART B (' + R[c.portb_role] + ')'; },
      luaViewBaud: function (it, v) { if (!(it.arg ? c.portc_role : c.portb_role)) v.hidden = true; },
      luaViewSport: function (it, v) { if (!hasB || !(c.portb_role === 2 || (hasC && c.portc_role === 2))) v.hidden = true; }
    }
  }, factory.lua, leak.lua, PST.funkLua(funkCfg, function () { return c.rc_system >= 5 ? c.rc_system - 4 : 0; }, function (v) { c.rc_system = 4 + Math.min(v, 3); }));
  return {
    handle: handle, get: lua.get, set: lua.set, views: lua.views, factory: fdef,
    deviceName: function () { return c.dnam + '@' + c.modul_adress; },
    reboot: function () { boot.rc = c.rc_system; boot.board = c.board; boot.leakB = hasB && c.portb_role === 5; boot.leakC = hasC && c.portc_role === 5; },
    hw: function () {
      return [['Chip', K.BOARD_CHIP || chip], ['Platine', boardName()], ['UART A', 'RX ' + K.UART_A_RX + ' / TX ' + K.UART_A_TX],
        ['Ausgänge', pins().join(', ')], ['UART B/C', hasB ? (hasC ? 'B und C' : 'nur B') : 'nicht herausgeführt'],
        ['Status-LED', K.BOARD_LED_TEXT || '–'], ['WLAN-Start', K.BOARD_WIFI_TEXT || '–'], ['RC-System (Start)', RC_NAMES[boot.rc]]];
    }
  };
});
