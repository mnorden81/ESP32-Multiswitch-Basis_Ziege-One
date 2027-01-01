# Versionsgeschichte ESP32-MultiSwitch

Dieses Repo enthält nur noch **RC_Multiswitch** (`RC_Multiswitch/`) für die Platinen Basis und TXRX. Der Ordner `MultiSwitch_ESP32/` (V2 v2.08) wurde am 03.12.2026 entfernt, V2 gibt es weiter als Release V2.08; die alten Word-Projektbeschreibungen liegen in der Git-Historie. RC_Multiswitch ist dieselbe Firmware wie in RC-Multiswitch-ESP32-C3/-S3 und hat dieselben Versionsnummern (alle Versionen ab v4.00 siehe dort). Bis v3.17 gab es getrennte Ordner `MultiSwitch_ESP32_V3/` und `MultiSwitch_ESP32_TXRX/` (Stand in der Git-Historie). Die Version wird bei jeder Änderung erhöht, weil sie als CRSF „Parameter Version Number“ an den Sender geht. Neueste Version oben.

Hardware und Grundlage der Firmware stammen von Der RC-Modellbauer (Ziege-One), siehe README.

## v5.31 (RC_Common 1.15.2)
- **Fix: Im Lua stand unter „Ausgang-Quelle“ Kanal_L/Kanal_H oft weiter „Bit Nr“ statt „RC-Kanal Nr“ (und umgekehrt).** Die Funktion war richtig, nur die Beschriftung nicht: Die Firmware hat das Feld je nach Quelle umbenannt, das ELRS-Lua am Sender liest Feldnamen aber nur beim ersten Laden. Jetzt sind es zwei Felder, „Bit Nr“ (1–8, bei Einzelkanal, MKan1, MKan2) und „RC-Kanal Nr“ (1–16, bei Kanal_L, Kanal_H). Es ist immer nur das passende zu sehen, auch direkt nach dem Umstellen der Quelle.
- „Test“ steht dafür jetzt am Ende des Ordners „Ausgänge“. Die übrigen Lua-Feldnummern bleiben, Einstellungen bleiben erhalten.
- Noch nicht auf Hardware getestet.

## v5.30 (RC_Common 1.15.2)
- **Fix: Lua-Menü über Funk lief mit der vorigen Version langsam (RC_Common 1.15.2).** Die neue Sendebremse ließ bei Stau auch Pakete mit Lua-Anfragen aus, der Sender musste dann nachfragen. Pakete mit Lua, Kommandos oder Telemetrie haben jetzt Vorrang (bis 16 statt 6 offene Pakete), nur reine Kanal-Frames werden bei Stau ausgelassen.
- **Funk sendet jetzt mit 6 Mbit/s statt 1 Mbit/s** (wie schon der WM-Modus). Eine Zentrale schickt jedes Paket einzeln an jeden Teilnehmer, bei 4 Teilnehmern 400 Pakete pro Sekunde. Mit 1 Mbit/s war die Luft so voll, dass am D1 Mini rund 40 % davon ausfielen (Verlust-Anzeige beim Teilnehmer). Alle Teile empfangen jede Rate, ältere Firmware bleibt kompatibel. Die Reichweite ist etwas geringer, im Modell spielt das keine Rolle.
- Noch nicht auf Hardware getestet.

## v5.29 (RC_Common 1.15.1)
- **Fix: Funk (ESP-NOW) brach nach 1–2 Minuten dauerhaft ab, alle Sensoren gingen verloren (RC_Common 1.15.1).** Aufgefallen am RC-Modellbauer-Soundmodul (D1 Mini) als Zentrale: Nach einem kurzen Stau im Funkteil startete die Selbstheilung ESP-NOW neu, danach war die Warteschlange sofort wieder voll, und das Modul startete den Funk bis zu 8-mal pro Sekunde neu. Es kam nichts mehr durch, die Teilnehmer gingen in den Failsafe und die WebUI war kaum noch erreichbar.
- Jetzt sind höchstens 6 Pakete gleichzeitig unterwegs. Ist das Funkteil voll, wird ein Paket ausgelassen (das nächste Kanal-Frame kommt wenige ms später), das gilt nicht mehr als Fehler. Neu gestartet wird nur noch, wenn 2 s lang gar keine Quittung kommt oder 50 echte Sendefehler hintereinander auftreten, und höchstens einmal je 10 s.
- Das serielle Protokoll nennt beim ersten Sendefehler und bei jedem Neustart den genauen Fehler, offene Pakete und freien Speicher; `/api/funk` hat dazu `lasterr` und `txbusy`.
- Gleicher Funk-Code in allen Modulen mit Funk, deshalb überall mit dieser Version.
- Noch nicht auf Hardware getestet.

## RC_Multiswitch (Basis und TXRX, ab v5.00)

### v5.28 (RC_Common 1.15.0)
- **Fix: PWM-Festwert 200–207 ließ sich nicht einstellen.** Die Firmware merkte sich „MWprop“ als PWM-Wert 200–207. Ein Festwert in diesem Bereich (im Lua oder mit dem Schieber der Weboberfläche, der in 5er-Schritten auf 200 und 205 landet) schaltete den Ausgang deshalb unbemerkt auf MWprop um: Das Lua-Feld „PWM Festwert“ verschwand, der Ausgang blieb dauernd an und folgte MWprop. MWprop liegt jetzt auf 400–407, alle Festwerte 0–255 sind frei.
- Gespeicherte Einstellungen werden beim ersten Start einmal umgerechnet (MWprop bleibt MWprop). Konfigurationsdateien und Flash-Sicherungen älterer Versionen werden beim Import ebenso umgerechnet.
- Noch nicht auf Hardware getestet.

## v5.27 (RC_Common 1.15.0)
- **Neustart einheitlich (RC_Common 1.15.0).** Neue Taste „Modul neu starten“ im Reiter WLAN und neues Lua-Feld „Neustart“ (Nein/Jetzt, ID 60, wie beim CRSF-Router). Web, Lua, Firmware-Update und Werkseinstellung starten jetzt gleich neu: erst offene Einstellungen speichern, dann 0,5 s nach der Antwort neu starten.
- **WLAN bleibt nach einem Neustart an.** War das WLAN vor dem Neustart an (auch nur per BOOT-Taste, GPIO13, Lua oder Auto-WLAN), ist es danach sofort wieder an. Vorher war es nach „Jetzt neu starten“ oder einem Update aus, solange ein RC-Signal anlag, und die Seite fand das Modul nicht mehr. Nach Strom aus gilt wie bisher „Dauerhaft an“.
- Die Seite wartet nach einem Neustart oder Update, bis das Modul wieder antwortet, und lädt dann neu (vorher fest 5 bzw. 15 s).
- **WLAN-Jumper GPIO 13 auf „RC-Modellbauer D1“ auch im Betrieb.** Gesteckt (beim Start oder im Betrieb) = WLAN an. Im Betrieb abgezogen = die Einstellungen gelten wieder: bei „Dauerhaft an“ bleibt das WLAN an, sonst geht es aus und der Auto-Failsafe zählt neu. 0,5 s entprellt (RC_Common `WifiJumper`). Auf „Nachbau-TXRX-D1“ hat GPIO 13 keine Funktion mehr (vorher wirkte er dort beim Start).
- **WLAN-Werkseinstellung wie bei allen Modulen:** „Dauerhaft an“ ein, Auto-WLAN ohne RC-Signal aus (bisher ein). Gilt für neue Module und nach einer Werkseinstellung, gespeicherte Einstellungen bleiben.
- Noch nicht auf Hardware getestet.

## v5.26 (RC_Common 1.14.1)
- **Platinenwahl beim klassischen ESP32 neu benannt und ergänzt:** „Basis“ heißt jetzt **„RC-Modellbauer D1“** (ESP32-SBus-Switch von Ziege-One, Ausgänge GPIO 18–27, unverändert). Neu ist **„Nachbau-TXRX-D1“** für den Switch aus Nachbau-ZiegeOne-ESP32D1-Sound-Switch: RX/TX auf der Platine, Ausgang 1–8 = GPIO 33, 26, 18, 19, 23, 5, 25, 27, damit die Ausgänge von der Steckseite gelesen 1–8 von links nach rechts laufen. Die frühere Platine „TXRX“ entfällt; wer sie gespeichert hatte, hat jetzt „Nachbau-TXRX-D1“. Auswahl in der Weboberfläche (RC → Platine) oder im Lua „Platine (Neustart)“, wirkt nach Neustart.
- Noch nicht auf Hardware getestet.

### v5.25 (RC_Common 1.14.1)
- **Schwelle bei „Modul S8050“ ausgeblendet (RC_Common 1.14.1).** Beim roten Modul wirkt die Schwelle nicht (nass ab 0,1 V fest). Die Zeile „Schwelle“ ist dann in der Weboberfläche und im Lua-Menü ausgeblendet, bei den anderen Versorgungen bleibt sie wie bisher.
- Noch nicht auf Hardware getestet.

### v5.24 (RC_Common 1.14.0)
- Gleiche Firmware wie RC-Multiswitch C3/S3 v5.24: dort zwei getrennte Leckagesensoren (UART B und C) und die neue Versorgung „Modul S8050“ für das rote Wassersensor-Modul. Basis und TXRX haben keinen UART B/C, für diese Platinen ändert sich im Betrieb nichts.
- Weboberfläche wird gzip-komprimiert gesendet (webui_gz.h, erzeugt von webui_gz.py im Sketch-Ordner), spart rund 55 KB Flash. Nach Änderungen an der Seite in webui.h: `python3 webui_gz.py` im Sketch-Ordner ausführen.
- Noch nicht auf Hardware getestet.

### v5.23 (RC_Common 1.12.2)
- **WLAN war nach dem Start immer sichtbar, auch bei „Dauerhaft an“ = aus.** Beim Start bereitete die Firmware das WLAN im AP-Betrieb vor (seit v2.00, damit der Webserver nicht abstürzt). Dabei startete der ESP32 aber sofort den zuletzt gespeicherten Zugang, obwohl das Modul sein WLAN für aus hielt. Deshalb schaltete es auch nichts wieder ab. Jetzt wird das WLAN beim Start nur im Empfangsbetrieb (STA, sendet nichts) vorbereitet. Der Zugang erscheint erst, wenn das WLAN wirklich eingeschaltet wird („Dauerhaft an“, Lua, BOOT-Taste, GPIO13 bei Basis/TXRX oder Auto-WLAN bei Signalverlust). ESP-NOW und Lua laufen unverändert.
- Nebenwirkung des Fehlers behoben: Beim WM-Master suchte das Modul den Kanal des Masters nie, weil es das WLAN für eingeschaltet hielt. Jetzt sucht es bei ausgeschaltetem WLAN wie in v5.22 beschrieben.
- Noch nicht auf Hardware getestet.

### v5.22 (RC_Common 1.12.2)
- **Funk ließ sich nach dem WM-Master nicht mehr sauber zurückstellen.** Die Bindephrase für den WM-Master galt nach dem Zurückstellen auch im eigenen Funk (Zentrale/Teilnehmer). Dann zählte statt der Kennung die UID aus der Phrase, und das Modul fand Zentrale oder CRSF-Link ohne Phrase nicht mehr. Jetzt sind beide Phrasen getrennt: Die Phrase im Modus WM-Master gilt nur dort, die optionale Phrase für Zentrale/Teilnehmer wird extra gespeichert. Das Feld „ELRS-Bindephrase“ und „Bindungs-UID“ im WebUI zeigen jeweils die Phrase der gewählten Betriebsart. Eine bisher gespeicherte Phrase bleibt die WM-Phrase; wer im eigenen Funk eine Phrase nutzte, trägt sie dort neu ein.
- **WM-Master: WLAN sprang mit der Kanalsuche mit.** Solange das Modul den WM-Master suchte, wechselte es alle 0,25 s den Funkkanal, und der WLAN-Zugang sprang mit (Handy/Laptop verloren die Verbindung, Einstellungen kamen nicht an). Jetzt sucht es nur bei ausgeschaltetem WLAN. Ist das WLAN an, bleibt es auf dem Startkanal, der dann zum Master passen muss (Vorgabe Kanal 1).
- **WM-Master ohne Bindephrase startet keinen Funk mehr.** Vorher liefen WLAN-Client und ESP-NOW trotzdem an (rund 47 KB Speicher) und CRSF über das Kabel war gesperrt. Jetzt nimmt das Modul CRSF über das Kabel, Lua und WebUI bleiben erreichbar (wie Sound-Basis v7.52).
- Noch nicht auf Hardware getestet.

### v5.21 (RC_Common 1.12.0)
- **RC-System „HoTT (SBUS)“ entfernt.** Im Einkanal-Modus „Normal“ fehlte bei HoTT die Umrechnung des Kanalwerts, die Ausgänge schalteten dadurch falsch (bei Knüppelmitte Ausgänge 6 bis 8 an). Da niemand HoTT nutzt und der genaue HoTT-Wertebereich nicht bekannt ist, fällt die Auswahl weg. FrSky, FlySky und ELRS (SBUS) sowie CRSF bleiben.
- War HoTT gespeichert, startet das Modul mit FrSky (SBUS). Die Nummern der anderen RC-Systeme bleiben gleich.
- Noch nicht auf Hardware getestet.

### v5.20 (RC_Common 1.12.0)
- **Eigener Funk optional mit Bindephrase (RC_Common 1.12.0):** Bei Zentrale und Teilnehmer kann jetzt statt der Fahrzeug-Kennung eine Bindephrase gelten (WebUI Funk, Feld „ELRS-Bindephrase“, „Löschen“ = wieder Kennung). Das Modul rechnet daraus die 6-Byte-UID (MD5 wie ELRS, dieselbe wie für den WM-Master) und sendet Paketkopf Version 2; es spricht dann nur mit Teilen mit derselben Phrase. Ohne Phrase bleibt alles wie bisher. Alle Teile eines Fahrzeugs gleich einstellen, auch den CRSF-Link (ab v0.6.0). Im Lua heißt die Kennung dann „Kennung (Phrase gilt)“. Host-Test `test_hdr_v2`.
- **WM-Master: auch Protokoll v6 (RC_Common 1.11.1):** Wilhelm Meier hat seinen ESP-NOW-Master am 25.12.2026 auf Protokoll v6 umgestellt (nicht kompatibel mit v5). Das Modul versteht jetzt v5 und v6 und antwortet in der Version des Masters, alte HR8E-Builds (v5) laufen weiter. Bei v6 hat der Master 3 Plätze für Module (0xD0 bis 0xD2), Platz 4 ist für seine PC-Bridge reserviert; Suchen „nur Steuer-Slaves“ und Abfragen an diesen Platz ignoriert das Modul. Host-Test `test_v6`, noch nicht mit einem v6-Master auf Hardware getestet.

### v5.19 (RC_Common 1.11.0)
- **Neu: Teilnehmer am ESP-NOW-Master von Wilhelm Meier (RC_Common 1.11.0):** RC-System 7 „CRSF aus WM-Master“ (Lua: Funk, Betrieb „Funk (WM-Master)“). Ein ELRS-Empfänger mit Wilhelms ELRS-Fork (`-DWMESPNOW`, Protokoll v5) ist selbst der Master und schickt Kanäle, Lua und Schaltbefehle per ESP-NOW direkt an das Modul, ohne Kabel und ohne CRSF-Link. Bis zu 4 Module je Master.
  - Im WebUI (Reiter RC-System, Karte Funk) die **ELRS-Bindephrase** wie beim Empfänger eintragen. Das Modul rechnet daraus die Bindungs-UID (MD5 wie ELRS) und speichert nur die UID.
  - Den WLAN-Kanal des Masters sucht das Modul selbst (Kanal 1 bis 13, Start mit dem eingestellten Kanal, Vorgabe beim Master ist Kanal 1). Solange jemand am WLAN des Moduls hängt, wird nicht gesucht.
  - Abfrage und Antwort laufen in einer eigenen Task: die Antwort geht 200 µs nach jeder Abfrage (alle 10 ms) raus. Meldet der Master „ELRS-Link weg“ oder kommt 100 ms nichts, gibt das Modul keine Kanäle mehr aus und geht in seinen Failsafe. Bleibt die Sende-Quittung 100 ms aus, startet ESP-NOW neu.
  - Reiter Funk zeigt Master, Platz (Alias 0xD0 bis 0xD3), Abfragen pro Sekunde, RSSI, ELRS-Link und UID. Lua „Verbindung“: „suche Master, K…“ bzw. „Platz 1 K1 ok“.
  - Rückkanal (Lua-Menü, Telemetrie) wie beim Teilnehmer abschaltbar. Frames an den Empfänger (0xEC) und die Platz-Aliase sind für Wilhelms eigene Slaves und werden verworfen; das Lua-Menü des Moduls erscheint unter seiner eigenen Adresse.
- Pilot 2 (nach dem ersten Test: Master gefunden, Anmeldung kam nie an): Funk sendet wie Wilhelms Master und Slaves mit 6 Mbit/s. Mit der Standardrate 1 Mbit/s war die Anmeldung zu lang für das 1,6-ms-Fenster des Masters. Reiter Funk zeigt beim Anmelden die Zahl der gesendeten Anmeldungen und verpassten Sendefenster.
- Verlust beim WM-Master aus den Folgenummern der Abfragen gezählt (vorher 100 minus Abfragen pro Sekunde; Wilhelms Master fragt aber etwas seltener als 100-mal ab, die Anzeige war zu hoch). Hardware-Test: bei 20 cm Abstand stabil und ohne Verzögerung, bei 1,5 m nur −81 dBm (WLAN-Antenne des Empfängers).
- Unser eigener Funk (Zentrale/Teilnehmer) bleibt unverändert. Host-Tests mit Paketen wie in Wilhelms `EspNowProtocol.cpp`. **Pilot, noch nicht auf Hardware getestet.**

### v5.18 (RC_Common 1.10.2)
- **WLAN bleibt am Windows-Laptop verbunden (RC_Common 1.10.2):** Das Modul meldet sich beim Verbinden nicht mehr als Router (DHCP ohne Gateway und DNS). Vorher trug Windows 10/11 das Modul als Weg ins Internet ein und trennte nach einigen Minuten, erst Neuverbinden half.
- **Kein langer Hänger mehr, wenn ein Gerät aus dem WLAN fällt:** Die Hauptseite wird mit 3 s Zeitlimit gesendet (vorher bis zu 17 s Stillstand, `errno 11` im Log).
- Gleicher Fix wie Sound-Basis v7.46, dort auf Hardware getestet. In diesem Modul noch nicht auf Hardware getestet.

### v5.17 (RC_Common 1.10.1)
- Gleiche Firmware wie RC-Multiswitch-ESP32-C3/-S3 v5.17: aufgeräumt ohne neue Funktion (RC_Common 1.10.1: ungenutzter CRSF-Code entfernt, S.Port-Datei heißt `sport_bus`), Hilfetext zu „LiPo Sensor 1/2“ angepasst.
- Noch nicht auf Hardware getestet.

### v5.16 (RC_Common 1.10.0)
- Gleiche Firmware wie RC-Multiswitch-ESP32-C3/-S3 v5.16: Funk mit Bündeln, ELRS-Link-Status und Selbstheilung (RC_Common 1.10.0, Ideen aus Wilhelm Meiers ESP-NOW v5), abwärtskompatibel.
- Ohne Funk-Rolle ändert sich nichts. Noch nicht auf Hardware getestet.

### v5.15 (RC_Common 1.9.3)
- Gleiche Firmware wie RC-Multiswitch-ESP32-C3/-S3 v5.15: RC_Common 1.9.3 mit S.Port wie bei FrSky und Fix Lua-Menü (CRSF_ESP32 1.2.3: große Ordner in Chunks, sonst Neustart-Schleife beim Laden des Lua).
- Basis und TXRX haben keinen UART B/C, der S.Port-Teil ist hier also ohne Wirkung; wirksam ist der Lua-Fix.
- Noch nicht auf Hardware getestet.

### v5.14 (RC_Common 1.8.1)
- Gleiche Firmware wie RC-Multiswitch-ESP32-C3/-S3 v5.14: alte Versionshinweise („NEU v2.00“, „v4.06:“) aus den Kartentiteln entfernt, leere Funktion `saveRc()` und Alias `AP_IP_STR` raus. Funktion unverändert.
- Noch nicht auf Hardware getestet.

### v5.13 (RC_Common 1.8.1)
- Gleiche Firmware wie RC-Multiswitch-ESP32-C3/-S3 v5.13: Fix Lua-Menü, die LiPo-Sensor-Felder (320 Byte) überschrieben beim Laden des Menüs den Speicher (Puffer 256 Byte). Puffer jetzt 512 Byte mit Längenprüfung.
- Auf Hardware getestet (13.12.2026).

### v5.12 (RC_Common 1.8.0)
- Gleiche Firmware wie RC-Multiswitch-ESP32-C3/-S3 v5.12: Failsafe je Ausgang bei Signalverlust (Aus, Halten, An, Blinken langsam/schnell, Blitz, mit eigenem PWM-Wert; Werkseinstellung Aus wie bisher), PWM-Quelle „RC-Kanal 1–16“ in Web-UI und Lua wählbar und auf 0–255 begrenzt, SBUS ohne Frames nach 1 s statt 10 s im Failsafe. Lua 48–50 (Ordner Ausgaenge).
- Die Leck-Aktion je Ausgang (Lua 51–53) bleibt auf Basis und TXRX ausgeblendet, weil es keinen UART B/C für den Leckagesensor gibt.
- Auf Hardware getestet (13.12.2026).

### v5.11 (RC_Common 1.8.0)
- Gleiche Firmware wie RC-Multiswitch-ESP32-C3/-S3 v5.08 bis v5.11: neue UART-Rolle „Leck“ für einen Leckagesensor mit Spannungsschwelle, Web-UI-Sperre mit Erfolgsmeldung beim Firmware-Update (OTA). Basis und TXRX haben keinen UART B/C, die Leck-Felder (Lua 42–47) bleiben dort ausgeblendet. Die OTA-Meldung gilt auch hier.
- Noch nicht auf Hardware getestet.

### v5.07 (RC_Common 1.7.0)
- Gleiche Firmware wie RC-Multiswitch-ESP32-C3/-S3 v5.07: Werkseinstellung neu, gleich in allen Modulen. Löscht alle Einstellungen und startet neu, die Platine (Basis/TXRX) und die Flash-Backups bleiben. Vorher entsteht eine Rückhol-Kopie, „Letzten Reset rückgängig“ holt sie zurück.
- Web-UI Reiter WiFi, Karte „Werkseinstellungen“ (Rückfrage im Fenster), Lua-Ordner „Werkseinstellung“ (Felder 38–41: „Zuruecksetzen“ erst „Sicher?“, dann innerhalb von 10 s „JA, jetzt“). Basis und TXRX haben keinen BOOT-Taster, der Reset per BOOT-Taste gilt nur für C3/S3.
- Noch nicht auf Hardware getestet.

### v5.06 (RC_Common 1.6.0)
- Gleiche Firmware wie RC-Multiswitch-ESP32-C3/-S3 v5.06: LiPo-Sensoren (S.Port) mit einstellbarer Physical ID und Zellen-Quelle. Basis und TXRX haben keinen UART B/C, die neuen Lua-Felder 35–37 bleiben dort ausgeblendet. Sonst keine Änderung.

### v5.05 (RC_Common 1.5.2)
- Lua-Menü kürzer: statt acht Ordnern „Ausgang 1“ bis „Ausgang 8“ gibt es einen Ordner „Ausgaenge“. Oben wählt „Ausgang Nr“ (1–8) den Ausgang, darunter stehen Name, Quelle, Nr, Blink, AN, AUS, PWM Modus, Festwert und Test für diesen Ausgang. 34 statt 95 Lua-Felder, das Menü lädt deutlich schneller.
- Neue Feldnummern (Platine jetzt 26, Funk 27–34). Einstellungen bleiben erhalten, der Sender lädt das Menü nach dem Update neu. Web-UI unverändert.

### v5.04 (RC_Common 1.5.2)
- Hardware-Test 19.11.2026 bestanden: Multiswitch S3 als Funk-Teilnehmer mit ESP32_ESP-NOW_CRSF-Link v0.2.1 am Empfänger. Kanäle, Lua-Menü und WM-Widget bei jeder Modul-Adresse laufen über Funk.
- Diagnose WM-Adresse: Reiter „Debug“ zeigt „WM-Befehle empfangen“ und den letzten Befehl (Ziel, Quelle, Code, Befehl, Adresse im Befehl, eigene Adresse, übernommen ja/nein). Damit ist sichtbar, welche Adresse das Widget wirklich schickt. Schaltverhalten unverändert.

### v5.03 (RC_Common 1.5.2)
- Fix: WM-Befehle vom Widget schalten wieder bei jeder Modul-Adresse. Seit v4.00 wurden CRSF-Kommandos nur angenommen, wenn sie an die eigene CRSF-Adresse (0xC0 + Modul-Adresse) gingen; das Widget schickt an eine feste Zieladresse, deshalb ging nur Adresse 0. Jetzt wie in der Ziege-One-Firmware: jedes Kommando wird angenommen, gefiltert nach WM-Code und Modul-Adresse im Befehl.
- Hardware-Test Funk-Teilnehmer mit ESP32_ESP-NOW_CRSF-Link am Empfänger: Kanäle, WM und Lua-Antworten laufen über Funk (fehlendes Lua lag an einem Wackelkontakt der Link-Ader zum Empfänger).

## v5.02 (RC_Common 1.5.1)
- Fehlersuche Funk-Teilnehmer: Lua-Menü erscheint nicht, obwohl Pings ankommen. Reiter „Funk“ zeigt jetzt Gesamtzähler (Antworten in den Funk, gesendet, geschriebene Bytes, verworfen ohne Gegenstelle / Rückkanal aus / Rahmenfehler), Reiter „Debug“ zusätzlich „DEVICE_INFO gesendet“.
- Fix: Eine in der Web-UI geänderte Modul-Adresse gilt sofort auch als CRSF-Geräteadresse (Lua, WM-Befehle an 0xC0 + Adresse) und im Funk-Ping. Vorher erst nach einem Neustart, über Lua ging es schon sofort.

## v5.01 (RC_Common 1.5.0)
- Neu: **Funk** (ESP-NOW, aus der Funk-Brücke v0.1.9). Module ohne Kabel zum Empfänger bekommen CRSF per Funk. RC-System 5 = „CRSF + Funk senden (Zentrale)“: das Modul am Empfänger funkt alles vom Kabel weiter. RC-System 6 = „CRSF aus Funk (Teilnehmer)“: Kanäle, Lua und Telemetrie laufen über Funk, UART A bleibt frei. Auf Basis/TXRX wie auf C3/S3. Pro Fahrzeug eine Zentrale und bis zu 8 Teilnehmer, eine Funk-Brücke kann an jeder Seite stehen. Noch nicht auf Hardware getestet.
- Einstellungen: Fahrzeug-Kennung (1–255), Funkkanal (1–13), Sendeleistung (2–20 dBm, Vorgabe 20), bei der Zentrale „Kanäle alle“ (Vorgabe 10 ms), beim Teilnehmer „Rückkanal“ (Lua/Telemetrie, Vorgabe an). Web-UI Reiter RC-System, Karte „Funk“, oder Lua-Ordner „Funk“ (Felder 88–95). Wirken nach Neustart. NVS `fkid fkch fkpwr fkrate fkback`.
- Web-UI: neuer Reiter „Funk“ mit Ampel, Gegenstellen (Rolle, CRSF-Adresse, Pakete/s, Verlust, RSSI, Aussetzer) und Zählern, Zeile in der Übersicht. `/api/funk`, `/api/funk/reset`.
- Failsafe wie bei abgezogenem Kabel: ohne Funk-Daten nach 2 s alle Ausgänge aus.
- Zweite Zentrale mit derselben Kennung: gelber Doppelblitz. Gegenstelle mit derselben CRSF-Adresse: blauer Doppelblitz.
- Mit Funk läuft das WLAN auf dem Funkkanal (ein Funkteil für beides).

### v5.00 (RC_Common 1.4.0)
- Eine Firmware für alle Multiswitch-Platinen (Basis, TXRX, C3, S3), ersetzt `MultiSwitch_ESP32_V3/` und `MultiSwitch_ESP32_TXRX/`. Grundlage ist RC-Multiswitch v4.11 (abgezweigt von V3 v3.12).
- Platine Basis oder TXRX wählbar: Web-UI Reiter RC-System, Karte „Platine“, oder Lua Global > „Platine (Neustart)“ (Feld 87). Vorgabe Basis, wirkt nach Neustart.
- Gespeicherte Einstellungen aus v3.17 bleiben erhalten (NVS `msw`). TXRX-Platine: nach dem Update einmal „TXRX“ wählen und neu starten.
- Neu gegenüber v3.17 (aus v4.00–v4.11): Status-LED mit dem Farbschema aller Module (hier einfarbig an GPIO2), neues Lua-Menü (Ordner mit Wert, Felder ohne Wirkung ausgeblendet), RC_Common 1.4.0, Werkseinstellung RC-System CRSF bei neuen Modulen.
- Wie bisher: CRSF/SBUS an GPIO16/17, GPIO13 beim Start auf GND = WLAN an. Kein BOOT-Taster (D1 Mini hat nur Reset) und keine UART B/C (keine freien Pins).
- Projektbeschreibungen V3/TXRX v3.12 nach `docs/` verschoben.

## V3 und TXRX (bis v3.17, Ordner entfernt)

### v3.17 (RC_Common 1.3.0)
- Fix: lange Lua-Auswahlfelder (z. B. Ausgang-Quelle mit MKan) kommen Chunk für Chunk, das ELRS-Lua zeigt sie vollständig.
- Ordnernamen zeigen den aktuellen Wert, Felder ohne Wirkung werden ausgeblendet (Feld-IDs bleiben).
- Fix: Lua-Feld „Version“ zeigt die aktuelle Version.

### v3.16
- Lua: „PWM Festwert“ bleibt bei MWprop ein gesperrtes Zahlenfeld statt Info-Feld.

### v3.15 (RC_Common 1.2.0)
- Neu: Einstellungs-Backup im Flash (Tab WLAN), automatisch vor Import und Firmware-Update. Braucht ein Partitionsschema mit SPIFFS.

### v3.14 (RC_Common 1.0.0)
- Gemeinsame Basis RC_Common unter `src/RC_Common/` (CRSF-Bibliothek 1.1.0, Lua-Menü als Tabelle, NVS, WLAN-Failsafe, Status-LED, OTA). `src/CRSF_ESP32/` entfällt.
- Fix: SBUS-Zeitlimit 10 s, danach Ausgänge aus.
- Status-LED (GPIO 2) mit den gemeinsamen Mustern.
- NVS: gemeinsame Schlüssel (`wip madr wfauto wftmo wfalways`), alte Werte werden einmalig übernommen.

### v3.13
- CRSF-Code als gemeinsame Bibliothek `src/CRSF_ESP32/` (v1.0.0).
- Fixes laut CRSF-Spezifikation: Parser verliert keine Frames mehr, Link-Statistik, Command-CRC (0xBA) und FOLDER-Eintrag korrigiert.

### v3.12
- Fix: CRSF „Parameter Version Number“ im DEVICE_INFO enthält die Firmware-Version (vorher fest 0), übernommen aus v2.03.

### v3.11 (nur TXRX)
- Neue Ausgangs-Pins für die Platine Multiswitch_TXRX: `{27,25,5,23,19,18,26,33}` statt `{18,19,21,22,23,25,26,27}`. Sonst identisch zu v3.10.

### v3.10
- Bis zu 3 Konfigurationen (Kanal-Quelle → Blink/PWM) je Ausgang, Priorität Konfig 1 > 2 > 3. Konfig 2/3 nur in der Web-UI.
- NVS: 6 neue Schlüssel je Ausgang (`ak2_x/pw2_x/mo2_x/ak3_x/pw3_x/mo3_x`), fehlend = ungenutzt.

### v3.00
- Eigenständiger Zweig, abgezweigt von V2 v2.02.
- MKan-Gruppen: 2 zusätzliche 8-Bit-Kanalquellen MKan1/MKan2 (Ausgang_Kanal 80–95). Bei CRSF über 2 Gruppenadressen, bei SBUS über 2 feste SBUS-Kanäle.
- Web-UI: Karte „MKan-Gruppen“, Lua: Ausgang-Quelle um MKan1/MKan2 erweitert.
- NVS: neue Schlüssel `gadr0/1`, `gch0/1`, `gmod0/1` (Vorgabe: alle Gruppen aus).

## V2 (bis v2.08, Ordner entfernt, Release V2.08)

### v2.08 (RC_Common 1.3.0)
- Fix: lange Lua-Auswahlfelder kommen vollständig an (Chunk-Fix). Ordner zeigen ihren Wert, Felder ohne Wirkung werden ausgeblendet.
- Fix: Lua-Feld „Version“ zeigt die aktuelle Version.

### v2.07
- Lua: „PWM Festwert“ bleibt bei MWprop ein gesperrtes Zahlenfeld statt Info-Feld.

### v2.06 (RC_Common 1.2.0)
- Neu: Einstellungs-Backup im Flash, automatisch vor Import und Firmware-Update.

### v2.05 (RC_Common 1.0.0)
- Gemeinsame Basis RC_Common (wie V3 v3.14). Fix: SBUS-Zeitlimit 10 s. Status-LED mit gemeinsamen Mustern, gemeinsame NVS-Schlüssel.

### v2.04
- CRSF-Code als gemeinsame Bibliothek `src/CRSF_ESP32/` mit den Fixes laut Spezifikation (wie V3 v3.13).

### v2.03
- Fix: CRSF „Parameter Version Number“ im DEVICE_INFO enthält die Firmware-Version (übernommen aus ESP32-RC-Sound v7.18).

### v2.02
- Neu: „WLAN dauerhaft aktiv“ (Vorgabe an, wirkt ab dem nächsten Neustart).
- Neu: Lua-Ordner „WLAN“ (Felder 77–80: Auto-Failsafe, Timeout, Dauerhaft an), neu angehängt, Felder 0–76 unverändert.

### v2.01
- „Auto bei Signalverlust“ (WLAN-Auto-Failsafe) ab Werk an.

### v2.00
- Übernahmen aus dem Soundmodul ESP32-RC-Sound v7: CRSF-Diagnosezähler im Debug-Tab, BUS_OK an gültige Frames gekoppelt, CRC-Fehler gezählt statt einzeln ausgegeben, DEVICE_INFO-Prüfung, Zieladressen-Prüfung bei Commands.
- Neu: Konfiguration als JSON exportieren/importieren, WLAN-Auto-Failsafe mit „WLAN jetzt ein/aus“, Firmware-Update per WLAN (OTA).
- Fix nach erstem Test: Absturz mit Bootloop, wenn der AP beim Booten aus war (`WiFi.mode(WIFI_AP)` in `webui_init()`).

### v1.42
- Mehrere Module am selben Empfänger: CRSF-Geräteadresse 0xC0 + Moduladresse statt fest 0xC8, Antwort auf Ping im eigenen Zeitschlitz (übernommen aus Soundmodul v1.24). Braucht ExpressLRS ab 4.x.

### v1.41
- CRSF-Fixes (CRC im Parser, `init_crsf()` mit übergebenem Port, `send_command()`), robustere Web-API, NVS-Schreiben gebündelt.

### v0.14
- MWprop aus ESP32-RC-Sound: PWM einzelner Ausgänge über einen CRSF-Kanal.
- NVS nur bei Änderung speichern, CRSF-Einkanal-Timeout 2000 ms.
