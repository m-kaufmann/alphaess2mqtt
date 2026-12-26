# AlphaESS-Messwerte und MQTT für Oxolon

Dieser Bericht beschreibt den Messwert-/MQTT-Meilenstein 2931401.
Der [interne Proxy und Schema 3](internal-proxy-2026-12-25.md) folgen darauf.

Folgeauftrag: weitere belegte AlphaESS-Messwerte und konfigurierbare MQTT-
Ausgabe ergänzen. Ausschließlich FC03-Gerätelesen, kein Upload, kein
produktiver Publish und keine Empfänger-/HASS-/Datenbankänderung.

Bewusste Grundlage ist der noch offene Website-Stand 9c8db21 in Firmware-
Entwurfs-PR 1, mit abhängiger Oxolon-Einbindung in PR 38. Beide Aufgabenbranches
werden als zusammenhängendes initiales Paket fortgeführt; kein neuer Umbau
auf der älteren Bootstrap-main-Basis, kein Merge ohne Freigabe.

Umfang: dokumentierte signed/unsigned Register, Skalierung und Plausibilität;
Frische pro Messwert, unabhängige Behandlung nicht verfügbarer Register;
PV-Meter getrennt und nur bewusst in berechnete Summen einbeziehen;
konfigurierbarer MQTT-Broker mit TLS, Zugangsdaten, AlphaESS-Topicbasis,
AC-THOR-JSON-Topic und Statusbasis. Alle Ausgaben zunächst deaktiviert.
Kein MQTT-Abonnement und kein Geräte-Steuerungspfad.

Oxolon erhält reine numerische Skalare ohne Einheit und ohne Retain. Ungültige
Werte werden ausgelassen, niemals als Text/null/Nullersatz gesendet. Status,
Frische und Fehler liegen auf getrennten Topics. AC-THOR-JSON verwendet die
bisherigen Feldnamen und Europe/Berlin-Zeitstempel. Tagesenergien werden nur
bei nachgewiesener Tagesvollständigkeit in den bestehenden Vertrag gegeben;
Teiltage und Lücken werden getrennt gekennzeichnet. Ein vorhandener Herausgeber
muss vor einer späteren produktiven Umschaltung beendet werden.

Quellen: [AlphaESS-Parameterliste](https://projects.hillviewlodge.ie/_alphaess/AlphaESS-HouseholdModbusRegisterParameterList.pdf),
[Modellzuordnung](https://projects.hillviewlodge.ie/_alphaess/AlphaESS-HouseholdModbusRegisterMapTable.pdf),
[evcc-Lesezuordnung](https://github.com/evcc-io/evcc/blob/master/templates/definition/meter/alpha-ess-smile.yaml).
Registerwissen wird umgesetzt; keine Steuerungsautomationen übernommen.

Prüfweg: Decoder-/Skalierungs-/Vorzeichen- und Einzelregisterfehler-Tests,
simulierte FC03-Antworten, MQTT-Nachrichtenplan/Topic-/Secretvalidierung,
Oxolon-Vertragsprüfung gegen dessen vorhandenen SQL-Empfänger, Tageswechsel/
Lücken/Neustarttests, Websiteprüfung, vollständiger ESP32-Build mit OTA-
Partitionsprüfung und CI. Erst später reale MQTT-/ESP-Abnahme.

## Registerprofil SMILE-G3-T4/T6/T8/T10

Holding-Register, FC03, 32 Bit mit höchstwertigem Wort zuerst. Leistungswerte
in W; Gesamtenergie in kWh. Die Herstellerliste ordnet diese Bereiche dem
G3-T10 zu. Vorzeichen zusätzlich gegen evcc-Lesezuordnung abgeglichen.

| Topic-Endung | Register | Format / Faktor |
| --- | --- | --- |
| grid_power | 0x0021 | int32, 1; positiv Bezug |
| grid_import_energy / grid_export_energy | 0x0012 / 0x0010 | uint32, 0.01 |
| battery_soc / battery_status | 0x0102 / 0x0103 | uint16, 0.1 / 1 |
| battery_power | 0x0126 | int16, 1; positiv Entladen |
| battery_charge_energy / battery_discharge_energy | 0x0120 / 0x0122 | uint32, 0.1 |
| inverter_power | 0x040C | int32, 1 |
| pv1_power / pv2_power / pv3_power | 0x041F / 0x0423 / 0x0427 | uint32, 1 |
| pv_meter_power | 0x00A1 | int32, 1; unverändertes Vorzeichen |
| inverter_pv_energy / inverter_mode | 0x043E / 0x0440 | uint32, 0.1 / uint16, 1 |
| system_pv_energy / system_fault | 0x08D2 / 0x08D4 | uint32, 0.1 / 1 |

`grid_register_raw` erhält das bisherige unskalierte 0x0022-Diagnosewort.
`pv_dc_power` summiert die drei PV-Eingänge. `pv_total_power` und `house_power`
bleiben bei ungeklärter PV-Meter-Rolle unbekannt. Auswahl „keine zusätzliche
AC-PV“: Gesamt-PV = PV DC, Hausverbrauch = Netz + Wechselrichter. Mit zusätzlicher
AC-PV kommt die passend vorzeichenkorrigierte PV-Meterleistung hinzu. Das ist
eine konfigurierte Leistungsbilanz, keine zusätzlich gemessene Hauslast.

Elf begrenzte Registergruppen teilen sich weiterhin drei Sekunden pro Zyklus;
je Gruppe höchstens eine Sekunde. Nach Budgetende wird beim nächsten Zyklus an
der nächsten Gruppe fortgesetzt. Fehlschläge löschen nur die betroffenen
Gültigkeitsbits. Frische endet nach zweimal Abfrageintervall plus drei Sekunden.
Berechnete Werte übernehmen das Alter ihres ältesten Eingangs. Unplausible SoC/
Leistungen, ungültige Zählersentinels und rückläufige bekannte Energiezähler
werden ausgelassen. Ein echter Zählerreset benötigt später eine bewusste Abnahme.

## Oxolon-Vertrag und Einrichtung

Beispiel mit absichtlich fiktiver Zuordnung:

```text
AlphaESS-Basis: oxolon/LOCATION/UNIT/alphaess
  /grid_power              -350
  /battery_soc             62.5
  /pv_dc_power             1650
AC-THOR-Topic: oxolon/LOCATION/UNIT/acthor
  {"zeitstempel":"2026-12-25 12:00:00","puffer_leistung":0,"boiler_leistung":1240}
Statusbasis: oxolon/LOCATION/UNIT/gateway
  /availability            online oder offline (retained, Last Will)
  /quality                 JSON: Gültigkeit/Alter je AlphaESS-Wert, AC-THOR-Gültigkeit,
                           Datum, Tagesvollständigkeit und beobachtete Teilenergien
```

Die genaue Location/Unit/Topiczuordnung wird vor der produktiven Umstellung
festgelegt. Keine Änderungen am Oxolon-Empfänger oder an Datenbankdaten.
Der bestehende Empfänger verarbeitet Zahlen über `sf_mqtt_cast`; fehlende
JSON-Felder werden übersprungen. Text/null können dagegen als Null ankommen:
daher ausschließlich Zahlen und Auslassen ungültiger Felder, kein `unknown`,
`nan` oder JSON-null im Messweg. Status-Topics werden nicht als Messwerte zugeordnet.
Messwerte immer QoS 0, ohne Retain. Alte retained Werte eines bisherigen
Herausgebers müssen bei der späteren Umstellung gesondert behandelt werden.

TLS ist Vorgabe mit Zertifikatsprüfung und synchronisierter Uhrzeit; auch TCP
ist bewusst wählbar. Kein selbstsigniertes Zertifikat ohne Vertrauenskette und
kein Abschalten der Zertifikatsprüfung. Passwörter werden nicht zurückgelesen;
Broker-/Port-/TLS-/Benutzerwechsel benötigt erneute Eingabe oder ausdrückliches
Entfernen. Sendewarteschlange 8192 Byte, kurze Ablaufzeit; bei Verbindungsabbruch
wird der Client samt Warteschlange verworfen und nach zehn Sekunden neu erstellt.
Es gibt keine Abonnements und keine Wiederholung alter Messwerte nach Reconnect.
Die Diagnose zählt angenommene Sendeaufträge; QoS 0 bestätigt keinen Empfang.

AC-THOR: Boiler-/Pufferzuordnung ist konfigurierbar, Vorgabe Relais 0 = Boiler.
Left-Integration gültiger Leistungen mit monotoner Zeit, Tageswechsel nach
Europe/Berlin. Große Lücken und Uhrzeitsprünge werden nicht integriert. Nach
Start/Neustart ist der Tag unvollständig; vollständige Ausgabe frühestens nach
einem lückenlos beobachteten Mitternachtsübergang. Jede weitere Lücke sperrt die
Tagesenergieausgabe wieder. NVS-Checkpoint höchstens alle fünf Minuten, separate
`energy_v1`-Daten; Neustart stellt Teilwerte wieder her, niemals Vollständigkeit.
Kein automatisches Übernehmen vorhandener HASS-Zähler. Teilwerte stehen nur in
Diagnose/Qualität, nicht in den bestehenden `*_energie_heute`-Feldern.

Konfigurationsschema 2 schreibt `config_v2`; ein vorhandener `config_v1` bleibt
erhalten und wird als Migrationsquelle gelesen. Ungültiges v2 fällt mit Hinweis
auf v1 oder das Grundprofil zurück. Rückkehr zu alter Website-Firmware verwendet
deren alten v1-Stand; spätere v2-Änderungen werden dabei nicht zurückübertragen.

## Prüfstand

Hosttests mit ASan/UBSan: Vorzeichen/Wortreihenfolge, Skalen, Einzelwertfehler,
PV-Rollen, Zeitlücken, Tageswechsel, Neustart/Uhrzeitsprünge, Passworterhalt/
Brokerwechsel, Topics und numerische MQTT-/AC-THOR-Nachrichten erfolgreich.
Sechs TCP-Simulatortests und Node-Tests einschließlich Prozent-/kWh-Anzeige,
Teilgültigkeit und MQTT-Formularprüfung erfolgreich. Lokale Browser-Vorschau:
neue Messwerte, ungeklärte/geklärte Meterrolle, MQTT-Konfiguration speichern,
simulierter Neustart, Diagnose; schmal und Desktop 1280 × 900. Alle Vorschau-
Aktionen bleiben im RAM, kein Brokerkontakt.

Vollständiger ESPHome-2026.10.1-/ESP-IDF-5.5.6-Dockerbuild und OTA-Partitions-
prüfung erfolgreich. Tatsächliche App 1097168 Byte, zwei OTA-Slots mit jeweils
1835008 Byte, NVS 448 KiB; statisches DRAM 48604/180736 und IRAM 77435/131072
Byte. Keine Laufzeit-Heapmessung. CI-Nachweis wird am PR-Head ergänzt.
Kein Firmwareupload, kein produktiver Publish. Reale TLS-/Reconnect-/
NVS-/Langzeit- und parallele Proxyabnahme bleiben erforderlich. AlphaESS-
Tagesenergien, Wallboxdaten, interner Proxy und Zählerübernahme bleiben offen.
