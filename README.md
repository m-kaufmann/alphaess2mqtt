# AlphaESS2MQTT

Eigenständiges ESP32-WLAN-Gateway für ausschließlich lesenden Zugriff auf
AlphaESS und AC-THOR. Entwicklungsversion **0.1.0-dev**, noch keine
Hardwarefreigabe und kein Firmwaredownload.

## Erster implementierter Stand

- Eigenes ESPHome-/ESP-IDF-Profil für ESP32 mit 4 MB Flash, WLAN-Diagnose-AP
  und vollständig lokal eingebauter ESPHome-Diagnosewebsite.
- Zwei unabhängig konfigurierte IPv4-Endpunkte mit Host, Port und Geräte-ID:
  direkter Modbus-TCP-Server oder externer Proxy, einschließlich HASS.
- Zwei getrennte Lese-Worker. Netzwerkzugriffe blockieren die Hauptschleife
  nicht. Connect, Teilübertragungen und Antwortfragmente teilen sich pro Zyklus
  ein absolutes Drei-Sekunden-Zeitbudget.
- Der Request-Erzeuger unterstützt ausschließlich Holding-Register-Lesen FC03.
  Es gibt keine Geräte-Schreibbefehle und keinen steuernden MQTT-Eingang.
- AC-THOR: Statuscode, Relais- und Lastzustand sowie Gesamtleistung und deren
  Solar-/Netzanteil. AlphaESS: zunächst ausschließlich Rohregister 0x0022,
  ohne behauptete physikalische Einheit oder Vorzeichenumrechnung.
- Transaktions-/Geräte-ID, Funktionscode, Länge, Byteanzahl und Exceptions werden
  geprüft. Unvollständige Zyklen veröffentlichen unbekannt statt Null.
- Eigene OTA-Projektkennung und HTTPS-Komponenten; eigener Testmanifest-Pfad,
  automatische Updateprüfung deaktiviert. Getestete Policy für den späteren
  bestätigten Web-Updateweg, noch nicht an dessen Bedienung angebunden.

Die Endpunkte sind im generischen Profil absichtlich **0.0.0.0** und damit
deaktiviert. Es sind keine Standortdaten oder Zugangsdaten eingebaut. In diesem
Meilenstein werden Endpunkte noch im YAML konfiguriert; die geplante dauerhaft
speicherbare Web-Einrichtung folgt in einem eigenen Änderungspaket.

WLAN-Zugangsdaten werden für erste Labortests ebenfalls ausschließlich über
eine private YAML-Konfiguration eingebunden. Das Captive Portal ist in diesem
Grundprofil noch nicht aktiviert, weil es einen zusätzlichen nativen
Web-Firmwareupload automatisch einschalten würde. Die spätere eigene
Einrichtung und bestätigte Updatebedienung werden gemeinsam integriert.

## Noch offen

Die eigene FritzGateway-artige Website mit Übersicht, Einrichtung, Diagnose
und System/Firmware; zwei gespeicherte WLAN-Profile; NVS-Konfigurationsschema
und Migration; bestätigter HTTPS-Pull-OTA-Webablauf; weitere belegte
AlphaESS-Register; MQTT und Tagesenergien; optionaler interner Modbus-Proxy.
Der externe Proxy ist bereits als konfigurierbarer Leseendpunkt verwendbar.

Keine Zusage einer vollständigen HASS-Ablösung oder eines sicheren
OTA-Wiederanlaufs ohne die noch ausstehende Hardwareabnahme.
[Entwicklungsplan und Herkunft](docs/alphaess2mqtt-development.md),
[Prüfbericht des ersten Builds](docs/verification-0.1.0-dev.md).

## Prüfen und bauen

Mit ESPHome **2026.10.1**:

```sh
bash tools/test.sh
esphome config firmware/esp32.yaml
esphome compile firmware/esp32.yaml
python3 tools/check_partitions.py firmware/.esphome/build/alphaess2mqtt/partitions.csv firmware/.esphome/build/alphaess2mqtt/build/alphaess2mqtt.bin
```

Die Hosttests verwenden ausschließlich simulierte Modbus-Server auf
127.0.0.1. Sie verbinden sich weder mit Geräten noch mit einem MQTT-Broker.
Reale Erstinstallation und Tests erfolgen später über USB auf einem separaten
ESP32. Der aktuelle Stand enthält keinen Upload- oder Release-Automatismus.

## Grundlage und Lizenz

Ausgangspunkt: öffentlicher FRITZ2MQTT-Commit
`05e19e096f2761c49824ff9ab40f7542c2f7247d`. Seine Historie bleibt nachvollziehbar;
FRITZ-spezifische Geräte-/Stellpfade sind aus dem neuen Firmwarebaum entfernt.
Die lokale ESPHome-HTTP-Komponente und die angepasste OTA-Policy behalten ihre
Herkunft. [GPLv3](LICENSE), [Fremdkomponenten](THIRD_PARTY_NOTICES.md).
