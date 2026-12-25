# Prüfung der ersten Firmware-Grundlage

25.12.2026, Entwicklungsversion 0.1.0-dev. Kein Release und keine Geräteinstallation.
Der zugehörige Quellstand ist der Commit dieses Dokuments bzw. der im privaten
Integrationsrepository ausdrücklich gebundene Commit. CI-Ergebnisse stehen am PR.

## Host und Simulation

`bash tools/test.sh`: C++17 mit Clang, -Wall/-Wextra/-Werror/-pedantic und
AddressSanitizer/UndefinedBehaviorSanitizer erfolgreich. Geprüft: ausschließlich
FC03-Requests, Mengen-/Adressgrenzen, ungültige Geräte-IDs, jede Zweiteilung
einer Antwort, Einzelbyte-Fragmente, Transaktions-/Geräte-/Protokoll-ID,
Byteanzahl, Exception und Überlänge. Die übernommene OTA-Policy wurde auf die
eigene Quelle angepasst; fremdes Projekt, HTTP und falsches Profil werden
abgewiesen. Die Policy ist noch nicht an einen Web-Installationsablauf angebunden.

Sechs zusätzliche TCP-Tests mit einem simulierten Server ausschließlich auf
127.0.0.1 erfolgreich: fragmentierte Antwort, falsche Transaktion, Exception,
abgeschnittene Antwort, abgelaufenes Zeitbudget und langsame Teilantworten.
Das Zeitbudget wird innerhalb des C++-Transports gemessen; ASan-Prozessstart
wird nicht fälschlich als Netzwerkzeit gezählt.

## ESP32-Build

Vorhandenes Docker-Image `ghcr.io/esphome/esphome:2026.10.1`, ESP-IDF 5.5.6.
Generisches Profil und Testprofil validiert. Vollständiger Build des generischen
Profils erfolgreich; keine Upload-Option verwendet. Factory- und OTA-Datei
werden ausschließlich lokal erzeugt und sind nicht als Release veröffentlicht.
Die erste Buildprüfung fand eine geänderte ESPHome-Fehlerstatus-API; der Aufruf
wurde korrigiert und der vollständige Build anschließend erfolgreich beendet.

| Größe | Ergebnis |
| --- | ---: |
| Tatsächliche App-Binärdatei einschließlich Padding | 927680 Byte |
| OTA-Slot 0 | 1835008 Byte |
| OTA-Slot 1 | 1835008 Byte |
| Statisches DRAM laut Linker | 46676 / 180736 Byte |
| IRAM laut Linker | 77239 / 131072 Byte |
| NVS-Partition | 448 KiB |
| OTA-Metadaten | 8 KiB |

`tools/check_partitions.py` prüft das tatsächlich generierte CSV auf
Überschneidungen, 4-MiB-Grenze, zwei unterschiedliche OTA-App-Slots, NVS,
OTA-Metadaten und die Größe der tatsächlich gebauten Binärdatei. Erfolgreich.
Die statischen RAM-Werte sind keine Laufzeit-Heap-/Worker-Stackmessung.

## Grenzen

Keine reale ESP32-, WLAN-, Geräte-, Stromausfall- oder OTA-Abnahme. Kein
produktiver Modbus-/MQTT-Verkehr wurde für diese Prüfung erzeugt. Die beiden
Endpunkte sind im generischen Profil deaktiviert. Es gibt noch keinen eigenen
Proxy-Server, keine MQTT-Veröffentlichung, keine Energieintegration und keine
persistente Web-Einrichtung. Die eingebettete ESPHome-Diagnosewebsite ersetzt
noch nicht die geplante eigene Gateway-Website. Einrichtungsportal und
bestätigter Web-Updateablauf folgen gemeinsam; kein automatisches Bootloader-
Rollback oder sicherer Wiederanlauf wird aus diesem Buildtest abgeleitet.
