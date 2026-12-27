# OTA-Downloadbudget: Stable 0.1.8

## Auftrag und Arbeitsbasis

Der Benutzer beauftragt die Korrektur der OTA-Zeitbegrenzung, USB-Installation
auf dem vorhandenen ESP32 und Veröffentlichung im Stable-Kanal. Alle bisherigen
Einstellungen, Topics und MQTT-Freigaben müssen erhalten bleiben; neue Ausgaben
bleiben deaktiviert. HASS, AC-THOR und FritzGateway werden nicht geändert.

Dieser Aufgabenbranch baut bewusst auf dem veröffentlichten 0.1.7-Commit
832805a25f1196aab83c2cac0a3bd3df17ab4772 auf. Er ist abhängig von Entwurfs-PR 2,
der wiederum auf PR 1 aufbaut. Main enthält weiterhin nur den Bootstrap;
ein stiller Merge der Vorgänger ist nicht Teil dieses Auftrags.

## Befund und Korrektur

Der mitgeschriebene OTA-Versuch auf 0.1.7 brach am 27.12.2026 um 19:55:04 MEZ
nach 15035 ms bei zuletzt 90.87657 Prozent ab. Der gemeinsame HTTP-Transport
schließt den Socket nach seinem absoluten 15-Sekunden-Budget. Die Betriebszeit
stieg durchgehend; es gab bei diesem Versuch keinen Boot-Rückfall.

Die Firmware bekommt einen eigenen HTTP-Client für den OTA-Binärdownload mit
120 Sekunden Gesamtbudget. Die Manifestprüfung behält ihren separaten Client
mit 15 Sekunden. TLS-Prüfung, Prüfsummen, Rückfallschutz und expliziter
Installationsweg bleiben erhalten. Es wird kein Geräte-Konfigurationswert
umgeschrieben und kein allgemeines Zeitlimit entfernt.

## Prüfweg

Vor Implementierung: Planungscommit und passender Entwurfs-PR. Danach Hosttests,
gezielter Regressionsnachweis mit dem tatsächlichen HTTP-Budget und generiertem
ESPHome-Code, vollständiger ESP32-Build und Prüfung der unveränderten Partitionen.
Vor USB: Gerätekennung, Flashgröße und lesender Referenzabzug der maskierten
Konfiguration. USB schreibt nur die benötigten Firmwarebereiche, niemals NVS
oder einen vollständigen Flash-Erase. Nach USB: Version, stabile Betriebszeit,
beide Geräte-Lesewege, Proxy und Konfigurationsvergleich inklusive aller alten
Routen sowie deaktivierter neuer Ausgaben. Die vorhandenen MQTT-Freigaben
bleiben maßgeblich; keine zusätzlichen Testpublikationen.

Stable wird erst mit geprüften Artefakten und CI veröffentlicht. Versionierte
Downloads bleiben erhalten. Es wird nach dem USB-Upload kein OTA gestartet.

## Lokale Prüfung vor USB

ASan/UBSan-Hostsuite erfolgreich: 25 Python-Transport-/Proxy-/Codegenerator-
prüfungen, Website und tatsächlicher ArduinoJson-v6/v7-Routenparser. Drei neue
Regressionsprüfungen erkennen gemeinsame/zu kurze OTA-Clients, ausgeschaltete
TLS-Prüfung und automatische Updateprüfungen. Der tatsächliche generierte
ESPHome-Code bestätigt getrennte Parent-Verbindungen, 15000/120000 ms, TLS
auf beiden Clients und ausschließlich explizite Updateprüfungen.

ESPHome 2026.10.1/ESP-IDF 5.5.6 gebaut: Erster Kandidat: App 1154272 Byte, statisches DRAM
51924 Byte. Beide OTA-Slots bleiben je 1835008 Byte groß; NVS bleibt bei
0x390000 mit 448 KiB erhalten. Bootloader und Partitionstabelle stimmen
bytegenau mit 0.1.6 überein. Daher schreibt der USB-Weg nur App0 und die
initiale OTA-Auswahl, ohne Bootloader, Partitionstabelle oder NVS zu ändern.

Reale Erstabnahme, öffentliche Prüfsummen und CI-Ergebnis werden nach dem
USB-Upload und der Veröffentlichung im PR sowie in lokalen Prüfmetadaten
zugeordnet. Kein zusätzlicher OTA-Versuch ist Teil dieser USB-Abnahme.

## In der USB-Abnahme gefundener HTTP-Stackfehler

Der erste, unveröffentlichte 0.1.8-Build zeigte beim HTTP-Abruf einen
Stacküberlauf im 4512-Byte-httpd-Task. `handleRequest` enthielt sowohl die
GET-Konfigurationskopie als auch den POST-Kandidaten als lokale Config-Objekte.
Mit der erweiterten Routenliste belasteten diese auch lesende Anfragen.
Beide Snapshots liegen jetzt auf dem Heap; der HTTP-Callback wird zusätzlich
mit einer verbindlichen GCC-Stackgrenze von 1024 Byte gebaut. Es wird keine
Konfiguration gespeichert oder verändert. Der Kandidat wurde nicht als Stable
veröffentlicht; USB- und Laufzeitprüfung werden mit der Korrektur wiederholt.

Der zweite lokale Build mit Heap-Snapshots ist erfolgreich: App 1154112 Byte,
DRAM weiterhin 51924 Byte. Die GCC-Grenze für `handleRequest` wird eingehalten.
Die vollständigen 25 Hosttests, Website- und ArduinoJson-Migrationsprüfungen
sind nach dieser Änderung erneut erfolgreich. Die USB-Abnahme bleibt vor
der Veröffentlichung verbindlich.
