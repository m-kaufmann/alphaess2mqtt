# AlphaESS-Messwerte und MQTT für Oxolon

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
