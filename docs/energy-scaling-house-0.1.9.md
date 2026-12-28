# Stable 0.1.9: Energie-Skalierung und Hausverbrauch

## Auftrag und Arbeitsbasis

Der Benutzer beauftragt die Prüfung/Korrektur der PV- und Batterieentladeenergie
sowie des Hausverbrauchs und eine geprüfte Stable-Veröffentlichung. Einstellungen,
Topics und MQTT-Freigaben bleiben unverändert. Kein Geräteupload, kein OTA-Start,
keine Änderung an HASS, AC-THOR oder FritzGateway.

Bewusst abhängiger Aufgabenbranch auf Stable 0.1.8, Commit
f6226c9b1738c80251d87fee213486c99dba28b0 / PR 3. PR 3 hängt von PR 2 und PR 1 ab;
main enthält weiterhin den Bootstrap. Kein stiller Merge der Vorgänger.

## Untersuchung und geplante Korrektur

Der Screenshot vom 28.12.2026 und rein lesende ESP-Abfragen sind die Referenz.
Der lokale PV-Tageswert 42 kWh steht 4,2 kWh in der App gegenüber. Skalierung
des System-PV-Zählers 0x08D2 und vorhandene Tages-Checkpoints werden zusammen
geprüft, damit ein Update keinen falschen Zählersprung erzeugt. Batterie-
entladung wird nochmals am Originalbild und an Roh-/Tageswerten geprüft;
nachweislich korrekte Faktoren werden nicht pauschal durch zehn geteilt.

Der aktuelle Hauswert addiert Wechselrichterleistung zum Netzbezug, auch im
Standby ohne PV-/Batterieleistung. Zu prüfen sind eine konsistente Leistungs-
bilanz und eine Tagesenergiebilanz aus den fünf beobachteten Energiezählern.
Kein fester 68-W-Abzug, kein Import von Cloud-/HASS-Werten und kein Erfinden
fehlender Tageshistorie. Teilwerte und Datenalter bleiben gekennzeichnet.

Bestehende Tages-Checkpoints benötigen eine nachvollziehbare, versionierte
Migration. Benutzerkonfiguration und Routen bleiben im unveränderten Schema.
Die Firmware startet nach Veröffentlichung kein Update auf dem Gerät.

## Prüfweg

Vor Implementierung Planungscommit und passender Entwurfs-PR. Danach Decoder-
tests, echte Screenshot-Zahlen, Gegenproben mit Batterieladung/-entladung,
Netzimport/-export und externer PV, Lücken/Tageswechsel/Neustart/Checkpoint-
migration sowie MQTT-/Konfigurationserhalt. Bestehende Host-/Website-/JSON-
Migrationstests, ESP32-Build, OTA-Client- und Partitionsprüfung, GitHub-CI.
Stable-Artefakte, Quellen und öffentliche Prüfsummen werden abschließend
abgeglichen. Frühere Releases bleiben erhalten; kein Geräteupdate.
