# Changelog

Alle relevanten Änderungen an der Carrera ESP32 BLE Bridge werden hier dokumentiert.

## [3.0.0] – 2026-12-28

### Added

- RGBW-Status-LED (ein SK6812-kompatibler NeoPixel) an GPIO18.
- Rotes langsames Blinken bei fehlender oder ungültiger CU-Firmwareantwort.
- Blaues langsames Blinken bei bestätigtem BLE-Advertising und gültiger CU-Firmwareantwort.
- Blaues Dauerleuchten bei verbundener BLE-Session ohne aktuelle Datenübertragung.
- Schnelles blaues Blinken während des BLE-UART-Datenaustauschs (300 ms Aktivitätsfenster).
- Asynchroner RMT-RGBW-Treiber ohne zusätzliche NeoPixel-Bibliothek.
- Konfigurierbare Helligkeit, LED-Pin und GRBW/RGBW-Farbfolge über `platformio.ini`.
- Hostseitige Tests für Zustandsprioritäten, Blinkphasen, kontinuierlichen Datenverkehr und `millis()`-Überlauf.

### Changed

- Firmwarebanner und Dokumentation auf Version 3 aktualisiert.
- LED-Zustand an gültige Firmwareantworten, Advertising-Bestätigung, BLE-Verbindungsstatus und UART-Aktivität gekoppelt.
- README um Anschluss, Status-Tabelle, Konfiguration, Fehlersuche und technische Testergebnisse erweitert.

### Compatibility

- Keine Änderung am Carrera-UART-Protokoll (19200 Baud, 8N1), an RX GPIO25 / TX GPIO26, am BLE-Namen `Control_Unit` oder an den GATT-UUIDs.
- Keine Änderung am RaceHubOS-Backend erforderlich.
- Bestehendes ESP32-Target: `esp32dev`, Arduino, `espressif32@6.10.0`.
- Ohne angeschlossene LED bleibt die Bridge grundsätzlich verwendbar; bei einem RMT-Initialisierungsfehler wird eine Meldung ausgegeben, der Bridge-Betrieb läuft weiter.

### Validation

- PlatformIO-Build erfolgreich: RAM 39.404 Byte (12,0 %), Flash 1.138.565 Byte (86,9 %).
- Bestehende UART-Protokolltests bestanden.
- Neue LED-Zustandstests bestanden.
- V2 wurde mit echter CU 30352 und RaceHubOS unter Ubuntu 26.04 erfolgreich verbunden. Der physische RGBW-Test und die erneute Hardwarevalidierung von V3 stehen noch aus.

## [2.0.0] – 2026-12-27

- UART-Pins auf RX GPIO25 und TX GPIO26 geändert, nachdem diese Pinbelegung am echten Aufbau bestätigt wurde.
- BLE-Advertising und Scan-Response explizit konfiguriert; GAP-Abschlussereignisse geprüft.
- Serielle BLE-Diagnose (`a`) ergänzt.
- BLE-Verbindung zu RaceHubOS unter Ubuntu 26.04 nach Konfiguration der Noble-Berechtigung erfolgreich verifiziert.

## [1.0.0] – 2026-12-27

- Erste eigenständige ESP32-BLE-UART-Bridge für RaceHubOS und Carrera CU 30352.
- GATT-Write/Notify, Firmwareabfrage, UART-Framing, Prüfsummenvalidierung und Command-Queue implementiert.
- PlatformIO-Projekt und hostseitige Protokolltests bereitgestellt.

> Die Versionsnummern 1.0.0–3.0.0 sind eine vorgeschlagene Git-/Release-Konvention für die bisherigen Firmwarestände V1–V3. Es wurden noch keine Git-Tags oder Releases erstellt.
