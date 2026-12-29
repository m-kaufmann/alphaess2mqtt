# AlphaESS-App: Leistungs- und Tagesenergiewerte

Stand: Stable-Korrektur 0.1.9, abhängig von PR 3 / Stable 0.1.8.
Die folgenden aktuellen Bilanz-/Skalenangaben ersetzen die Berechnung aus 0.1.7/0.1.8.
Die Bilder des Benutzers vom 27.12.2026 dienen zum fachlichen Abgleich; sie werden
nicht in das öffentliche Repository kopiert. Kein Upload oder Stable-Release.

## Anordnung und Palette

Einrichtung enthält Gateway, WLAN, Abfrageintervall und allgemeine MQTT-
Verbindung mit Gateway-Statusbasis. Messwerte & Topics besitzt getrennte
Unterregister für AlphaESS und AC-THOR; dort liegen jeweilige Verbindung,
Topicbasis, Ausgaben und Geräteoptionen. Ein gemeinsames Formular erhält
Entwürfe beim Registerwechsel. Individuelle vollständige Topics bleiben erhalten.

Ausdrückliche Benutzerfestlegung: Grün entfällt in AlphaESS2MQTT vollständig.
Messwerte und bestätigte Häkchen verwenden #1E5790; helle Statusflächen #E6EFF9,
Konturen #6F9BCC. Die Erfolgszeile bleibt silbergrau. Kontrast von #1E5790:
7.44:1 auf Weiß, 6.41:1 auf #E6EFF9, 6.51:1 auf #EDF0F4. Schrift, 44-px-Felder,
Tastatur-/Touchbedienung und zusätzliche Text-/Symbolkennzeichnung bleiben.
Die Ausnahme gilt nur für AlphaESS2MQTT. Sie wird auch im übergeordneten
Oxolon-Designsystem unter Abschnitt 7.16 dokumentiert.

## Abgleich

| App-Wert | Lokale Grundlage | MQTT-Ausgabe |
| --- | --- | --- |
| PV1–PV3 | vorhandene Leistungskanäle | pv1_power, pv2_power, pv3_power |
| PV4 | dokumentierter optionaler Kanal | pv4_power |
| PV-INV | PV-Meterleistung, eigenes Vorzeichen gemäß gewählter Rolle | pv_meter_power |
| PV DC | Summe gültiger DC-Kanäle | pv_dc_power |
| PV gesamt | DC plus konfigurierte externe PV-Meterleistung | pv_total_power |
| Batterie | vorhandene vorzeichenbehaftete Leistung und SoC | battery_power, battery_soc |
| Batterie laden / entladen | positive Richtungskomponenten der Batterieleistung | battery_charge_power, battery_discharge_power |
| Netzbezug / Einspeisung | positive Richtungskomponenten der Netzleistung | grid_import_power, grid_export_power |
| Zuhause | Netz plus PV DC plus Batterie plus konfigurierte externe PV | house_power |
| PV heute | Differenz des System-PV-Gesamtzählers | pv_energy_today |
| Netzbezug / Einspeisung heute | Differenzen der jeweiligen Gesamtzähler | grid_import_energy_today, grid_export_energy_today |
| Batterie laden / entladen heute | Differenzen der jeweiligen Gesamtzähler | battery_charge_energy_today, battery_discharge_energy_today |
| Zuhause heute | Bilanz der fünf beobachteten Energiezähler | house_energy_today |
| Wallbox | kein belegter Wert im verwendeten lokalen Registerprofil | keine erfundene Ausgabe, kein Null-Ersatz |

Leistungen sind W, Energien kWh. PV1–PV4 sind Kanal-/Stringwerte, keine Messung
jedes einzelnen Solarmoduls. Der externe PV-Anteil wird nicht zusätzlich zum
System-PV-Energiezähler addiert: dieser ist bereits ein Gesamtzähler.

PV4 wird als optionale Abfrage behandelt. Ein fehlender optionaler Kanal macht
die vorhandenen Pflichtregister nicht ungültig. Sobald PV4 einmal erfolgreich
gelesen wurde, benötigt die DC-Summe auch dessen frische Daten; bei Ausfall
wird sein Anteil nicht stillschweigend zu Null. Eine erste reale PV4-Abnahme
mit der neuen Firmware steht bis zur späteren Benutzerinstallation aus.

## Grenzen der Tageszählung

Es wurde kein direkter Satz täglicher Haushaltszähler im geprüften Registerprofil
belegt. Die lokalen Tageswerte sind deshalb berechnet und keine Kopie der
Cloud-Historie. Bei Start mitten am Tag beginnt die Beobachtung dort; frühere
Werte aus App/HASS werden nicht übernommen. Die Oberfläche nennt ausdrücklich
unvollständige Tagesanteile. Sie dürfen nach bewusster Auswahl ausgegeben werden;
auf der separaten Statusbasis /quality stehen Datum, Methode und day_complete.

Für das abgeglichene G3-T10-Profil: Netz und System-PV 0.01 kWh, Batterie
und Inverter-PV 0.1 kWh. Drei angezeigte Nachkommastellen erzeugen keine höhere Messauflösung.
Kleine PV-Differenzen ab 0.01 kWh sind damit darstellbar; die 0.1-kWh-Batteriezähler bleiben gröber aufgelöst.
Die Hausenergie ist eine Bilanz der fünf beobachteten Tageszähler und keine separate geeichte Messung.
Abtastung, Wandlungsverluste, Zählerrundung und Cloud-Auswertung können zu
Abweichungen von der App führen. Keine exakte Identität wird behauptet.

Zählerdifferenzen können Datenlücken innerhalb desselben Tages überbrücken,
sofern der Zähler nicht zurückgesetzt wurde. Auch die Hausenergie kann nur auf bekannten Tagesanteilen aller fünf Zähler beruhen. Tagesgrenzen nutzen
die lokale Zeitzone Europe/Berlin; ein über Mitternacht reichendes Messintervall
wird anteilig zugeordnet. Große Lücken über Mitternacht erzeugen Teilwerte.
Neustarts erhalten die gespeicherten Zählerstände; Zählerdifferenzen können auch für die Hausbilanz
Lücken desselben Tages überbrücken. Bei einer Lücke über Mitternacht bleibt der Tag unvollständig.
Checkpoints liegen im bestehenden NVS-Bereich, etwa alle fünf Minuten. Bei
Stromverlust bleiben Grenzen der Tageszuordnung und ungespeicherte Teilstände sichtbar. Ein geänderter konfigurierter Endpunkt
oder eine andere PV-Meter-Rolle verwendet keine dazu unpassenden Checkpoints.

Ein zusätzlicher Datumsschutz verhindert, dass am Tageswechsel noch der alte
Tagesstand auf einem heutigen Topic erscheint. Ungültige/veraltete Werte werden
weiterhin ausgelassen; eine bestätigte echte Null darf ausgegeben werden.

## Konfiguration und Prüfweg

Schema 7 erweitert die Liste von 32 auf 43 Ausgaben. Die bisherigen 21 AlphaESS-
und 11 AC-THOR-Einträge werden mit unveränderten IDs, Topics und Freigaben aus
v5/v6 übernommen. Alle elf neuen Ausgaben bleiben deaktiviert. Alte implizite
AlphaESS-Vorbelegungen schalten neue Werte nicht automatisch ein. Zugangsdaten,
Endpunkte, MQTT-Freigabe, Basis-/Statuspfade und Relaiszuordnung bleiben erhalten.
Die alten NVS-Konfigurationsstände bleiben als Rückfall erhalten; erst ein
späteres ausdrückliches Speichern schreibt config_v7.

Tests umfassen den tatsächlichen ArduinoJson-Migrationsweg, maximal lange
Topics, Zählerdelta, Tageswechsel, Lücken, Neustart, Quellwechsel, Rücksetzung,
NaN, den höchsten Gültigkeitsbitplatz, App-Leistungsbilanz mit synthetischen
Testwerten sowie MQTT-Null-/Ungültig-/Datumsregeln. Ein sprachübergreifender Test
sichert die numerische Zuordnung zwischen ESPHome-Python und C++ ab. Bestehende
HTTP-/TCP-/Proxytests und Website-Regressionsprüfungen bleiben erforderlich.

## Quellen

- [AlphaESS Household Register Parameter List, Herstellerdokument auf Hillview](https://projects.hillviewlodge.ie/_alphaess/AlphaESS-HouseholdModbusRegisterParameterList.pdf): Registerdefinitionen und Skalierung; PV4 auf Dokumentseite 10, System-PV auf Seite 33.
- [AlphaESS-Dokumentation zur Anlagenübersicht](https://docs.alphaess.com/apps/alpha-partner/systems/station-overview.html): Trennung von Echtzeitleistung und Tagesenergie in der App.
- Bisheriger [lokaler Register-/MQTT-Bericht](telemetry-mqtt-2026-12-25.md).

## Lokaler Abschluss

- Vollständige Hostprüfung erfolgreich: ASan/UBSan, 22 Python-Tests einschließlich
  realer TCP-/HTTP-/Proxy-Testgegenstellen und Codegenerator-Indexvertrag.
- Tatsächlicher ArduinoJson-Migrationsweg v6/v7 sowie Typ-/Grenzfälle erfolgreich;
  alle bisherigen Topics und Freigaben erhalten, neue Ausgaben deaktiviert.
- Browser (ausschließlich Simulation): 32 AlphaESS- und 11 AC-THOR-Zeilen,
  getrennte Leistungs-/Tagesenergie-/Gesamtzählergruppen, 44-px-Felder,
  getrennte Topicbasen und individuelles Tagesenergietopic nach Registerwechsel
  und simuliertem Speichern/Neustart erhalten. MQTT dabei aus.
- Desktop 1280 × 900 und schmale Ansicht 390 × 844 ohne Seitenüberlauf;
  Tastaturpfeile wechseln nur das jeweilige Unterregister. Die Messwertfarbe
  entspricht berechnet rgb(30,87,144).
- Zusätzliche Abhängigkeitsprüfung: PV4 und externe PV fließen in das Datenalter
  abgeleiteter Summen ein; reine Netz-/Batterierichtungen hängen nur von ihrer
  jeweiligen Quelle ab.
- Endgültiger Build mit ESPHome 2026.10.1/ESP-IDF 5.5.6 und Partitionsprüfung
  erfolgreich: App 1154128 Byte, zwei OTA-Slots je 1835008 Byte, NVS erhalten,
  statisches DRAM 51876 Byte. Keine reale neue PV4-/Tagesenergie-/MQTT-Abnahme
  bis zur späteren Benutzerinstallation.

Die abschließende PV4-Korrektur hält optionale Exceptions aus dem Befund eines
ansonsten erfolgreichen Pflicht-Lesezyklus heraus; Build danach erneut erfolgreich.

## Stable-Freigabe

Der Benutzer hat anschließend die Veröffentlichung als Stable 0.1.7 freigegeben.
Der [Releaseumfang](stable-0.1.7.md) erhält alle bisherigen Einstellungen und
Ausgabefreigaben; neue Ausgaben bleiben deaktiviert. OTA führt der Benutzer selbst aus.

## Korrektur 0.1.9

[Bestätigter Bild-/ESP-Abgleich, Formeln und Checkpointmigration](energy-scaling-house-0.1.9.md).
PV 42 wird 4,2 kWh; Batterieentladung war bereits korrekt 2,1 kWh. Die
neuen Skalen betreffen den System-PV-Zähler und dessen Tagesdelta gemeinsam.
Hausenergie verwendet die Zählerbilanz, nicht mehr die frühere Hausleistungs-
integration. Topics, Routenfreigaben, Konfiguration und App-unabhängige
Beobachtungsgrenzen bleiben erhalten. Keine Änderung der allgemeinen Palette.
