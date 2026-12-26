# Speichern: sichtbarer Validierungsgrund

Fortsetzung auf Stable-Quellstand 335581f im initialen Firmware-PR 1.
Die bestehende Oberfläche blockierte Speichern bei ungültigen Werten ohne
Erläuterung. Der konkrete Befund war eine Status-Topicbasis mit abschließendem
Schrägstrich. Ohne diesen Slash ist das Feld bereits in 0.1.3 gültig; dafür
ist kein Geräteupdate erforderlich. Die Benutzereingaben wurden nur gelesen,
nicht verändert, gespeichert oder an MQTT übertragen.

0.1.4-dev zeigt bei ungespeicherten Änderungen den konkreten Sperrgrund bei
der Schaltfläche. MQTT-Topicbasen, fehlende Ziele/Broker sowie weitere
Konfigurations-, Browser-, Revisions- und Verbindungsfehler werden erklärt.
Textänderung nur bei geändertem Hinweis; Eingaben bleiben erhalten.

JavaScript-Regressionen prüfen den Slash-Befund, den gültigen korrigierten
Wert und fehlende Topic-/Brokerangaben. Eingebettete Seite synchronisiert.
Dies ist Quellcode für den nächsten Stand; Stable 0.1.3 und dessen Download
werden nicht überschrieben. Kein Geräteupload, Konfigurationsschreiben,
MQTT-Publish oder Eingriff an HASS, AC-THOR oder FritzGateway.
