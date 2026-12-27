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
