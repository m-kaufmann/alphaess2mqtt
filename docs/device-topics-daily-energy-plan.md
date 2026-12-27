# Gerätebezogene Messwert-/Topicregister und AlphaESS-Tagesenergien

## Grundlage und Abhängigkeit

Neuer Aufgabenbranch `codex/device-topics-daily-energy` baut bewusst auf
Stable 0.1.6 / 868619b88fe073c178075889d6d00d9ced2a7e96 auf. Basis ist der
noch offene Entwurfs-PR 1 (`codex/initial-readonly-gateway`), nicht die ältere
Bootstrap-main 05e19e096f2761c49824ff9ab40f7542c2f7247d. Der neue PR hat PR 1
als explizite Basis und Abhängigkeit. Kein stiller Merge oder Stable-Release.

## Beauftragter Umfang

- Eigenes Register Messwerte & Topics, darunter AlphaESS und AC-THOR.
- Topicbasen sowie gerätebezogene Messwerte/Ausgabeziele im jeweiligen Unterregister.
  Grundeinstellungen bleiben davon getrennt. Bestehende Auswahl, Topics und
  Geheimnisse erhalten; keine Geräte-Konfigurationsänderung.
- Alle grünen Messwert-/Erfolgs-/Buttonfarben im AlphaESS-Gateway durch eine
  kontrastreiche blaue Palette ersetzen. Nur AlphaESS2MQTT; FritzGateway und
  die allgemeine Oxolon-Palette bleiben unverändert.
- App-Abgleich anhand der beiden Benutzerbilder vom 27.12.2026: momentane PV-,
  Haus-, Netz-, Batterie-/Wallboxleistung und tägliche PV-/Haus-/Netz-/Batterie-
  energien. W sind Leistung, kWh Energie. Verfügbare Register und Berechnungen
  dokumentieren; keine erfundenen Register und keine Null-Ersatzwerte.
- MQTT-Auswahl und Datenqualität für neu verfügbare Werte ergänzen. Fachliche
  Grenzen der Tageszählung (Tagesbeginn, Neustart, Datenlücken) sichtbar machen.

## Prüfweg

Registerquellen und vorhandenen Code prüfen; nur belegte lesende Abfragen.
Tests für Decoder, Tageswechsel, Lücken/Neustarts, MQTT-Vertrag und Erhalt
bestehender Topics/Konfiguration. UI mit Maus/Tastatur und schmaler Ansicht,
Unterregister, ungespeicherte Eingaben und Kontrast prüfen. Firmware bauen.
Kein Geräteupload, keine HASS-/AC-THOR-/Brokeränderung, kein MQTT-Publish.
Stable wird ohne weiteren Veröffentlichungsauftrag nicht verändert.
