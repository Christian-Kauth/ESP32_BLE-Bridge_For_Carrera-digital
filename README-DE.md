# Carrera ESP32 BLE-UART-Bridge v2

Inoffizieller Bluetooth-Low-Energy-Adapter für Carrera Digital 132/124,
Control Unit 30352. Ziel: die PC-UNIT-Schnittstelle kabellos mit RaceHubOS
1.37.0 verbinden. Die Firmware ist eigenständig, basiert auf dem in deinem
RaceHubOS-Quellcode implementierten GATT-Protokoll und ist kein offizieller
Carrera AppConnect.

## Hardware

- ESP32 DevKit V4 mit klassischem ESP32-WROOM-32.
- Zwei Kanäle eines geeigneten 3,3-V-/5-V-Logikpegelwandlers.
- Drei verifizierte Signalanschlüsse der Carrera-PC-UNIT-Buchse (TX, RX, GND).
  Verwende dieselben drei Signaladern, mit denen der FT232 bereits funktioniert.
- USB-Kabel zum Flashen und USB-Netzteil/Powerbank für den späteren kabellosen Betrieb.

**Wichtig:** Die physische Pinbelegung der PC-UNIT-Buchse wurde nicht vor Ort
gemessen. Verlasse dich deshalb auf die bereits funktionierende Verkabelung des
FT232, nicht auf eine möglicherweise gespiegelte Steckerzeichnung. Die
PC-UNIT-Buchse führt auch eine höhere Versorgungsspannung (Digital 132 ca. 14,8 V,
Digital 124 ca. 18 V). Diese darf keinesfalls zum ESP32, Pegelwandler oder zu
einem UART-Signal geführt werden. ESP32-GPIOs sind nicht 5-V-tolerant.

GPIO25 (RX) und GPIO26 (TX) sind die in deinem Aufbau bestätigten UART-Pins.
Die vorherigen GPIO16/17 werden nicht mehr verwendet.

## Anschluss

Schalte die Control Unit aus und trenne den bisherigen USB-UART-Adapter
vollständig von der CU, bevor du den neuen ESP32 anschließt.

    Carrera CU         Levelshifter                 ESP32 DevKit V4
    (5-V-UART)           HV    LV                   (3,3-V-UART)

    TX (Ausgang)  -----> HV1   LV1  -------------> GPIO25 (RX2)
    RX (Eingang)  <----- HV2   LV2  <------------- GPIO26 (TX2)

    GND           ------ GND -- GND -------------- GND
                         HV  <--- geregelte 5 V
                               LV  <------------- 3V3

Der Kanal HV1/LV1 befördert die CU-Daten zum ESP32, HV2/LV2 die ESP-Daten
zur CU. Alle Masseanschlüsse müssen verbunden sein.

    Pegelwandler HV = 5-V-Referenz der vom USB gespeisten Elektronik
    Pegelwandler LV = ESP32-Pin 3V3

Falls dein DevKit bei USB-Versorgung einen 5V/VIN-Pin mit nachgemessenen
ca. 5 V bereitstellt, kann dieser als HV-Referenz dienen. Andernfalls verwende
eine geeignete geregelte 5-V-Quelle für den Wandler mit gemeinsamer Masse.
Verbinde keine Versorgungspins der CU mit dem DevKit. Versorge das DevKit
für diesen ersten Aufbau separat über USB. Es wird kein FT232 mehr zwischen
CU und ESP32 benötigt.

## VS Code / PlatformIO

1. ZIP entpacken und den enthaltenen Projektordner
   Carrera-ESP32-BLE-Bridge in VS Code öffnen (Datei > Ordner öffnen).
2. PlatformIO IDE installieren, falls noch nicht vorhanden.
3. ESP32 über USB anschließen, die CU dabei zunächst ausschalten.
4. Über PlatformIO > Project Tasks > esp32dev > General > Build kompilieren.
5. Mit Upload flashen (oder in der PlatformIO-Statusleiste rechts neben dem
   Build-Häkchen den Upload-Pfeil nutzen).
6. Monitor öffnen und die CU einschalten. Ein Reset am ESP32 (EN-Taste) startet
   den Firmwaretest erneut. Alternativ im Monitor v und Enter senden, solange
   kein BLE-Client verbunden ist.

   Monitor: 115200 baud. UART zur Control Unit: 19200 baud, 8N1.

Terminalalternative in der PlatformIO-Umgebung:

    pio run
    pio run -t upload
    pio device monitor -b 115200

Beispielausgabe bei erfolgreicher CU-Abfrage (Firmware nur als Beispiel):

    === Carrera ESP32 BLE-UART bridge v2 ===
    [UART] 19200 baud, 8N1, RX GPIO25, TX GPIO26
    [USB] Type v to recheck CU firmware (BLE disconnected); a for BLE status.
    [CU TX] "0$
    [CU] Firmware: 8339 (UART OK)
    [BLE] Advertising payload confirmed (GAP status=0)
    [BLE] Scan response confirmed (GAP status=0)
    [BLE] Advertising START confirmed (GAP status=0)
    [BLE] Advertising CONFIRMED: Control_Unit | MAC XX:XX:XX:XX:XX:XX

Die Version stammt von deiner CU; sie ist nicht fest vorgegeben. Die Bridge
sendet beim Start nur eine Versionsabfrage. Wenn die CU erst nach dem ESP
eingeschaltet wird, kann die erste Abfrage scheitern; mit v erneut prüfen.
Das BLE-Gerät soll auch bei fehlender UART-Antwort werben. Erst nach gültiger
Firmware-Antwort ist die Verbindung zur CU selbst bestätigt.

Mit v2 werden Advertising-Paket, Scan-Response und Werbestart einzeln vom
BLE-Controller bestätigt. "GAP status=0" bedeutet Erfolg der jeweiligen
Operation, aber noch keinen Nachweis dafür, dass ein Scan das Funksignal
empfängt. Bei Fehlern erscheinen Statuscode oder Timeout. Sende a im Monitor
für die letzten drei BLE-Statuscodes sowie den Verbindungszustand.

## In RaceHubOS verbinden

1. Aktuelle USB-Verbindung in RaceHubOS trennen; FT232 von der CU entfernen.
2. ESP32 anschließen und den erfolgreichen Firmwaretest kontrollieren.
3. Sicherstellen, dass Bluetooth am Ubuntu-PC aktiv ist. Der ESP32 muss sich
   in seiner Bluetooth-Reichweite befinden.
4. RaceHubOS > Einstellungen > Geräte > Suchen.
5. Den neuen Eintrag Control Unit mit der BLE-MAC-Adresse auswählen
   (NICHT den gespeicherten USB-Eintrag /dev/ttyUSB0).
6. Verbinden. Der Monitor zeigt "[BLE] Client connected." RaceHubOS beginnt
   mit Polling; unten sollten die aktuellen CU-Zustände erscheinen.
7. Freies Training starten. Die physische START-Taste der CU funktioniert
   weiterhin. Wie bei der kabelgebundenen Lösung die erste Zieldurchfahrt
   als Referenz abwarten.

Der bereits installierte USB-Patch kann bestehen bleiben; er ist für BLE
nicht erforderlich. Weder WLAN-Zugangsdaten noch eine weitere Änderung am
RaceHubOS-Backend werden für diese Variante benötigt.

Erste Tests mit je einem Fahrzeug und losgelassenen Gasreglern durchführen.
Die Bridge erlaubt normale RaceHubOS-Steuerbefehle (Start, Reset, Speed,
Brake, Fuel usw.), aber keine CU-Firmwareupdates. Sie sendet keine von
RaceHubOS unabhängigen Fahrbefehle.

## Bluetooth und Sicherheit

Die Adapterkennung Control_Unit ist absichtlich identisch mit der von
RaceHubOS erwarteten Gerätekennung. Es handelt sich dennoch um einen
Eigenbau. Es ist nur ein BLE-Client gleichzeitig vorgesehen. Die
Benachrichtigungs-Characteristic benutzt das übliche CCCD (0x2902).
Keine Bluetooth-Kopplung/Passworteingabe erforderlich. Wie beim üblichen
AppConnect-Protokoll sind die Befehle in diesem ersten Aufbau nicht
durch eine individuelle Authentifizierung geschützt: Betreibe den
Adapter nur im vertrauten Umfeld und schalte ihn bei Nichtgebrauch aus.
Bei einem BLE-Abbruch beginnt das Advertising erneut; RaceHubOS kann wieder
verbinden. Der Adapter stoppt Fahrzeuge bei Verbindungsverlust nicht
automatisch; bei Bedarf die Control Unit physisch bedienen.

## Fehlersuche

| Monitor / RaceHubOS | Nächster Schritt |
| --- | --- |
| No valid firmware reply; RX bytes: 0 | GPIO25/26, gekreuzte TX/RX-Verbindung, CU-Stromversorgung, gemeinsame Masse und Pegel prüfen |
| RX bytes > 0, aber keine gültige Version | Signalpegel, Masse und Anschluss prüfen; die laufende FT232-Verbindung ist die Referenz |
| CU Firmware: ... (UART OK), aber kein Gerät im RaceHubOS-Scan | BLE am Ubuntu-PC prüfen und Geräte erneut suchen; ESP32 nah am PC betreiben |
| BLE verbunden, CU-Kommandos laufen in Timeout | CU-UART und Monitorprotokoll prüfen; ggf. BLE-Verbindung trennen und v senden |
| PIO Upload scheitert | USB-Datenkabel, Port und Rechte prüfen; bei Bedarf BOOT beim Verbindungsaufbau gedrückt halten |

Ubuntu-Diagnose:

    bluetoothctl show
    bluetoothctl --timeout 15 scan on
    bluetoothctl scan off

Auf dem Handy mit einem BLE-Scanner wie nRF Connect for Mobile nach
Control_Unit suchen; normale Bluetooth-Einstellungen sind dafür nicht immer
geeignet. Nicht koppeln, sondern zunächst nur scannen.

Wenn nötig, vor dem eigenen Scan den Scan in RaceHubOS beenden. Im
RaceHubOS-Ausgabeterminal sind auch Fehler des BLE-Backends sichtbar. Wenn das
Linux-Backend keine BLE-Rechte hat, zunächst den konkreten Fehler prüfen.

## Protokoll und Projektaufbau

    packages/backend/src/services/ble.js (RaceHubOS)
              ⇅ BLE GATT
    ESP32: write/write-no-response -> FIFO -> UART2
           notify <- UART2 Antwort <- Prüfsummenprüfung
              ⇅ 19200 baud, 8N1
    Carrera CU 30352

    Name:       Control_Unit
    Service:    39df7777-b1b4-b90b-57f1-7144ae4e4a6a
    Write:      39df8888-b1b4-b90b-57f1-7144ae4e4a6a
    Notify:     39df9999-b1b4-b90b-57f1-7144ae4e4a6a

RaceHubOS sendet die logischen Befehlsdaten ohne UART-Start-/Endzeichen.
Die Bridge rahmt jeden UART-Befehl mit ASCII 0x22 (Anführungszeichen) und
0x24 (Dollarzeichen). Eine Antwort wird vollständig bis Dollar oder Hash
eingelesen; die BLE-Benachrichtigung enthält das Antworttelegramm samt
Befehlsbuchstaben, jedoch ohne Endzeichen. Genau diese Form verarbeitet der
vorhandene BLE-Parser von RaceHubOS direkt. Der UART-Treiber prüft Version,
Status- und Timertelegramme (Länge und Prüfsumme). ACKs werden weitergereicht,
nicht erfunden. Bei Timeout wird kein falscher Erfolg zurückgemeldet.

    platformio.ini             Board, Toolchain, Pins, Monitor
    src/main.cpp               BLE-Server, UART2, Queue, Firmwaretest
    include/bridge_protocol.h  UART-Framing, Prüfsummen, Streamdecoder
    tests/protocol_test.cpp     Host-Test ohne ESP32 oder CU

Für ausführliche UART-Polling-Logs BRIDGE_VERBOSE_POLL im platformio.ini
auf 1 setzen und erneut flashen. Normalerweise ist es 0, damit der Monitor
nicht durch Statusabfragen überflutet wird.

Hostseitiger Test (optional, Linux mit g++):

    g++ -std=c++11 -Wall -Wextra -Werror -Iinclude tests/protocol_test.cpp -o protocol_test
    ./protocol_test

Referenzen: der bereitgestellte RaceHubOS-Quellcode (services/ble.js,
services/protocol.js), https://github.com/tkem/carreralib und
https://www.redlichelectronics.de/pc-unit.html.

Build-Verifikation: PlatformIO Core 6.2.0, espressif32 6.10.0, Board esp32dev,
Arduino-ESP32 2.x: erfolgreich kompiliert. RAM: 39.132 B (11,9 %), Flash:
1.131.045 B (86,3 % der Standard-App-Partition). Der C++-Hosttest für UART-Telegramme, Prüfsummen, ACKs
und fragmentierte Antworten war erfolgreich. Hardware- und BLE-Funktest
der Version 2 stehen noch aus.

Dieses Projekt ist für RaceHubOS 1.37.0 und den klassischen ESP32 ausgelegt.
Ein eigener Test mit deiner physischen CU und deinem ESP32 ist erforderlich;
andere Rennprogramme und andere ESP32-Chips wurden nicht verifiziert.
