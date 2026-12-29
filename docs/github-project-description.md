# GitHub-Projektbeschreibung AlphaESS2MQTT

## Auftrag und Befund

Die öffentliche Standardansicht des AlphaESS2MQTT-Repositories zeigt noch die
FRITZ2MQTT-README des übernommenen Bootstrap-Commits. Die GitHub-Kurzbeschreibung
nennt außerdem veraltet »No hardware release yet«, obwohl Stable 0.1.9 bereits
veröffentlicht und auf dem ESP betrieben wird.

## Umfang

Eigenständiger Dokumentationsbranch auf aktuellem `origin/main`, Commit
05e19e096f2761c49824ff9ab40f7542c2f7247d. Vor der Korrektur Entwurfs-PR anlegen.
README durch eine AlphaESS2MQTT-Projektübersicht ersetzen: Zweck, rein lesender
AlphaESS-/AC-THOR-Zugriff, WLAN, Proxy, MQTT, lokale Website, Stable-Downloads
und eindeutig versionierte AlphaESS-Quellen. GitHub-Kurzbeschreibung korrigieren.

Die funktionalen Firmwareänderungen liegen weiterhin in den separaten PRs 1–4.
Sie werden mit dieser Beschreibungskorrektur nicht zusammengeführt. Deshalb
verweisen Quellcode-/Buildanleitung und fachliche Dokumentation ausdrücklich auf
den veröffentlichten AlphaESS-Tag `v0.1.9`, nicht auf den historischen Code in main.
Bei der späteren Integration von PR 1 ist dessen README-Konflikt bewusst auf die
dann aktuelle AlphaESS-Dokumentation aufzulösen.

## Prüfung und Veröffentlichung

Prüfen: Überschrift, fachliche Angaben, Versions-/Projektziele aller Links,
keine FRITZ-Geräte-/Stellbefehl-Anweisungen, keine Zugangsdaten, keine Änderungen
außer README und diesem Bericht. Kurzbeschreibung und Default-Branch-README nach
Übernahme des Dokumentations-PRs lesend auf GitHub kontrollieren.

Firmware, Release-Dateien, Stable-Manifest, Geräte, MQTT, HASS, AC-THOR und das
separate FritzGateway-Repository bleiben unverändert. Kein Gerätezugriff nötig.
