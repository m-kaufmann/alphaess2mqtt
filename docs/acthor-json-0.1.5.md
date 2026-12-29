# AC-THOR-JSON wie HASS · 0.1.5

Beauftragt nach erfolgreicher Proxy-Umstellung: JSON-Ausgabe nach vorhandenem
HASS-Boiler-/Puffervertrag. Grundlage e16a244 im initialen Firmware-PR 1.
Proxykopplung, HTTP-Leseweg und gespeicherte MQTT-Einstellungen unverändert.
Veröffentlichung als Stable zur eigenen OTA-Installation durch den Benutzer.

Die dokumentierte HASS-Konfiguration teilt Gesamtleistung nach Relaiszustand:
0 Boiler, 1 Puffer, jeweils andere Leistung 0. Sie integriert Leistung per
Left-Methode von W nach kWh und bildet Tageswerte mit Mitternachtsreset.
Diese Berechnung ist bereits im ESP vorhanden; die Relaiszuordnung bleibt
konfigurierbar, mit derselben Vorgabe 0 = Boiler.

Bisher ließ der ESP beide Energiefelder bei unvollständigem Tag aus. Der
JSON-Verbund enthält nun exakt die fünf HASS-Felder: zeitstempel im Format
YYYY-MM-DD HH:MM:SS, puffer_leistung, boiler_leistung in W sowie
puffer_energie_heute und boiler_energie_heute in kWh, numerisch auf drei
Nachkommastellen gerundet. Auch beobachtete Tagesanteile werden ausgegeben;
day_complete und beobachtete Werte stehen weiterhin separat auf /quality.
Website und Diagnose benennen die Teilwerte ausdrücklich. Die einzeln
wählbaren Tagesenergie-Topics behalten ihre Vollständigkeitssperre.

Kein fester Beispielwert wird eingebaut. Bestehende HASS-Zählerstände werden
nicht automatisch übernommen: Nach Start/OTA können ESP-Anteile vom gesamten
HASS-Tagesstand abweichen. Reale Lücken werden nicht hinzuerfunden. Alte Tage,
ungültige Energiewerte oder veraltete AC-THOR-Leistung erzeugen kein verkürztes
oder mit Null-Ersatzwerten aufgefülltes JSON. Der aktuelle Tag wird weiter
berechnet; an Mitternacht werden beide Tageswerte zurückgesetzt.

Regressionen prüfen das exakt im Benutzerbild gezeigte JSON mit 0 W, 0 kWh
Puffer und 0.009 kWh Boiler, beide Relaiszustände, unvollständigen aktuellen
Tag, Tageswechsel, ungültige Zahlen und weiterhin veraltete Messwerte.
Proxy-, TCP-/HTTP-, Decoder- und Konfigurationsregressionen bleiben erhalten.
Kein Geräteupload, HASS-Schreiben oder MQTT-Publish durch den Agenten.
