# Stable 0.1.3 · ESP32 / 4 MiB

Der Benutzer hat am 26.12.2026 ausdrücklich die Bereitstellung im Stable-Kanal
beauftragt, um das OTA-Update selbst auszuführen. Das ist die Freigabe zur
Veröffentlichung von Release, Firmware und Manifesten, kein Geräteupload.
HASS, AC-THOR, FritzGateway und MQTT-Konfiguration werden nicht geändert.

Die Veröffentlichung setzt auf f0d598a (letzte Messwerte bei MQTT-Zieltopics)
im weiterhin offenen initialen Firmware-PR 1 auf. Er ergänzt die bereits
geprüfte und per USB installierte WLAN-/Topic-Konfiguration e8bde51. Das
Release wird auf einen festen geprüften Commit getaggt; der initiale Entwurf
und die separate Oxolon-Einbindung werden dadurch nicht stillschweigend gemergt.
Die frühere Freigabegrenze „kein Release/Manifest“ ist für dieses konkrete
Stable-Paket durch den ausdrücklichen Veröffentlichungsauftrag ersetzt.

## OTA-Pfade

Stable: https://m-kaufmann.github.io/alphaess2mqtt/firmware/esp32-4mb-v1/stable/manifest.json

Firmware: https://m-kaufmann.github.io/alphaess2mqtt/firmware/esp32-4mb-v1/0.1.3/firmware.ota.bin

Die auf dem ESP laufende 0.1.2-dev fragt noch den bisher reservierten Pfad
`firmware/esp32-4mb-v1/testing/manifest.json` ab. Dort steht ausschließlich ein
Kompatibilitätsmanifest für dieselbe Stable-Version und dieselbe Firmwaredatei
mit identischer Prüfsumme. Die alte Oberfläche zeigt bis zur Installation noch
„Testkanal“ an. Nach dem Update nutzt 0.1.3 direkt Stable und zeigt Stable an.
Es wird keine zweite, abweichende Testfirmware veröffentlicht.

Auf dem Gateway unter **System / Firmware → Nach Updates suchen** muss 0.1.3
angeboten werden. Danach Versionsbestätigung markieren und selbst **Update
installieren** wählen. Das Gateway pausiert seine eigenen Abfragen, startet
neu und prüft Version und Gerätekennung. WLAN und Geräte-Konfiguration liegen
außerhalb der App-Slots und bleiben erhalten. MQTT bleibt entsprechend der
vorhandenen Einrichtung aus. Es wird kein HASS-/AC-THOR-Wechsel vorgenommen.

## Artefakte und Prüfungen

ESPHome 2026.10.1 / ESP-IDF 5.5.6; klassischer ESP32 mit 4 MiB, zwei
1835008-Byte-OTA-Slots und unveränderter 448-KiB-NVS-Partition. Das generische
Image enthält keine Standortadressen, WLAN-Zugangsdaten oder MQTT-Credentials.
Hosttests und vollständiger Docker-Firmwarebuild werden vor Veröffentlichung
geprüft; das OTA-Image wird mit der App und dem Factory-Baustein verglichen.
Manifest enthält absoluten freigegebenen HTTPS-Pfad und die vom ESPHome-
Updater benötigte MD5; zusätzliche SHA-256-Prüfliste und Builddaten begleiten
das Release. Diese Prüfsummen dienen der funktionalen Übertragungsprüfung.

Veröffentlichte Quellen: getaggter Projektstand sowie zum Build passende
ESPHome-Ausgabesourcen, ESP-IDF-Quellen, Managed Components, SDK-Konfiguration,
Abhängigkeitsinventar und ursprüngliche Lizenztexte im Quellenpaket. Keine
Werkzeug-Credentials oder privaten lokalen Daten gehören zu diesen Paketen.
GitHub Pages enthält nur öffentliche Firmware-/Manifest-/Releasehinweise.

Die auf einem Gerät geprüften WLAN-/HTTP-/UI-Funktionen ersetzen keine
allgemeine Dauerbetriebs- oder OTA-Fehlerfallabnahme. Das eigentliche OTA-
Installieren erfolgt jetzt ausdrücklich durch den Benutzer.
