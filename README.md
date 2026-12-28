# AlphaESS2MQTT

Eigenständiges ESP32-WLAN-Gateway für ausschließlich lesenden Zugriff auf
AlphaESS und AC-THOR. Firmware **0.1.9**, Stable-Kanal für `esp32-4mb-v1`.
[Geräte-/Topicregister und AlphaESS-App-Abgleich](docs/alphaess-app-values.md).
[Stable 0.1.7: Einstellungen und MQTT-Ausgaben](docs/stable-0.1.7.md).
[Stable 0.1.8: getrenntes OTA-Downloadbudget](docs/ota-download-budget-fix.md).
[Stable 0.1.9: PV-Skalierung und Hausbilanz](docs/energy-scaling-house-0.1.9.md).

## Implementierter Entwicklungsstand

- Eigenes ESPHome-/ESP-IDF-Profil für ESP32 mit 4 MB Flash, Einrichtungs-AP
  und eigener, vollständig lokal eingebauter AlphaESS2MQTT-Website.
- Vier Bereiche nach FritzGateway-Muster: Übersicht, Einrichtung, Diagnose
  und System/Firmware. Das bestehende FRITZ2MQTT bleibt unverändert.
- Persistente Einrichtung mit zwei WLAN-Profilen, Gateway-Name,
  Abfrageintervall und beiden Geräte-Endpunkten. Speichern kündigt einen
  Gateway-Neustart an; Passwortfelder bleiben beim Zurücklesen leer.
- Zwei unabhängig konfigurierte IPv4-Endpunkte mit Host, Port und Geräte-ID:
  direkter Modbus-TCP-Server oder externer Proxy, einschließlich HASS.
- Zwei getrennte Lese-Worker. Netzwerkzugriffe blockieren die Hauptschleife
  nicht. Connect, Teilübertragungen und Antwortfragmente teilen sich pro Zyklus
  ein absolutes Drei-Sekunden-Zeitbudget.
- AlphaESS und der Modbus-Leseweg unterstützen ausschließlich Holding-Register-Lesen FC03.
  AC-THOR 9s kann zusätzlich per HTTP GET /data.jsn gelesen werden.
  Es gibt keine Geräte-Schreibbefehle und keinen steuernden MQTT-Eingang.
- AC-THOR: Statuscode, Relais- und Lastzustand sowie Gesamtleistung und deren
  Solar-/Netzanteil. AlphaESS: Netzleistung, SoC, Batterie-/Wechselrichter-
  leistung, drei PV-Eingänge, PV-Meter, Gesamtenergiezähler und Statuscodes.
  Vorzeichen: Netz positiv bei Bezug, Batterie positiv beim Entladen.
- MQTT-Ausgabe für Oxolon: konfigurierbarer Broker mit TLS/Zertifikatsprüfung,
  Zugangsdaten, getrennte AlphaESS-/AC-THOR-Vorbelegungen und individuelle vollständige Zieltopics für jeden Messwert sowie Gateway-Statusbasis.
  Standardmäßig deaktiviert. Kein MQTT-Abonnement und kein Steuerpfad.
- Optionaler interner Modbus-Proxy für eine konfigurierte AC-THOR-IP, maximal
  zwei Clients und ausschließlich FC03. Eigene AlphaESS-Abfragen und Proxy
  teilen sich im internen Modus eine serielle, persistente Upstream-Verbindung.
  Der externe HASS-/Proxy-Zugriffsweg bleibt wählbar.
- AC-THOR-Tagesenergien mit lückenbewusster Left-Integration und begrenzten
  NVS-Checkpoints. Beobachtete Tagesanteile stehen im fünfteiligen Oxolon-JSON; ihre Qualität bleibt erkennbar.
- Transaktions-/Geräte-ID, Funktionscode, Länge, Byteanzahl und Exceptions werden
  geprüft. Unvollständige Zyklen veröffentlichen unbekannt statt Null.
- Eigene OTA-Projektkennung und HTTPS-Komponenten; eigener Stable-Manifest-Pfad,
  automatische Updateprüfung deaktiviert. Manuelle Web-Updateprüfung,
  ausdrückliche Bestätigung der angebotenen Version und Fortschrittsanzeige.
  Erfolg wird erst bei gleicher Gerätekennung und laufender Zielversion
  gemeldet. Das Stable-Angebot wird ausdrücklich getrennt von der Installation veröffentlicht.

Die Endpunkte sind im generischen Profil absichtlich **0.0.0.0** und damit
deaktiviert. Es sind keine Standortdaten oder Zugangsdaten eingebaut.

## AC-THOR per HTTP lesen

Unter Einrichtung für AC-THOR das Leseprotokoll **HTTP · nur GET /data.jsn** und
den lokalen HTTP-Port (normal 80) wählen. HASS kann seine Modbus-Verbindung
weiter nutzen. AlphaESS-Endpunkt und WLAN-Profile bleiben unabhängig. Alte
Konfigurationsdatensätze behalten Modbus bis zum ausdrücklichen Wechsel.
Die neue Einrichtung schreibt Schema 4 mit erhaltenem v3/v2/v1-Rückweg.
[Messfeldzuordnung, Grenzen und Prüfbericht](docs/acthor-http-2026-12-26.md).

## Website verwenden

Nach der Erstinstallation: mit dem offenen Einrichtungs-WLAN
`AlphaESS2MQTT-<MAC-Endung>` verbinden und `http://192.168.4.1/` öffnen.
Im Standort-WLAN ist die eigene Website unter der IP des ESP erreichbar;
`/gateway/` führt zur gleichen Oberfläche. Alle Assets sind eingebaut.
Das native ESPHome-Diagnosefenster bleibt unter `/?esphome=1` erreichbar.

Unter **Einrichtung** zwei WLAN-Profile und die lesenden Zielserver festlegen.
Für einen vorhandenen HASS-Proxy dessen IPv4-Adresse, Port und Geräte-ID
eintragen und „Über externen Proxy“ wählen. Diese Wahl kennzeichnet den Weg;
der TCP-Client verbindet sich in beiden Fällen mit dem eingetragenen Server.
`0.0.0.0` deaktiviert eine Quelle. Speichern prüft und schreibt die gesamte
Einrichtung als NVS-Datensatz, dann startet das Gateway neu. Unveränderte
SSID plus leeres Passwortfeld erhält das bisherige Passwort; eine neue
geschützte SSID benötigt ein neues Passwort. „Offenes WLAN“ entfernt es.
Eine leere SSID deaktiviert das Profil. Zugangsdaten werden weder in
API-Antworten noch im Browserspeicher abgelegt.

Die Übersicht unterscheidet aktuell, veraltet, noch unbekannt und nicht
eingerichtet. Letzte erfolgreiche Werte bleiben mit Alter sichtbar; ein
Fehler wird nicht als gemessene Null dargestellt. Frische wird je Messwert
geführt. Unter **PV-Meter und berechnete Summen** erst dessen Rolle wählen;
vorher bleiben Hausverbrauch und Gesamt-PV unbekannt. Die Wechselrichter-
leistung ist kein direkt gemessener Hausverbrauch. AC-THOR-Solar-/Netzanteile
bezeichnen die Heizleistung, nicht PV-Erzeugung oder Haus-Netzbezug.

**System / Firmware** prüft ausschließlich auf Anforderung. Installation
erfordert die Bestätigung der konkret angebotenen Version. Projekt, Profil,
HTTPS-Quelle und Alter des Angebots werden serverseitig geprüft. Unsichere
Netzwerkergebnisse lösen keinen automatischen zweiten Installationsauftrag
aus. HTTPS benötigt Standort-WLAN und synchronisierte Uhrzeit. Der Stable-Kanal und der Kompatibilitätspfad für ältere Entwicklungsfirmware
liefern dieselbe veröffentlichte Stable-Version.
Captive Portal und nativer Web-Firmwareupload sind deaktiviert.

MQTT wird unter **Einrichtung** aktiviert: Broker, Port, TLS und Statusbasis
sowie mindestens einen Ausgabeweg setzen. Leere Ausgabe-Topics deaktivieren
diesen Messweg. Die beiden Gerätebasen belegen vollständige, individuell editierbare Topics
vor. Zahlen und JSON werden mit QoS 0 ohne Retain ausgegeben. Das AC-THOR-JSON behält seine bestehenden Feldnamen und einen
Europe/Berlin-Zeitstempel. Frische und Tagesvollständigkeit liegen auf
`Statusbasis/quality`; `Statusbasis/availability` enthält retained online/offline
mit Last Will. Es werden nur gültige numerische Werte publiziert. Eine leere
MQTT-Passworteingabe erhält das Passwort nur bei identischem Broker/Port/TLS/
Benutzer. Neue Verbindung: neues Passwort oder ausdrücklich entfernen.

Vor produktiver Umstellung einen vorhandenen Herausgeber desselben Topics
beenden. [Register, Topicvertrag und Energiegrenzen](docs/telemetry-mqtt-2026-12-25.md).

## Internen oder externen Modbus-Proxy wählen

**Intern:** unter AlphaESS die direkte Geräte-IP, Port und Geräte-ID eintragen,
unter „Modbus-Proxy für den AC-THOR“ aktivieren, Listen-Port und zugelassene
AC-THOR-IP setzen. Speichern startet das Gateway neu. Der spätere AC-THOR-Zugang
verwendet dann die WLAN-IP des ESP und diesen Listen-Port; die Geräte-ID bleibt
die konfigurierte AlphaESS-ID. Der Proxy bindet ausschließlich an die aktuelle
Standort-WLAN-Adresse, nicht an den Einrichtungs-AP. Die Website ändert keine
AC-THOR-Einstellung.

**Extern/HASS:** internen Proxy ausschalten und den AlphaESS-Endpunkt auf
„Über externen Proxy“ mit dessen Adresse/Port setzen. Ein Proxywechsel ist
bewusst; die Firmware verwendet keinen automatischen Direktzugriff als Ersatz.
Beide Betriebsarten sind dauerhaft ohne Neubau konfigurierbar.

Der interne Proxy leitet nur gültige FC03-Abfragen der konfigurierten Geräte-ID
weiter. Schreib-/Mischfunktionen werden lokal abgewiesen. Fehler und Ausfälle
liefern keine alten Messwerte als erfolgreiche Antwort. Kurze und persistente
Clientverbindungen werden unterstützt. [Grenzen und Prüfbericht](docs/internal-proxy-2026-12-25.md).

## Noch offen

AlphaESS-Tagesenergien, weitere Modellregister und Wallboxdaten;
reale Proxyabnahme; Übernahme bestehender HASS-Energiezähler; produktive
Topic-/Unitzuordnung, reale Broker-/TLS-/NVS-/Dauerabnahme und Releasepakete.
Der externe Proxy ist als konfigurierbarer Leseendpunkt verwendbar.

Keine Zusage einer vollständigen HASS-Ablösung oder eines sicheren
OTA-Wiederanlaufs ohne die noch ausstehende Hardwareabnahme.
[Entwicklungsplan und Herkunft](docs/alphaess2mqtt-development.md),
[Prüfbericht des ersten Builds](docs/verification-0.1.0-dev.md),
[Website und Prüfergebnisse](docs/website-2026-12-25.md).

## Prüfen und bauen

Mit ESPHome **2026.10.1**:

```sh
bash tools/test.sh
esphome config firmware/esp32.yaml
esphome compile firmware/esp32.yaml
python3 tools/check_ota_clients.py firmware/.esphome/build/alphaess2mqtt/src/main.cpp
python3 tools/check_partitions.py firmware/.esphome/build/alphaess2mqtt/partitions.csv firmware/.esphome/build/alphaess2mqtt/build/alphaess2mqtt.bin
```

Die Hosttests benötigen C++17/Clang, Python 3 und Node.js. Sie verwenden ausschließlich simulierte Modbus-Server auf
127.0.0.1 (Modbus und HTTP). Sie verbinden sich weder mit Geräten noch mit einem MQTT-Broker.
Reale USB-Installationen und Tests benötigen einen separaten Geräteauftrag. Ein Stable-Release installiert nichts auf Geräten.

Website ohne ESP32 prüfen:

```sh
python3 tools/preview_website.py
```

Dann `http://127.0.0.1:8766/` öffnen. Alle Werte, Konfigurationsänderungen,
Neustarts und Updateinstallationen sind ausdrücklich simuliert und nur im
Arbeitsspeicher der Vorschau. Die Vorschau bindet ausschließlich Loopback
und verbindet sich mit keinem Gerät. Zustände: `/?scenario=stale`,
`/?scenario=empty`, `/?scenario=offline` oder `/?scenario=disconnected`.
Nach HTML-Änderungen `python3 tools/generate_page.py` ausführen; der Testlauf
prüft, dass eingebettete Seite und HTML übereinstimmen.

## Grundlage und Lizenz

Ausgangspunkt: öffentlicher FRITZ2MQTT-Commit
`05e19e096f2761c49824ff9ab40f7542c2f7247d`. Seine Historie bleibt nachvollziehbar;
FRITZ-spezifische Geräte-/Stellpfade sind aus dem neuen Firmwarebaum entfernt.
Die lokale ESPHome-HTTP-Komponente und die angepasste OTA-Policy behalten ihre
Herkunft. [GPLv3](LICENSE), [Fremdkomponenten](THIRD_PARTY_NOTICES.md).

## WLAN-Suche und Messwertauswahl

Unter Einrichtung startet **WLANs suchen** eine asynchrone Netzsuche. Beide
Profile bieten die gefundenen SSIDs mit Signalstärke und Schutzstatus an.
Eine Auswahl verändert nur den Entwurf; SSIDs können weiterhin manuell
eingetragen werden. Erst Speichern übernimmt das Profil und startet neu.

MQTT bietet 21 AlphaESS-Felder, sechs AC-THOR-Felder, vier daraus abgeleitete
Boiler-/Pufferwerte und den separat wählbaren Oxolon-JSON-Verbund. Jeder Eintrag
hat Aktivierung und vollständiges Zieltopic. Der globale MQTT-Schalter bleibt
standardmäßig aus. Alte Topicbasen werden bei Schema-5-Übernahme auf dieselben
Zieltopics abgebildet; vorherige NVS-Datensätze bleiben als Rückweg erhalten.
[Umfang und Prüfung](docs/wifi-routing-ui-2026-12-26.md).

Die MQTT-Messwertliste zeigt die zuletzt empfangenen Werte mit Einheit,
Datenalter und Gültigkeit unabhängig von der MQTT-Freigabe. Unvollständige
Tagesenergien sind als beobachtete Anteile gekennzeichnet.

Die [getrennten Topic-Vorbelegungen](docs/topic-defaults-0.1.4.md) erlauben
verschiedene Oxolon-Units und weiterhin individuelle Zieltopics pro Messwert.

Das [AC-THOR-JSON ab 0.1.5](docs/acthor-json-0.1.5.md) entspricht dem
fünfteiligen HASS-Vertrag einschließlich beobachteter Tagesenergien.
