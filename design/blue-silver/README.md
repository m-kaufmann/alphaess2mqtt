# Blau / Silber: Vorschau zur Abstimmung

Start: `python3 design/blue-silver/serve.py` → http://127.0.0.1:8767/

Eigenständiger Vorschauaufsatz auf die vorhandene Website. Die ausgelieferte
Firmware und der Stable-Kanal bleiben unverändert. Alle Daten und Eingaben sind
simuliert; keine Verbindung zu ESP, AlphaESS, AC-THOR, HASS oder MQTT.

- Blau `#234F85`, Akzent `#3973B9`, Silber `#EDF0F4`, weiße Karten.
- Bestehende Typografie, 44-px-Eingabefelder und grüne Messwerte `#17613B` bleiben.
- Erfolgsstatus auf silbergrauer Fläche mit grünem Häkchen; der Vorschauhinweis
  steht als dezenter Text ohne farbige Fläche. Grün bleibt dem Statussymbol
  und den Messwerten vorbehalten, statt ganze Statuszeilen einzufärben.
- Favicon als SVG; Touchicon als 180 × 180 PNG mit eigenem Batterie-/Gatewaymotiv.
- Diagnose nennt Gateway-IP, Geräte-IP mit Port und aktiven Proxy-Endpunkt.
- Grüne Häkchen nur bei bestätigtem Status; deaktiviert/wartend neutral, fehlende
  aktuelle Daten als Warnung. Keine Erfolgsmeldung allein wegen Konfiguration.
- Freigegeben und ab Firmware 0.1.6 in die kanonische Website übernommen. Keine neue
  allgemeine Oxolon-Palette; nur ein Vorschlag für AlphaESS2MQTT.
