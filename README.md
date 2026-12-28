# 🏁 Carrera ESP32 BLE Bridge V3

**DIY Bluetooth Low Energy adapter for Carrera Digital 132/124 and RaceHubOS.**

Ein selbst gebauter, kabelloser Adapter für die Carrera Control Unit (30352). Ein ESP32 DevKit V4 verbindet die PC-UNIT-Schnittstelle der Rennbahn über Bluetooth Low Energy (BLE) mit [RaceHubOS](https://github.com/AnselmeSDR/RaceHubOS).

Die Firmware stellt die von RaceHubOS erwartete BLE-GATT-Schnittstelle bereit und übersetzt die Kommunikation auf die serielle UART-Schnittstelle der Carrera Control Unit. Ein offizieller Carrera AppConnect-Adapter und eine WLAN-Konfiguration sind dafür nicht erforderlich.

> **V3 — neu:** RGBW-Status-LED an GPIO18. V3 wurde kompiliert und die Protokoll- sowie LED-Zustandstests wurden bestanden; ein physischer LED-Test steht noch aus. Die zugrunde liegende V2-BLE-/UART-Verbindung wurde mit Carrera Digital 132 CU 30352 (Firmware 8339), ESP32 DevKit V4, RaceHubOS 1.37.0 und Ubuntu 26.04 erfolgreich getestet. Digital 124 wurde mit diesem Aufbau noch nicht separat getestet.

Die Versionshistorie und Änderungen zur vorherigen Version findest du im [CHANGELOG.md](CHANGELOG.md).

## ✨ Features

- Kabellose Verbindung zwischen RaceHubOS und Carrera Control Unit über BLE.
- Bidirektionale Kommunikation über UART2 mit 19200 Baud.
- Weiterleitung der CU-Telegramme für Live-Rundenzeiten, Rennstatus und unterstützte Kontrollbefehle.
- Firmware-Versionsabfrage und UART-Diagnose beim Start.
- Validierung von Versions-, Status- und Timertelegrammen sowie Prüfungen der unterstützten Befehle.
- Separate Bestätigung der Advertising-Konfiguration und des BLE-Starts.
- Erneutes Advertising nach Verbindungsverlust.
- RGBW-NeoPixel für Firmware-, BLE- und Datentransferstatus (GPIO18, Version 3).
- Kompilierung und Flashen mit VS Code / PlatformIO.

Die eigentliche Rennverwaltung, Rundenzeitberechnung, Speicherung und Anzeige übernimmt RaceHubOS. Die Firmware ist eine Kommunikations-Bridge, kein eigenständiges Rennmanagementsystem.

## 📸 Hardware Gallery

### Finished BLE Bridge

<p align="center">
  <img src="docs/images/Closed.jpg" width="42%" alt="Finished ESP32 BLE Bridge">
  <img src="docs/images/Connected.jpg" width="42%" alt="BLE Bridge connected to Carrera Control Unit">
</p>

### Internal Electronics & Assembly

<p align="center">
  <img src="docs/images/Circuit.jpg" width="42%" alt="Internal electronics and wiring">
  <img src="docs/images/Assembled.jpg" width="42%" alt="Assembled ESP32 inside the enclosure">
</p>

### 3D-Printed PC-UNIT Connector

<p align="center">
  <img src="docs/images/3D-Printed-Plug.jpg" width="40%" alt="Custom 3D-printed Carrera connector">
</p>

## 🖨️ 3D-Druckdateien

Das Projekt verfügt über ein 3D-gedrucktes Gehäuse sowie
einen selbst gefertigten Stecker für die Carrera PC-UNIT-Schnittstelle.

### STL-Dateien

| Bauteil | Datei |
| --- | --- |
| Gehäuse | [obj_2_Box.stl](hardware/stl/obj_2_Box.stlobj_2_Box.stl) |
| Gehäusedeckel | [obj_3_Lid.stl](hardware/stl/obj_3_Lid.stl) |
| PC-UNIT-Stecker | [PS2-Stecker.stl](hardware/stl/PS2-Stecker.stl) |
| Steckerhülse | [PS2-Hülse.stl](hardware/stl/PS2-H%C3%BClse.stl) |

## 🔧 Benötigte Hardware

| Bauteil | Beschreibung |
| --- | --- |
| ESP32 DevKit V4 | Klassischer ESP32 (ESP32-WROOM-32), PlatformIO-Board `esp32dev` |
| Logikpegelwandler | Zwei geeignete Kanäle zwischen den jeweiligen UART-Signalpegeln (z. B. 5 V und 3,3 V) |
| Carrera Control Unit | Digital 132/124, CU 30352 mit PC-UNIT-Schnittstelle |
| Verbindungskabel | Verifizierte CU-Signalanschlüsse TX, RX und GND |
| USB-Datenkabel | Stromversorgung und Programmierung des ESP32 |
| USB-Netzteil oder Powerbank | Optionale getrennte Versorgung für den kabellosen Betrieb |
| RGBW-NeoPixel | Ein SK6812-kompatibler 800-kHz-Pixel, standardmäßig GRBW, Data-In GPIO18 |

## 🔌 Verdrahtung

```text
RaceHubOS / PC                       ESP32 DevKit V4
┌───────────────┐     BLE GATT      ┌───────────────┐
│   Live Timing │ ◄────────────────►│   BLE Server  │
└───────────────┘                    └───────┬───────┘
                                           │ UART2
                                   ┌───────┴───────┐
                                   │  Levelshifter │
                                   └───────┬───────┘
                                           │ PC-UNIT
                                   ┌───────┴───────┐
                                   │  Carrera CU   │
                                   └───────────────┘
```

### UART-Pinbelegung

Die folgenden Pins wurden im funktionierenden Aufbau verwendet:

| Carrera Control Unit | HV-Seite | LV-Seite | ESP32 DevKit V4 |
| --- | --- | --- | --- |
| TX (Ausgang) | HV1 | LV1 | **GPIO25 – RX2** |
| RX (Eingang) | HV2 | LV2 | **GPIO26 – TX2** |
| GND | GND | GND | GND |

Bei einem verifizierten 5-V-UART-Anschluss:

```text
Carrera CU             Levelshifter             ESP32
TX (Ausgang) ────────► HV1     LV1 ────────────► GPIO25 (RX)
RX (Eingang) ◄──────── HV2     LV2 ◄──────────── GPIO26 (TX)
GND ────────────────── GND ─── GND ───────────── GND
                       HV      LV
                       ▲       ▲
               geregelte 5 V  3V3 (ESP32)
```

HV benötigt eine zum CU-Signalpegel passende, geregelte Referenzspannung; LV wird mit 3,3 V vom ESP32 verbunden. Wenn der USB-versorgte DevKit einen nachgemessenen 5-V-/VIN-Ausgang bereitstellt, kann dieser als HV-Referenz dienen. Alle Masseanschlüsse müssen verbunden sein.

> [!WARNING]
> **Keine Versorgungsspannung aus der Carrera-PC-UNIT-Buchse direkt an den ESP32 anschließen!** Die Buchse kann eine höhere Versorgungsspannung führen, und die GPIOs des ESP32 sind nicht 5-V-tolerant. Die obige Tabelle beschreibt Signale, keine mechanische Pinbelegung der Buchse. Pinbelegung und Signalpegel vor dem Anschluss verifizieren. CU ausschalten und den vorherigen USB-UART-Adapter vollständig trennen, bevor die Bridge angeschlossen wird. Den ESP32 zunächst separat über USB versorgen.

### UART-Einstellungen

| Parameter | Wert |
| --- | --- |
| Baudrate | 19200 Baud |
| Datenformat | 8N1 |
| Flusssteuerung | Keine |
| RX | GPIO25 |
| TX | GPIO26 |
| USB-Serial-Monitor | 115200 Baud |

## 💡 RGBW-Status-LED (V3)

| LED | Zustand |
| --- | --- |
| Rot blinkend (500 ms an / 500 ms aus) | Noch keine gültige CU-Firmwareantwort bzw. Versionsabfrage fehlgeschlagen |
| Blau blinkend (500 ms an / 500 ms aus) | CU-Firmware gültig, BLE-Advertising bestätigt, bereit zur Verbindung |
| Blau dauerhaft | BLE-Client verbunden, keine aktuelle UART-Aktivität |
| Blau schnell blinkend (75 ms an / 75 ms aus) | Laufende Befehle oder gültige Antworten im BLE-UART-Datenaustausch |

Rot hat Vorrang. Die LED erlischt kurz, wenn bei gültiger CU-Firmware das Advertising noch nicht bestätigt ist oder nach Verbindungsverlust neu startet. Nach fehlgeschlagener Versionsabfrage `v` bei getrennter BLE-Verbindung senden; auch eine gültige Versionsantwort auf eine RaceHubOS-Abfrage hebt den roten Zustand auf. Die Aktivitätsanzeige bleibt nach einem Paket 300 ms aktiv. Bei kontinuierlichem Polling blinkt sie schnell, ohne dass jedes Paket die Blinkphase neu startet. Ausschließlich der letzte Firmware-Versionsprüfstatus entscheidet über rot; die LED ist kein Fail-Safe für die Bahn.

### NeoPixel-Anschluss

- GPIO18 → DIN (nicht DOUT) des RGBW-Pixels; die Datenleitung bei einem 5-V-Pixel über einen geeigneten 3,3→5-V-Levelshifter und ggf. 330-Ω-Serienwiderstand nahe DIN führen.
- GND → gemeinsame Masse.
- VCC an die laut Datenblatt passende geregelte Versorgung, nicht direkt an die CU-Versorgung oder GPIO18.
- Ein einzelner RGBW-Pixel mit SK6812-kompatiblen Signalzeiten wird vorausgesetzt. Die Weiß-LED bleibt aus.

V3 nutzt die RMT-Hardware des vorhandenen ESP32-Frameworks. Es ist keine zusätzliche NeoPixel-Bibliothek nötig. Die RMT-Ausgabe läuft asynchron und es werden nur Farbänderungen gesendet. Blinkmuster selbst benötigen keine zusätzlichen `delay()`-Aufrufe.

In `platformio.ini` kann `STATUS_LED_BRIGHTNESS` von 1 bis 255 eingestellt werden (Standard 40). Falls Rot und Grün vertauscht sind, `STATUS_LED_GRBW=0` für RGBW statt GRBW versuchen. Bei abweichendem Pixelmodell kann eine andere Farbfolge oder ein anderes Timing erforderlich sein.

## 🚀 Firmware installieren

1. Dieses GitHub-Repository über **Code → Download ZIP** herunterladen oder mit Git klonen.
2. Den Projektordner mit `platformio.ini` in VS Code öffnen.
3. Die Erweiterung **PlatformIO IDE** installieren.
4. Den ESP32 über ein USB-Datenkabel anschließen. Die CU zunächst ausschalten.
5. In PlatformIO **Build** und anschließend **Upload** ausführen.
6. Den Serial Monitor mit 115200 Baud öffnen, die CU einschalten und mit der EN-Taste einen Reset auslösen.

### PlatformIO-Konfiguration

```ini
[env:esp32dev]
platform = espressif32@6.10.0
board = esp32dev
framework = arduino
monitor_speed = 115200
upload_speed = 460800
build_flags =
    -D CARRERA_RX_PIN=25
    -D CARRERA_TX_PIN=26
    -D BRIDGE_VERBOSE_POLL=0
    -D CORE_DEBUG_LEVEL=1
    -D STATUS_LED_PIN=18
    -D STATUS_LED_BRIGHTNESS=40
    -D STATUS_LED_GRBW=1
```

Die Bibliotheken für Bluetooth LE sind im verwendeten Arduino-ESP32-Framework enthalten. Es wird keine zusätzliche BLE-Bibliothek benötigt. Die Plattformversion ist für einen reproduzierbaren Build festgelegt.

### Alternativ über das Terminal

Im PlatformIO-Terminal des Projektordners:

```bash
pio run
pio run -t upload
pio device monitor -b 115200
```

## 📋 Beispielausgabe im Serial Monitor

```text
=== Carrera ESP32 BLE-UART bridge v3 ===
[LED] RGBW status pixel on GPIO18 (GRBW, brightness 40)
[UART] 19200 baud, 8N1, RX GPIO25, TX GPIO26
[USB] Type v to recheck CU firmware (BLE disconnected); a for BLE status.
[CU TX] "0$
[CU] Firmware: 8339 (UART OK)
[BLE] Advertising payload confirmed (GAP status=0)
[BLE] Scan response confirmed (GAP status=0)
[BLE] Advertising START confirmed (GAP status=0)
[BLE] Advertising CONFIRMED: Control_Unit | MAC XX:XX:XX:XX:XX:XX
```

`8339` ist die Firmwareversion der getesteten CU, kein fest vorgegebener Wert. Die MAC-Adresse hängt vom ESP32 ab.

**Serielle Diagnosebefehle:**

| Eingabe | Beschreibung |
| --- | --- |
| `v` | CU-Firmware erneut abfragen (nur bei getrennter BLE-Verbindung) |
| `a` | BLE-Verbindungszustand und letzte Advertising-Statuscodes anzeigen |

Mit `BRIDGE_VERBOSE_POLL=1` in `platformio.ini` können nach erneutem Flashen zusätzliche UART-Polling-Ausgaben aktiviert werden.

## 📡 Mit RaceHubOS verbinden

Die Bridge nutzt die bestehende BLE-Unterstützung von **RaceHubOS 1.37.0**. Der zusätzliche USB-UART-Patch in unserem RaceHubOS-Fork ist für BLE nicht erforderlich und kann parallel installiert bleiben.

1. Eine ggf. aktive CU-USB-Verbindung in RaceHubOS trennen und den USB-TTL-Adapter von der CU entfernen.
2. CU und ESP32 einschalten und den erfolgreichen UART-Firmwaretest kontrollieren.
3. RaceHubOS starten und im Browser öffnen (standardmäßig http://localhost:3000).
4. Unter **Einstellungen → Control Unit** nach Geräten suchen.
5. Den BLE-Eintrag **Control Unit** (gesendeter BLE-Name: `Control_Unit`) auswählen und verbinden.
6. Im ESP32-Monitor sollte `[BLE] Client connected.` erscheinen.
7. Fahrer und Fahrzeuge zuordnen und ein freies Training starten. Nach der Referenzdurchfahrt werden die Rundenzeiten in RaceHubOS erfasst.

Eine manuelle Bluetooth-Kopplung ist nicht erforderlich. Der Adapter ist für einen BLE-Client gleichzeitig vorgesehen. Schließe eine bestehende Verbindung zu einer Scanner-App, bevor RaceHubOS zugreift.

### ⚠️ Wichtig für Ubuntu / Linux

In unserem Test wurde der ESP32 von Smartphone und `bluetoothctl` erkannt, aber RaceHubOS konnte ihn zunächst nicht finden. Die Ursache war fehlende Bluetooth-Berechtigung für die Node.js-Bibliothek `@abandonware/noble`:

```text
noble warning: adapter state unauthorized
```

Prüfe zunächst Bluetooth und die Berechtigung:

```bash
bluetoothctl show
rfkill list bluetooth
getcap "$(readlink -f "$(command -v node)")"
```

Wenn die genannte Fehlermeldung auftritt und `getcap` keine bereits gesetzten Capabilities anzeigt, beende RaceHubOS und setze die von Noble dokumentierte Linux-Capability. `setcap` ist unter Ubuntu im Paket `libcap2-bin` enthalten.

```bash
sudo setcap cap_net_raw+eip "$(readlink -f "$(command -v node)")"
getcap "$(readlink -f "$(command -v node)")"
```

Die Ausgabe sollte den Node.js-Pfad und `cap_net_raw=eip` enthalten. Anschließend aus dem RaceHubOS-Projektordner als normaler Benutzer starten:

```bash
NOBLE_HCI_DEVICE_ID=0 NOBLE_REPORT_ALL_HCI_EVENTS=1 npm start
```

`0` entspricht `hci0`; bei mehreren Bluetooth-Adaptern gegebenenfalls anpassen. Dieser Startweg war mit unserem Aufbau erfolgreich.

**Sicherheit:** `cap_net_raw` gilt für alle Programme, die diese Node.js-Binärdatei nutzen, und erlaubt auch Raw-Sockets außerhalb von Bluetooth. Nur bei vertrauenswürdigem Code setzen und bestehende Capabilities nicht blind überschreiben. RaceHubOS nicht als Root starten. Falls zuvor keine anderen Capabilities gesetzt waren, lässt sich die neu erteilte Berechtigung mit `sudo setcap -r "$(readlink -f "$(command -v node)")"` wieder entfernen.

## 🧩 BLE- und Protokolldetails

| GATT-Parameter | Wert |
| --- | --- |
| Local Name | `Control_Unit` |
| Service UUID | `39df7777-b1b4-b90b-57f1-7144ae4e4a6a` |
| Write / Write Without Response | `39df8888-b1b4-b90b-57f1-7144ae4e4a6a` |
| Notify | `39df9999-b1b4-b90b-57f1-7144ae4e4a6a` |
| CCCD | `0x2902` |

RaceHubOS sendet die logischen Befehlsdaten per GATT-Write. Die Bridge stellt die UART-Start-/Endzeichen (`0x22` und `0x24`) wieder her, sendet den Befehl über UART2, verarbeitet die Antwort und liefert das Antworttelegramm mit Befehlskennung ohne UART-Endzeichen per BLE-Notification zurück.

Befehle werden über eine begrenzte Queue verarbeitet. Die Firmware akzeptiert unterstützte normale Rennbefehle und keine CU-Firmwareupdate-Befehle. Ungültige Telegramme und nicht unterstützte Befehle werden verworfen. Es werden keine falschen Antworten erzeugt, wenn die CU nicht antwortet.

Seit V2 prüft die Bridge die Abschlussereignisse der GAP-Operationen für Advertising-Daten, Scan-Response und Werbestart. Status `0` zeigt die erfolgreiche jeweilige Controller-Operation an; der tatsächliche Funkempfang muss mit einem Scanner überprüft werden.

## 🔍 Fehlersuche

| Problem | Lösung |
| --- | --- |
| `No valid firmware reply; RX bytes: 0` | CU einschalten, GPIO25/26, gekreuzte TX/RX-Verbindung, Masse und Pegel prüfen; `v` eingeben |
| UART empfängt Bytes, aber keine gültige Version | Richtigen Signalpegel, 19200 Baud/8N1 und Verkabelung überprüfen |
| ESP32 sendet, aber ist nicht in normalen Handy-Bluetooth-Einstellungen sichtbar | Eine BLE-Scanner-App wie nRF Connect for Mobile verwenden |
| Smartphone findet den ESP32, RaceHubOS nicht | Noble-Berechtigung, HCI-Adapter und Gerätekennung prüfen |
| Advertising `FAILED` oder `TIMEOUT` | Serielle GAP-Fehlerausgabe sowie Boardtyp und Stromversorgung kontrollieren; EN-Reset |
| BLE verbunden, CU-Kommandos laufen in Timeouts | BLE trennen, mit `v` die UART-Kommunikation testen; ggf. ausführliches Polling-Log aktivieren |
| LED zeigt falsche Farben | GRBW/RGBW-Farbfolge und Pixeltyp prüfen |
| LED bleibt aus | DIN, gemeinsame Masse, geregelte Pixelversorgung, Pegelwandler und `[LED]`-Log prüfen |
| Upload schlägt fehl | USB-Datenkabel, Port und serielle Rechte prüfen; ggf. beim Upload BOOT-Taste verwenden |

Ubuntu-BLE-Test im Terminal (RaceHubOS-Scan vorher beenden):

```bash
bluetoothctl --timeout 15 scan le
bluetoothctl devices
```

Nach `Control_Unit` bzw. der MAC-Adresse aus dem ESP32-Monitor suchen. Falls der ESP32 nirgends gefunden wird, die CU und den Levelshifter vollständig abtrennen und den ESP32 allein über USB testen. Die BLE-Initialisierung läuft auch dann, wenn die CU nicht auf die Versionsabfrage antwortet.

## 📁 Projektstruktur

```text
Carrera-ESP32-BLE-Bridge/
├── README.md
├── CHANGELOG.md               # Versionshistorie und Release Notes
├── platformio.ini             # Board, Framework, UART-Pins und Build-Flags
├── src/
│   ├── main.cpp               # BLE-Server, UART2, Queue und Diagnose
│   └── status_led.cpp         # Asynchroner RMT-RGBW-Treiber
├── include/
│   ├── bridge_protocol.h      # UART-Framing, Prüfsummen und Streamdecoder
│   ├── status_led.h           # RGBW-Treiber-Schnittstelle
│   └── status_led_pattern.h   # Nicht blockierende LED-Zustandslogik
└── tests/
    ├── protocol_test.cpp      # Hostseitige Protokolltests
    └── status_led_test.cpp    # LED-Muster-, Aktivitäts- und Überlauftests
```

## 🧪 Tests und Kompatibilität

Der Build mit PlatformIO Core 6.2.0 und `espressif32@6.10.0` wurde erfolgreich abgeschlossen. Statischer RAM der V3: 39.404 Byte (12,0 %); Flash: 1.138.565 Byte (86,9 % der Standard-App-Partition). Die C++-Tests für Telegrammrahmen, Prüfsummen, ACKs, fragmentierte Antworten sowie die LED-Zustandslogik wurden bestanden.

Host-Test unter Linux mit `g++`, aus dem Firmwareprojektordner:

```bash
g++ -std=c++11 -Wall -Wextra -Werror -Iinclude tests/protocol_test.cpp -o protocol_test
./protocol_test
g++ -std=c++11 -Wall -Wextra -Werror -Iinclude tests/status_led_test.cpp -o status_led_test
./status_led_test
```

Die V2-Firmware wurde mit echter Carrera-CU 30352 und RaceHubOS erfolgreich per Bluetooth verbunden. V3 baut auf derselben BLE-/UART-Logik auf; die RGBW-LED muss noch am realen Aufbau getestet werden. Andere ESP32-Varianten (z. B. S3, C3), andere Rennsoftware und weitere CU-Versionen sind noch nicht verifiziert.

## 🔐 Sicherheit und Grenzen

Die Bridge ist kein offizieller Carrera AppConnect-Adapter. Auch in Version 3 gibt es keine individuelle BLE-Authentifizierung und keinen automatischen Fahrzeugstopp bei Verbindungsverlust. Nur im vertrauenswürdigen Umfeld betreiben und bei Nichtgebrauch ausschalten. Erste Tests mit freier Strecke, losgelassenen Gasreglern und jederzeit erreichbarer physischer CU durchführen.

Keine CU-Firmwareupdates über die Bridge durchführen. Für Stromversorgung aus der Bahn wäre eine separate, geeignete und abgesicherte Versorgungsschaltung nötig; die aktuelle USB-Versorgung kann getrennt bleiben.

## 🔭 Ideen für weitere Versionen

- [ ] 3D-gedrucktes Gehäuse für ESP32 und Levelshifter
- [x] RGBW-Status-LED für UART und BLE an GPIO18
- [ ] Geeignete integrierte Spannungsversorgung mit Schutzbeschaltung
- [ ] Weitere Hardware- und Software-Kompatibilitätstests

## 🙏 Credits und Referenzen

- [RaceHubOS – Anselme Schneider und Romain Danna](https://github.com/AnselmeSDR/RaceHubOS) — Rennmanagement und dokumentierte BLE-Schnittstelle
- [carreralib – Thomas Kemmer](https://github.com/tkem/carreralib) — technische Referenz für das Carrera-Protokoll
- [PC-UNIT-Schnittstelle – Redlich Electronics](https://www.redlichelectronics.de/pc-unit.html)
- [PlatformIO](https://platformio.org/) und [Arduino-ESP32](https://github.com/espressif/arduino-esp32) — Toolchain und Framework
- [Noble](https://github.com/abandonware/noble) — Bluetooth-Bibliothek auf dem RaceHubOS-PC
- [ESP-IDF RMT](https://docs.espressif.com/projects/esp-idf/en/v4.4.6/esp32/api-reference/peripherals/rmt.html) und [NeoPixel-Hardwarehinweise](https://learn.adafruit.com/adafruit-neopixel-uberguide/best-practices/)

## 📄 Lizenz

Für die eigenständige ESP32-Firmware ist in den vorliegenden Projektdateien noch keine ausdrückliche Lizenz festgelegt. Vor einer öffentlichen Weiterverteilung bitte eine passende `LICENSE`-Datei ergänzen. Das separate RaceHubOS-Projekt steht unter AGPL-3.0-or-later; die Lizenz- und Urheberrechtshinweise verwendeter Bibliotheken bleiben zu beachten.

Dieses Projekt steht in keiner offiziellen Verbindung zu Carrera. Die Markenbezeichnungen dienen ausschließlich der Beschreibung der Kompatibilität.

**Viel Spaß beim kabellosen Slotcar-Racing! 🏎️🏁**
