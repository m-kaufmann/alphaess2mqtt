# Layout 0.1.6

Freigegebener Blau-/Silberentwurf: Blau #234F85, Akzent #3973B9,
Silber #EDF0F4 und weiße Karten. Messwerte bleiben #17613B. Die Erfolgszeile
ist silbergrau mit grünem Häkchen, der Vorschauhinweis ohne farbige Fläche.
Favicon (SVG) und Touchicon (180 × 180 PNG) werden lokal aus dem Flash bedient.
Diagnose zeigt Gateway-IP, Geräteadressen und Proxy-Endpunkt. Grüne Häkchen
setzen bestätigte Zustände voraus; deaktivierte/wartende Verbindungen bleiben
neutral, veraltete Messwerte erscheinen als Warnung. Auch bei API-Ausfall werden
Erfolgshäkchen zurückgenommen. 44-px-Formfelder und alle Bedienabläufe bleiben.

Keine Änderung an NVS-Schema, Partitionen, Einstellungen, Datenberechnung,
Modbus-/HTTP-Transport oder MQTT-Ausgabe. Installation ausschließlich durch den
Benutzer per Stable-OTA. Keine Konfigurationsänderung oder Geräteinstallation
im Rahmen der Veröffentlichung.

## Proxy-Takt und Wartezeiten

Bedarfsgesteuerte direkte AlphaESS-Abfragen ohne Cache oder festen Ausgabetakt.
Die Worker-Schleife pausiert 5 ms (FreeRTOS-Tickauflösung beachten). Interne und
externe Abfragen teilen einen Upstream und werden serialisiert. Externe Requests
werden vor internen Gruppen geprüft; nach zwei externen Requests erhält eine
wartende interne Gruppe einen Turn. Laufende Reads können bis zum 1-s-Upstream-
Timeout blockieren; 3 s Request-Gesamtfrist. AC-THOR-Idleverbindung wird nach
1,5 s geschlossen, sodass bei größeren Abständen ein neuer TCP-Aufbau nötig ist.
Dies sind Grenzen, keine normalen Antwortzeiten. Gleichheit mit HASS wurde
nicht vergleichend gemessen; WLAN und AlphaESS-Antwortzeit bestimmen die Latenz.
Die Anzeige-/MQTT-Intervalle verzögern externe Anfragen nicht gezielt.

## Prüfung

Hosttests mit ASan/UBSan, 21 HTTP-/TCP-/Proxytests, ArduinoJson-Decoder und
Website-Regressionsprüfungen erfolgreich. Zusätzliche Diagnosetests für aktuelle,
unvollständige, deaktivierte und ausgefallene Verbindungen erfolgreich.
Browserprüfung der kanonischen Website mit Simulation: PNG-Icon geladen,
IP sichtbar, silbergrauer Status, transparenter Vorschauhinweis, keine
horizontale Seitenüberbreite. Build mit ESPHome 2026.10.1/ESP-IDF 5.5.6:
App 1145152 Byte, zwei OTA-Slots je 1835008 Byte, NVS unverändert.
