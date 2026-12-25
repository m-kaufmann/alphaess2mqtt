# AlphaESS2MQTT — erste Firmware-Grundlage

## Herkunft und PR-Grundlage

Die unveränderte öffentliche FRITZ2MQTT-main-Historie bis Commit
`05e19e096f2761c49824ff9ab40f7542c2f7247d` bildet die nachvollziehbare
Erstinitialisierungsbasis dieses neuen Repositorys. Es wurde kein neuer
Implementierungscommit direkt auf main angelegt. Alle AlphaESS2MQTT-Änderungen
entstehen auf `codex/initial-readonly-gateway` und in einem eigenen Entwurfs-PR.
Die übernommenen Quellen behalten ihre ursprünglichen Lizenzhinweise.

Der vollständige anlagenspezifische Plan liegt im privaten Oxolon-Repository.
Dieses öffentliche Projekt enthält keine Standortdaten, Geräte-Seriennummern,
privaten Adressen oder Zugangsdaten. Oxolon bindet genau einen geprüften
Commit dieses Repositorys als Submodul ein.

## Ziel

- ESP32 ausschließlich per WLAN, auf ESPHome / ESP-IDF aufgebaut.
- Zwei unabhängige lesende Modbus-TCP-Endpunkte für AlphaESS und AC-THOR.
- Host, Port und Geräte-ID frei konfigurierbar: direkter Endpunkt oder externer
  Modbus-Proxy, einschließlich eines vorhandenen Home-Assistant-Proxys.
- Optionaler interner AlphaESS-Proxy als spätere, separat geprüfte Stufe.
- Lokale Website nach FritzGateway-Muster, persistente Einrichtung und MQTT.
- HTTPS-OTA mit eigener Projekt-/Hardwarekennung, eigenem Konfigurationsschema,
  getrennten Test-/Stable-Kanälen und ausdrücklicher Installationsbestätigung.
- Keine Geräte-Schreibbefehle, auch nicht bei Start oder Wiederverbindung.

## Erstes kleines Implementierungspaket

Zuerst ein eigener kompilierbarer Firmware-Einstieg, streng lesender Modbus-
Protokollkern und zwei unabhängig konfigurierbare TCP-Leseadapter. Transport-
und Antwortgrenzen werden mit Hosttests und Simulatoren geprüft. Quellzustand,
Frische und Fehler bleiben unterscheidbar. OTA-Partitions-/Konfigurationsgrenzen
werden bereits beim ersten vollständigen ESP32-Build geprüft.

Website, gespeicherte Laufzeitkonfiguration, MQTT/Tagesenergien und optionaler
Proxy werden nur als implementiert bezeichnet, sobald sie tatsächlich geprüft
sind. Der erste Stand wird nicht auf produktive Geräte installiert und sendet
keine produktiven MQTT-Nachrichten. USB-Hardware folgt später.

## Prüfweg

Planungscommit: `git diff --check` und lokale Markdown-Verweise.
Implementierung: strenge C++-Hosttests mit Sanitizern für FC03-Requests,
Fragmentierung, Transaktions-/Geräte-ID, Mengen-/Längengrenzen und Exceptions;
simulierte TCP-Antworten; ESPHome-Konfigurationsprüfung und vollständiger
ESP32-Build. WLAN-, OTA- und Dauerbetriebsabnahme brauchen reale Hardware.

Noch keine Releases, kein automatisches Veröffentlichen, kein Geräteupload.
