# ESP32-MultiSwitch

RC-gesteuerter 8-Kanal-Schalter für ESP32 mit Web-Interface (CRSF/SBUS).

Das Modul empfängt Schaltbefehle über CRSF (ExpressLRS/TBS Crossfire, bidirektional) oder SBUS (FrSky, FlySky, ELRS) und schaltet acht Ausgänge für Licht, Blinker, Relais oder PWM-Verbraucher. Konfiguriert wird über eine eingebaute Weboberfläche (eigener WLAN-Access-Point) und bei CRSF zusätzlich über das Lua-Menü am Sender.

- 8 Ausgänge: Ein/Aus, PWM (fest oder proportional), 12 Blink-Modi
- Mehrere Module am selben Empfänger (WM-Multiswitch-Protokoll, eigene CRSF-Adresse je Modul)
- OTA-Update per WLAN, WLAN-Failsafe, Konfiguration als JSON sichern/laden
- ab v3: zusätzliche Kanalquellen MKan1/MKan2 und bis zu 3 Konfigurationen je Ausgang
- Failsafe je Ausgang (ab v5.12): bei Signalverlust Aus, Halten, An oder Blinken (langsam, schnell, Blitz) mit eigenem PWM-Wert. PWM-Quelle wahlweise Festwert, MWprop (Widget) oder RC-Kanal 1–16 (Poti/Schieber).
- Tipp: Alle Module haben im WLAN dieselbe Adresse 192.168.1.1. Fehlen nach einem Update oder Modulwechsel Einstellungen in der Weboberfläche (z. B. die Leck-Zeilen), hat der Browser noch eine alte Datei zwischengespeichert: Seite mit **Strg+F5** neu laden.
- Werkseinstellung (ab v5.07) über die Web-UI (Reiter WiFi) oder den Lua-Ordner „Werkseinstellung“, mit Rückhol-Kopie. Die D1-Platinen haben keine BOOT-Taste. Auf „RC-Modellbauer D1“ schaltet der Jumper an GPIO 13 (gegen GND) das WLAN ein, beim Start und ab v5.27 auch im Betrieb; abgezogen gelten wieder die WLAN-Einstellungen. Auf „Nachbau-TXRX-D1“ hat GPIO 13 keine Funktion.
- Fertige Firmware: [PiperPilot Web-Flasher](https://mnorden81.github.io/PiperPilot-Web-Flasher/), Modul „RC-Multiswitch“, Board „ESP32 (Basis/TXRX)“.

Dieses Repository enthält nur noch die aktuelle Firmware:

| Ordner | Version | Beschreibung |
|--------|---------|--------------|
| [`RC_Multiswitch/`](RC_Multiswitch/) | v5.07 | Eine Firmware für die Platinen **Basis** (ESP32 D1 Mini) und **TXRX** (ULN2803A / TBD62083). Die Platine wählt man in der Web-UI oder im Lua. Derselbe Sketch läuft auch auf RC-Multiswitch C3 und S3. |
| [`pruefstand/`](pruefstand/) | | WebUI und Lua-Menü im Browser, aus dem Code erzeugt. |

**Ältere Versionen:** V2 (v2.08, ohne MKan) gibt es weiter als [Release V2.08](https://github.com/mnorden81/ESP32-Multiswitch-Basis_Ziege-One/releases/tag/V2.08) zum Herunterladen. V3 und TXRX (bis v3.17) sowie die alten Word-Projektbeschreibungen (v2.00, v3.12) liegen in der Git-Historie. RC_Multiswitch v5.05 läuft auf derselben Platine mit denselben Ausgangspins und ersetzt alle drei.

Pin-Belegungen stehen in der jeweiligen `README.md` im Projektordner, alle Versionen in [CHANGELOG.md](CHANGELOG.md).

Der gemeinsame Code (CRSF-Bibliothek, Lua-Menü, NVS, WLAN-Failsafe, Status-LED, OTA) liegt in jedem Sketch-Ordner als identische Kopie von **RC_Common** unter `src/RC_Common/` (dieselbe Basis nutzen RC-Multiswitch C3/S3 und die Soundmodule, siehe `src/RC_Common/README.md`). Die Arduino-IDE kompiliert den Unterordner automatisch mit. Benötigt werden zusätzlich die Bibliotheken *Bolder Flight Systems SBUS* 8.1.4 und *TinyGPSPlus* 1.0.3 (RC_Common enthält die GPS-Rolle der anderen Module; der Multiswitch nutzt sie nicht, die Datei wird aber mitkompiliert).

Die GitHub-CI prüft bei jedem Push die RC_Common-Kopien gegen `MANIFEST.sha256` und den Sketch RC_Multiswitch gegen `FIRMWARE.sha256`, führt die Host-Tests von RC_Common aus und kompiliert den Sketch (ESP32-Core 3.0.7).

## Projektvideo

[![Projektvideo: CRSF-Ökosystem für RC-Modelle (zum Abspielen anklicken)](https://github.com/mnorden81/RC-CRSF-Router-ESP32-S3/raw/main/docs/video/projektvideo-vorschau.jpg)](https://github.com/mnorden81/RC-CRSF-Router-ESP32-S3/blob/main/docs/video/CRSF-Oekosystem_Projektvorstellung.mp4)

Rund zwei Minuten Überblick über das ganze CRSF-Ökosystem: CRSF-Router, Multiswitch, Soundmodule, der ESP-NOW-CRSF-Link mit Funk in den Modulen und die Prüfstände für WebUI und Lua-Menü. Bild anklicken, dann startet das Video auf GitHub. Das Video liegt im Repo [RC-CRSF-Router-ESP32-S3](https://github.com/mnorden81/RC-CRSF-Router-ESP32-S3/tree/main/docs/video), weil es alle Module gemeinsam zeigt.

## Firmware-Video

[![Firmware-Video Teil 1: RC-Multiswitch (zum Abspielen anklicken)](https://github.com/mnorden81/RC-CRSF-Router-ESP32-S3/raw/main/docs/video/firmware/vorschau-teil1.jpg)](https://github.com/mnorden81/RC-CRSF-Router-ESP32-S3/blob/main/docs/video/firmware/PiperPilot_Firmware_Teil1_RC-Multiswitch.mp4)

Teil 1 zeigt Weboberfläche und Lua-Menü des RC-Multiswitch mit Sprecher (ca. 2 Minuten): Ausgänge, Failsafe, RC-System, UART B/C, Funk und Lua. Alle sechs Teile der Reihe „PiperPilot Firmware im Überblick“ liegen im Repo [RC-CRSF-Router-ESP32-S3](https://github.com/mnorden81/RC-CRSF-Router-ESP32-S3/tree/main/docs/video/firmware).

## Testaufbau

[![Testaufbau: ELRS-Empfänger mit CRSF-Link, dazu vier Module drahtlos per ESP-NOW, alle im ELRS-Lua des Senders sichtbar](https://github.com/mnorden81/ESP32_ESP-NOW_CRSF-Link/raw/main/docs/testaufbau-funk.jpg)](https://github.com/mnorden81/ESP32_ESP-NOW_CRSF-Link#testaufbau)

Das ganze System auf dem Tisch: Am ELRS-Empfänger hängt ein [ESP32_ESP-NOW_CRSF-Link](https://github.com/mnorden81/ESP32_ESP-NOW_CRSF-Link) per Kabel. Zwei Multiswitch, ein Sound Mini und ein Multiswitch-Sound S3 empfangen per ESP-NOW-Funk, und alle fünf Geräte erscheinen im ELRS-Lua des Senders. Getestet am 01.12.2026.

## Funk mit Wilhelm Meiers ESP-NOW-Master (ab v5.19, Pilot)

Statt eines eigenen CRSF-Links kann das Modul direkt am **ESP-NOW-Master im ELRS-Empfänger** von Wilhelm Meier (wimalopaan) hängen. Der Empfänger läuft dann mit Wilhelms ELRS-Fork ([github.com/wimalopaan/ExpressLRS](https://github.com/wimalopaan/ExpressLRS), Zweig `wmextensions`, Build-Schalter `-DWMESPNOW`, Protokoll v5 oder v6) und schickt Kanäle, Lua-Menü und Schaltbefehle per ESP-NOW an bis zu 4 Module (v6: 3). Ab v5.20 versteht das Modul auch Protokoll v6 (Wilhelms Stand ab 25.12.2026) und antwortet in der Version des Masters; ein v6-Master hat 3 Plätze für Empfänger-Slaves (0xD0 bis 0xD2), der vierte ist für Wilhelms PC-Bridge reserviert. Kein Kabel zum Empfänger, kein zusätzlicher Link.

```
Sender (ELRS 4) ~~ ELRS ~~> Empfänger mit WM-Master ~~ ESP-NOW ~~> dieses Modul (Platz 1-4)
```

So einstellen:
1. RC-System „CRSF aus WM-Master (ESP-NOW v5/v6)“ wählen (WebUI Reiter RC-System, oder Lua: Funk → Betrieb „Funk (WM-Master)“). Gerade mit der Basis- und TXRX-Platine vom RC-Modellbauer bekommt man so Lua-Menü und TBS Agent ohne Kabel.
2. Im WebUI die **ELRS-Bindephrase** eintragen, dieselbe wie bei Sender und Empfänger, und „Übernehmen“ drücken. Das Modul rechnet daraus die Bindungs-UID (wie ELRS) und speichert nur die UID.
3. Neu starten. Den WLAN-Kanal des Masters sucht das Modul selbst (Vorgabe beim Master: Kanal 1). Solange ein Handy oder PC am WLAN des Moduls hängt, wird nicht gesucht.

Der Reiter „Funk“ zeigt Platz (Alias 0xD0 bis 0xD3), Abfragen pro Sekunde, Verlust, RSSI und ob der Master einen ELRS-Link hat. Im Lua steht unter Funk → Verbindung zum Beispiel „Platz 1 K1 ok“. Meldet der Master „ELRS-Link weg“ oder kommt 100 ms nichts, geht das Modul in seinen Failsafe.

Hinweise aus dem Test am 24.12.2026 (HelloRadio HR8E als Master, Multiswitch S3): bei 20 cm Abstand stabil und ohne Verzögerung (RSSI −49 dBm, längste Lücke 24 ms). Bei 1,5 m nur −81 dBm, weil die WLAN-Antenne kleiner Empfänger schwach ist: Modul nah an den Empfänger legen oder die ESP-NOW-Leistung im ELRS-Lua erhöhen. Für das Menü „ESP-NOW“ im ELRS-Lua das `elrs.lua` aus Wilhelms Fork verwenden.

Auch der eigene Funk (Zentrale/Teilnehmer mit CRSF-Link) kann ab v5.20 statt der Fahrzeug-Kennung eine **Bindephrase** nutzen, zum Beispiel dieselbe wie bei ELRS. Dann bei allen Teilen dieselbe Phrase eintragen; „Löschen“ schaltet zurück auf die Kennung.

## Firmware flashen

Es gibt vier Wege. Ein neues Modul wird einmal per USB geflasht (am einfachsten mit Weg 1), danach geht jedes Update bequem per WLAN (Weg 3).

| Weg | Braucht | Einstellungen im Modul |
|---|---|---|
| 1. PiperPilot Web-Flasher | nur Chrome oder Edge | bleiben erhalten (beim Installieren „nicht löschen“ wählen) |
| 2. Arduino IDE | Arduino IDE 2.x | bleiben erhalten |
| 3. Update per WLAN | Handy oder PC mit WLAN | bleiben erhalten |
| 4. Datei aus GitHub Actions + esptool-js | Chrome oder Edge, GitHub-Konto | werden **gelöscht** |

Der Sketch heißt **RC_Multiswitch** (v5.07, Platinen Basis und TXRX). Nach dem ersten Flashen in der Web-UI (Reiter RC-System, Karte „Platine“) die Platine wählen und neu starten, Vorgabe ist Basis. `<Sketch>` steht unten für diesen Namen.

### Weg 1: PiperPilot Web-Flasher (am einfachsten)

1. Modul mit einem USB-**Datenkabel** an den PC stecken (kein reines Ladekabel).
2. In **Chrome** oder **Edge** den [PiperPilot Web-Flasher](https://mnorden81.github.io/PiperPilot-Web-Flasher/) öffnen (Firefox geht nicht).
3. Bei **RC-Multiswitch** das Board **ESP32 (Basis/TXRX)** wählen, **Installieren** klicken und den COM-Port des Moduls wählen.
4. Fragt der Flasher, ob das Modul gelöscht werden soll („Erase device“), **nicht löschen** wählen: Einstellungen bleiben erhalten. Löschen setzt alles auf Werkseinstellung (bei einem neuen Modul egal).
5. Warten, bis die Installation fertig gemeldet wird. Fertig.

Der Web-Flasher bietet immer das [neueste freigegebene Release](https://github.com/mnorden81/RC-Multiswitch-ESP32-S3/releases/latest) an. Der Knopf **Vorschau** daneben zeigt Weboberfläche und Lua-Menü dieser Version im Browser. Findet der Flasher das Modul nicht: Modul mit der BOOT-Taste in den Flash-Modus bringen (siehe Weg 2, „Wenn das Hochladen nicht klappt“).

### Weg 2: Arduino IDE

**Einmalig einrichten**

1. Arduino IDE 2.x installieren (https://www.arduino.cc/en/software).
2. **Datei → Einstellungen → Zusätzliche Boardverwalter-URLs**: `https://espressif.github.io/arduino-esp32/package_esp32_index.json` eintragen.
3. **Werkzeuge → Board → Boardverwalter**: „esp32“ suchen, **esp32 von Espressif Systems** in Version **3.0.7** installieren.
4. **Werkzeuge → Bibliotheken verwalten**: **Bolder Flight Systems SBUS 8.1.4**, **TinyGPSPlus 1.0.3** suchen und in genau dieser Version installieren.
   Alles andere (z. B. `src/RC_Common/`) liegt schon im Sketch-Ordner.

**Flashen**

1. Repo herunterladen: oben auf GitHub **Code → Download ZIP**, entpacken (oder den vorhandenen Ordner nehmen).
2. In der Arduino IDE **Datei → Öffnen** und `<Sketch>/<Sketch>.ino` (z. B. `RC_Multiswitch/RC_Multiswitch.ino`) wählen.
3. Unter **Werkzeuge** einstellen:

   | Einstellung | Wert |
   |---|---|
   | Board | **ESP32 Dev Module** |
   | Flash Size | 4MB (32Mb) |
   | Partition Scheme | **Default 4MB with spiffs (1.2MB APP/1.5MB SPIFFS)** |
   | Erase All Flash Before Sketch Upload | **Disabled** (sonst sind die Einstellungen weg) |

4. ESP32-Board mit einem USB-**Datenkabel** an den PC stecken. Windows braucht evtl. einen Treiber für den USB-Seriell-Chip auf dem Board (CP210x von Silicon Labs oder CH340); im Geräte-Manager erscheint dann ein neuer COM-Port. Dann unter **Werkzeuge → Port** den neuen COM-Port wählen.
5. Auf den Pfeil **Hochladen** klicken. Am Ende steht „Hard resetting via RTS pin…“.
6. Das Modul startet von selbst neu. Wenn nicht: USB-Kabel kurz abziehen und wieder einstecken.

Ein anderes OTA-Schema wie „Minimal SPIFFS“ geht auch, aber beim Wechsel des Partitionsschemas gehen die Einstellungen verloren. Am besten immer dasselbe Schema wie GitHub verwenden (oben).

**Wenn das Hochladen nicht klappt** („Failed to connect“ oder „No serial data received“): Noch einmal **Hochladen** und sobald unten „Connecting…“ erscheint, die Taste **BOOT** (manchmal „IO0“) auf dem ESP32-Board gedrückt halten, bis die Prozentzahlen laufen. Bei Boards ohne BOOT-Taste GPIO0 kurz mit GND verbinden.

### Weg 3: Update per WLAN (OTA)

1. Die Datei `<Sketch>.ino.bin` besorgen: aus dem [neuesten Release](https://github.com/mnorden81/RC-Multiswitch-ESP32-S3/releases/latest) (Datei `esp32-app.bin`, die Releases liegen im Repo RC-Multiswitch-ESP32-S3), aus Weg 4 (Schritte 1–4) oder in der Arduino IDE mit **Sketch → Kompilierte Binärdatei exportieren** (liegt dann im Sketch-Ordner unter `build/`). Nicht die `.merged.bin` nehmen.
2. WLAN des Moduls einschalten (ab Werk „WLAN dauerhaft aktiv“; sonst auf „RC-Modellbauer D1“ Jumper GPIO 13 auf GND, auch im Betrieb, oder Auto-WLAN ohne RC-Signal, ab Werk aus). Name **MultiSwitch**, Passwort `123456789` (falls nicht geändert).
3. Mit Handy oder PC in dieses WLAN gehen und im Browser http://192.168.1.1 öffnen.
4. Reiter **WiFi**, Karte **Firmware-Update (OTA)**: die `.bin`-Datei auswählen und hochladen. Das Modul startet danach neu, die Einstellungen bleiben erhalten.

Schlägt das Update fehl, läuft die alte Firmware einfach weiter. Das Modul beim Update am besten über den Empfänger/BEC versorgen, nicht nur über einen schwachen USB-Anschluss.

### Weg 4: Datei aus GitHub Actions (nur falls der Web-Flasher nicht geht)

GitHub baut die Firmware bei jeder Änderung automatisch (Workflow „Build“).

1. Auf GitHub angemeldet sein (sonst gibt es keinen Download-Knopf).
2. In diesem Repo oben auf **Actions** klicken, links den Workflow **Build** wählen.
3. Den obersten Lauf mit grünem Haken öffnen (Branch `main`).
4. Ganz unten unter **Artifacts** das Artefakt **RC_Multiswitch** herunterladen und die ZIP-Datei entpacken. Darin liegen u. a. `<Sketch>.ino.merged.bin` (Komplett-Image für USB) und `<Sketch>.ino.bin` (nur für Weg 3).
   Steht dort nichts (Artefakte werden nach 90 Tagen gelöscht): rechts oben **Run workflow** → **Run workflow** klicken, nach ca. 3 Minuten ist ein neuer Lauf fertig.
5. ESP32-Board mit einem USB-**Datenkabel** an den PC stecken. Windows braucht evtl. einen Treiber für den USB-Seriell-Chip auf dem Board (CP210x von Silicon Labs oder CH340); im Geräte-Manager erscheint dann ein neuer COM-Port.
6. In **Chrome** oder **Edge** die Seite https://espressif.github.io/esptool-js/ öffnen (Espressif-Web-Flasher, Firefox geht nicht).
7. **Connect** klicken und den COM-Port des Moduls wählen. Klappt das nicht: Baudrate oben auf `115200` stellen und das Modul mit der BOOT-Taste in den Flash-Modus bringen (siehe Weg 2, „Wenn das Hochladen nicht klappt“).
8. Unter **Flash Address** `0x0` eintragen, mit **Datei auswählen** die `.merged.bin` wählen, dann **Program** klicken.
9. Wenn unten „Leaving…“ steht, das USB-Kabel kurz abziehen und wieder einstecken. Fertig.

> **Achtung:** Das Komplett-Image überschreibt den ganzen Flash (4 MB). Alle Einstellungen (und die Sicherungen im Flash) sind danach weg. Vorher in der Weboberfläche die Einstellungen als Datei sichern (Karte **Konfiguration sichern/wiederherstellen** → „Als Datei exportieren“) und hinterher dort wieder importieren. Wer die Einstellungen behalten will, nimmt Weg 1, 2 oder 3.

## Hardware und Herkunft

Die Hardware dieses Projekts stammt von **Der RC-Modellbauer** (Frank Verfürth, auf GitHub **Ziege-One**). Die Firmware basiert auf seinem Projekt *ESP32-SBus-Switch* 0.6, die CRSF-Anbindung auf seiner Bibliothek *CRSF_ESP32*.

- Webseite und Shop: [derrcmodellbauer.de](https://derrcmodellbauer.de/)
- Platine: [ESP32-SBUS-Switch Platine](https://derrcmodellbauer.de/produkt/esp32-sbus-switch-platine/) und [SMD-Version (positiv oder negativ schaltend)](https://derrcmodellbauer.de/produkt/esp32-sbus-switch-platine-smd/)
- GitHub: [github.com/Ziege-One](https://github.com/Ziege-One), Vorlagen [ESP32-SBus-Switch](https://github.com/Ziege-One/ESP32-SBus-Switch) (mit Platine und Schaltplänen) und [CRSF_ESP32](https://github.com/Ziege-One/CRSF_ESP32)
- YouTube: [Der RC-Modellbauer](https://www.youtube.com/@DerRCModellbauer)

## Prüfstand (WebUI und Lua im Browser)

In [`pruefstand/`](pruefstand/) liegt eine Seite, die die echte Weboberfläche und das Lua-Menü dieser Firmware im Browser zeigt (alle Varianten, Modul simuliert): [Prüfstand öffnen](https://raw.githack.com/mnorden81/ESP32-Multiswitch-Basis_Ziege-One/main/pruefstand/pruefstand.html). Sie wird bei jeder Firmware-Änderung neu gebaut, die GitHub-Prüfung „Prüfstand" achtet darauf.
