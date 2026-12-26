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

## Historischer erster Zwischenstand (93b1da5)

Eigener Firmware-Einstieg `firmware/esp32.yaml`, zwei getrennte FC03-Leseadapter,
feste Antwortgrößen und ein absolutes Drei-Sekunden-Budget je Gerätezyklus.
Endpunkte sind derzeit IPv4-Adressen im YAML; 0.0.0.0 deaktiviert die Quelle.
Der spätere externe Proxy wird bereits durch diese Endpunktwahl unterstützt.
Ein interner Proxy-Server ist noch nicht implementiert.

AlphaESS liefert zunächst nur Register 0x0022 als unveränderten uint16-Rohwert;
physikalische Einheit und Vorzeichen werden nicht behauptet. AC-THOR liest
1002, 1057/1058 und 1082/1083/1084 als drei zusammenhängende Gruppen und
veröffentlicht nur vollständige erfolgreiche Zyklen. Hauptschleife und Worker
tauschen ausschließlich feste Snapshots über begrenzte Warteschlangen aus.
Bei WLAN-Wechsel verhindern Generationen die Veröffentlichung alter Antworten.

Die lokale Website ist in diesem Paket noch die eingebettete ESPHome-Diagnose,
nicht die geplante eigene Gateway-Website. Laufzeitkonfiguration, MQTT,
Tagesenergien, persistente Einrichtung und der bestätigte Web-OTA-Ablauf folgen.
Der automatische Web-Upload des Captive Portals wird im Grundprofil nicht
eingebunden. Die eigene HTTPS-Komponente und die angepasste OTA-Policy sind
vorbereitet; deren Web-Bedienung ist noch nicht angebunden. Test-/Stable-
Manifeste und Firmwaredownloads werden noch nicht veröffentlicht.

Lokale Prüfung vor dem Implementierungscommit: C++-Hosttests mit ASan/UBSan
erfolgreich; sechs TCP-Simulatortests auf 127.0.0.1 erfolgreich (Fragmentierung,
falsche Transaktion, Exception, abgeschnittene Antwort, Zeitbudget und langsame
Teilantworten). ESPHome 2026.10.1 akzeptiert die Firmwareprofile. Vollständiger
Docker-Firmwarebuild mit ESP-IDF 5.5.6 und Partitionsprüfung erfolgreich.
Die Binärdatei umfasst 927680 Byte und passt in beide OTA-Slots mit jeweils
1835008 Byte. [Prüfbericht](verification-0.1.0-dev.md).
Kein Hardware- oder Live-Gerätenachweis.

## Eigene Website als nächster Zwischenstand

Die eigene AlphaESS2MQTT-Website, zwei persistente WLAN-Profile,
Web-Konfiguration der Endpunkte und bestätigte Web-OTA-Bedienung sind jetzt
im selben Entwurfs-PR ergänzt. Der erste Zwischenstand oben beschreibt die
Grundlage. [Umfang, Bedienung und Prüfgrenzen](website-2026-12-25.md).
Das [anschließende Messwert-/MQTT-Paket](telemetry-mqtt-2026-12-25.md) ergänzt
AlphaESS-Telemetrie und die Oxolon-Ausgabe. Der [anschließende interne
Proxy](internal-proxy-2026-12-25.md) ist als nächste optionale Betriebsart ergänzt.

## Lesender HTTP-Zugriff für AC-THOR 9s

[HTTP-Adapter, Schema 4 und Prüfnachweise](acthor-http-2026-12-26.md) ergänzen
den initialen Entwurf auf a81eb90. Externer AlphaESS-Proxy und bestehende HASS-
Einbindung bleiben unabhängig. Ein USB-Upload benötigt einen eigenen Auftrag.

## WLAN-Suche, MQTT-Routen und UI

[Schema 5, Netzsuche und Prüfnachweise](wifi-routing-ui-2026-12-26.md) setzen
das initiale Paket auf 15bf584 fort.
