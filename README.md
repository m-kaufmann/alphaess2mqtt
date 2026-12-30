# AlphaESS2MQTT

ESP32-WLAN-Gateway für **AlphaESS-Energiespeicher und my-PV AC-THOR**.
Es liest die Geräte lokal aus, zeigt ihre Messwerte auf einer eigenen Website
und überträgt ausgewählte Werte per MQTT zur Weiterverarbeitung mit **Oxolon**.
Die Geräteschnittstellen werden ausschließlich lesend verwendet.

## Stabile Firmware und Quellcode

**Stable 0.1.11** für klassischen ESP32 mit **4 MB Flash**, Hardwareprofil
`esp32-4mb-v1`:

- [Release mit OTA-/USB-Dateien, Quellen, Lizenzen und Prüfsummen](https://github.com/m-kaufmann/alphaess2mqtt/releases/tag/v0.1.11)
- [Aktuelles Stable-Manifest](https://m-kaufmann.github.io/alphaess2mqtt/firmware/esp32-4mb-v1/stable/manifest.json)
- [Freigegebener AlphaESS-Quellcode im Tag v0.1.11](https://github.com/m-kaufmann/alphaess2mqtt/tree/v0.1.11)
- [Änderungsprotokoll der AlphaESS-Firmware](https://github.com/m-kaufmann/alphaess2mqtt/blob/v0.1.11/CHANGELOG.md)

**Die freigegebene Firmware ist Stable 0.1.11.** Die Links und die
Buildanleitung dieser Übersicht beziehen sich auf den unveränderlichen
AlphaESS-Tag `v0.1.11`. Der Hauptbranch führt die zusammengeführten
AlphaESS-Entwicklungsstände fort.

## Funktionen

- **WLAN:** zwei gespeicherte Profile, Netzsuche und Einrichtungs-Access-Point.
- **AlphaESS:** Modbus TCP, ausschließlich FC03. Netz-, Batterie-, PV- und
  Zählerwerte mit Datenalter und Gültigkeit; optionaler vierter PV-Kanal.
- **Modbus-Proxy:** wahlweise interner ESP-Proxy mit gemeinsamem AlphaESS-
  Upstream oder ein externer Proxy, beispielsweise auf Home Assistant.
- **AC-THOR:** direktes Lesen über HTTP `GET /data.jsn`; Anzeige von Leistung,
  Solar-/Netzanteil und Status sowie Boiler-/Pufferzuordnung für die Ausgabe.
- **MQTT für Oxolon:** getrennte Topicbasen für AlphaESS und AC-THOR,
  individuell editierbare Zieltopics und Freigabe je Messwert. MQTT ist bei
  einer frischen Einrichtung zunächst deaktiviert.
- **Lokale Website:** Übersicht, Einrichtung, Messwerte & Topics mit getrennten
  Gerätereitern, Diagnose und System/Firmware. Website und Icons liegen im ESP.
- **OTA:** manuelle HTTPS-Updateprüfung im Stable-Kanal und ausdrücklich
  bestätigte Installation; bestehende Einstellungen bleiben erhalten.

## Messwerte und Energiebilanzen

Seit Version 0.1.9 gilt die korrigierte System-PV-Skalierung für das abgeglichene
SMILE-G3-T10-Profil und verwendet konsistente Hausleistungs-/Tagesenergiebilanzen.
Die Batterie-Energiezähler behalten ihre bestätigte Skalierung.
Tagesenergien basieren auf lokal beobachteten Daten; unvollständige Tagesanteile
sind gekennzeichnet. Die Genauigkeit folgt den zugrunde liegenden Zählern und
Messzeitpunkten.

[Register, Berechnungen und Grenzen](https://github.com/m-kaufmann/alphaess2mqtt/blob/v0.1.11/docs/alphaess-app-values.md)
und [Korrekturbericht 0.1.9](https://github.com/m-kaufmann/alphaess2mqtt/blob/v0.1.11/docs/energy-scaling-house-0.1.9.md).

Seit 0.1.10 gilt die korrigierte AC-THOR-Boiler/Puffer-Zuordnung mit Tagesenergien
mit Gesamt-, Netz- und Solaranteil. Das bestehende Oxolon-JSON enthält weiterhin
die Gesamtenergien beider Verbraucher. [Änderung und Grenzen](docs/acthor-relay-day-energy-0.1.10.md).

0.1.11 bündelt sämtliche Verbindungseinstellungen in Einrichtung und stellt
AlphaESS-Upstream, ESP-Proxy-Server und AC-Thor-Client mit ihren Lesewegen dar.
Vier optionale Boiler/Puffer-Netz-/PV-Tagesenergie-Topics werden deaktiviert
angehängt. [UI, Migration und Prüfungen](docs/ui-flow-energy-0.1.11.md).

## Einrichtung und Updates

Die Erstinstallation erfolgt per USB mit dem passenden 4-MB-Paket. Danach im
Einrichtungs-WLAN `AlphaESS2MQTT-<MAC-Endung>` die Adresse
`http://192.168.4.1/` öffnen und das Standort-WLAN eintragen.
Die laufende Website ist anschließend unter der WLAN-IP des ESP erreichbar.

Unter **Einrichtung** werden Gateway, WLAN und Broker konfiguriert. Unter
**Messwerte & Topics** liegen die AlphaESS-/AC-THOR-Endpunkte, gerätespezifischen
Optionen, Topicbasen und Ausgabefreigaben. Der interne Proxy und die Quelle
seiner AlphaESS-Daten werden dort bewusst ausgewählt.

Updates werden unter **System / Firmware → Nach Updates suchen** angeboten.
Die Installation startet erst nach Bestätigung auf dem Gateway. Die
Veröffentlichung einer neuen Stable-Version startet kein Geräteupdate.

## Aus Quellen bauen

Die freigegebene AlphaESS-Version mit **ESPHome 2026.10.1** verwenden:

```sh
git clone https://github.com/m-kaufmann/alphaess2mqtt.git
cd alphaess2mqtt
git checkout --detach v0.1.11
python -m pip install esphome==2026.10.1
esphome config firmware/esp32.yaml
esphome compile firmware/esp32.yaml
```

[Build-, Test- und Projektbeschreibung im freigegebenen Quellstand](https://github.com/m-kaufmann/alphaess2mqtt/blob/v0.1.11/README.md).
Das generische Firmwareprofil enthält keine Standort-Zugangsdaten.

## Lizenz und Herkunft

Projektlizenz: [GPLv3](LICENSE). Fremde Bestandteile behalten ihre eigenen
Lizenzbedingungen. Teile der technischen Grundlage stammen aus FRITZ2MQTT;
AlphaESS2MQTT ist ein eigenständiges Gateway für AlphaESS und AC-THOR.
[Lizenz- und Herkunftshinweise der veröffentlichten Firmware](https://github.com/m-kaufmann/alphaess2mqtt/blob/v0.1.11/THIRD_PARTY_NOTICES.md).
