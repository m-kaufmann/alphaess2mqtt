# GitHub-Projektbeschreibung AlphaESS2MQTT

## Auftrag und Befund

Die öffentliche Standardansicht des AlphaESS2MQTT-Repositories zeigt noch die
FRITZ2MQTT-README des übernommenen Bootstrap-Commits. Die GitHub-Kurzbeschreibung
nennt außerdem veraltet »No hardware release yet«, obwohl Stable 0.1.9 bereits
veröffentlicht ist.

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

## Dokumentationsprüfung

Die neue README wurde auf AlphaESS-Titel, passende GitHub-Ziele, Tag-Auswahl
vor dem Build, geschlossene Markdown-Codeblöcke und saubere Leerzeichen geprüft.
FRITZ!Box-/Thermostat-/Stellbefehl-Anweisungen und Fritz-Release-Links sind aus
der Projektübersicht entfernt. Herkunft und GPL-Hinweise bleiben erhalten.
Der Änderungsumfang besteht ausschließlich aus README und diesem Bericht.
Die GitHub-Kurzbeschreibung wurde auf den AlphaESS-/AC-THOR-Zweck korrigiert.
Die öffentliche Nachprüfung erfolgt nach dem Dokumentationsmerge.

## Abschluss der Firmwareintegration

Auf ausdrücklichen Benutzerauftrag wurden PRs 1–4 in ihrer Reihenfolge nach main integriert. Der historische Bootstrap-Hinweis in der README wurde entfernt. Die Firmwaredateien bleiben bytegleich mit Stable-Tag v0.1.9 (e03e9e1a583d49e2fb7575e38c3c80c44b139e15); Unterschiede betreffen ausschließlich README und diesen Dokumentationsbericht. Keine Geräteupdates, keine Änderung an Einstellungen, Topics, MQTT-Freigaben, Stable-Manifest oder Release-Dateien. Die abschließende Hostprüfung und Main-CI werden im Integrationsbericht zu PR 4 zugeordnet.

Vor dem letzten Merge erfolgreich geprüft: vollständige ASan/UBSan-Hostsuite, 25 HTTP-/TCP-/Proxy-/Codegeneratorprüfungen, Website und tatsächlicher ArduinoJson-v6/v7-Routenparser mit den bestehenden Abhängigkeiten. Firmwaredateien bytegleich zum freigegebenen Tag v0.1.9.
