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

## Bestätigter Befund und Umsetzung

Originalbild (zusätzlich lokal per OCR geprüft) und lesender ESP-Abgleich:
PV heute 42 statt 4,2 kWh. Batterieentladung steht im Original bereits bei
2,1 kWh und wird im ESP ebenfalls mit 2,1 kWh geliefert. Die anfängliche
Angabe 21 kWh war ein Lesefehler, kein Firmwarefehler. Daher bleiben beide
Batterie-Energiefaktoren bei 0,1. System-PV 0x08D2 erhält für dieses G3-Profil
0,01 kWh/bit, Inverter-PV 0x043E bleibt 0,1. Generische/ältere Registerlisten
führen teils andere System-PV-Skalen; diese Korrektur beruht auf dem realen
G3-T10-Abgleich, nicht auf einer behaupteten universellen Herstellerskala.

Momentane Hausleistung: Netz + PV DC + externe PV gemäß bestehender Meterrolle
+ Batterie (positiv Entladen, negativ Laden). Das separate Wechselrichter-
Diagnoseregister wird nicht mehr als zusätzliche Energiequelle addiert.
Bei 2132 W Netz, 0 W PV und 0 W Batterie ergibt sich daher 2132 statt 2200 W.
DC-/AC-Abgrenzung, Messzeitpunkte und Verluste können weiter Abweichungen zur
App erzeugen; keine Behauptung einer separaten geeichten Hausmessung.

Hausenergie heute: PV + Netzbezug + Batterieentladung - Einspeisung - Ladung.
Mit den Bildwerten: 4,2 + 10,8 + 2,1 - 0 - 1,5 = 15,6 kWh. Die Bilanz entsteht
nur aus fünf bekannten beobachteten Tagesanteilen; fehlende oder negative
Bilanzen bleiben unbekannt. Datenalter folgt dem ältesten der fünf Zähler.
Ein vollständiger Tag wird nur bei fünf vollständigen Tageszählern behauptet.

Checkpoint `alpha_day_v2` (Magic AED2) ersetzt für neue Schreibvorgänge v1.
Beim Lesen von v1 werden ausschließlich PV-Tagesdelta und PV-Basiszähler
zusammen durch zehn geteilt. Die Hausenergie wird aus den fünf Zähleranteilen
neu gebildet; alte integrierte Hauswerte werden nicht dazugemischt. Wiederholte
v2-Neustarts teilen nichts erneut. `alpha_day_v1` und alle `config_v*` bleiben
erhalten; der Konfigurationsparser und alle Topic-/Enabled-Einträge ändern sich
nicht. Die übrigen Zähler behalten Skalen und gespeicherte Anteile.

## Lokaler Prüfstand

ASan/UBSan-Hostsuite mit 25 Python-Transport-/Proxy-/Codegeneratorprüfungen,
Website und tatsächlichem ArduinoJson-v6/v7-Routenparser erfolgreich. Neue
Decoder-/Bilanz-/Checkpointfälle prüfen die Originalzahlen, die unveränderte
Batterieskala, Standby ohne pauschalen Wechselrichteraufschlag, Lade-/Entlade-
und Netzrichtungen, fehlende Eingänge, Mitternacht, Lücken, negative Teilbilanzen,
Version-v1/v2-Migration und wiederholte Neustarts. Datenqualitätsmetadaten
kennzeichnen die neue Hausenergie als `counter_balance`.

ESPHome 2026.10.1/ESP-IDF 5.5.6 gebaut: App 1154336 Byte, statisches DRAM
51916 Byte. Beide OTA-Slots bleiben je 1835008 Byte groß; NVS bleibt bei
0x390000 mit 448 KiB erhalten. Generierter Code bestätigt weiterhin getrennte
HTTPS-Clients mit 15/120 Sekunden, TLS-Prüfung und ausschließlich expliziten
Updateprüfungen. Kein Geräteupload und keine MQTT-Testpublikationen.
