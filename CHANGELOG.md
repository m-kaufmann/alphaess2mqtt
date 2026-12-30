# Änderungen

## 0.1.11 (unreleased)

- Einrichtung groups all connection, proxy, PV-meter and Boiler/Puffer options;
  device tabs retain only measurements, topic bases and complete target topics.
- Unified AlphaESS path selector clarifies shared ESP upstream, external/HASS
  proxy and standalone direct reads; addresses and execution paths stay intact.
- AC-THOR HTTP hides irrelevant Modbus settings without clearing stored values.
  Diagnostics distinguish proxy server and allowed client, with request direction.
- Four optional Boiler/Puffer solar/grid daily kWh outputs append disabled;
  schema 8 preserves v1–v7 settings and every existing route/topic/flag. Existing
  total-energy Oxolon JSON is unchanged; partial scalar days remain unpublished.

## 0.1.10

- AC-THOR HTTP: Boiler/Puffer uses `schicht_flag` as in the existing HASS
  calculation (register 1057), rather than interpreting `rel1_out` as a boolean.
  Heating responses such as `0111` no longer suppress JSON and daily integration.
- Overview shows Boiler/Puffer total daily energy plus separately observed
  solar/grid portions. New portions have their own checkpoint and remain marked
  incomplete after upgrade, restart or gaps; no fabricated historical allocation.
- Existing five-field Oxolon JSON still contains total Boiler/Puffer power and
  energy from all sources. Configuration schema, 43 route IDs, custom full topics,
  MQTT flags, proxy path and OTA transport remain unchanged. No new MQTT routes.

## 0.1.9 — PV-Skala und konsistente Hausbilanz

System-PV für das abgeglichene G3-T10-Profil auf 0,01 kWh/bit korrigiert.
Batterieentladung ist bereits korrekt und behält 0,1 kWh/bit. Momentaner
Hausverbrauch verwendet PV, Netz und Batterie; Tagesenergie die Bilanz der
fünf Energiezähler. Versionierte Checkpointmigration korrigiert PV-Delta und
Basiszähler gemeinsam und berechnet die Hausenergie neu. Alle Einstellungen,
Topics und MQTT-Freigaben bleiben erhalten; kein Geräteupdate.

## 0.1.8 — eigenes OTA-Downloadbudget

Der Firmwaredownload verwendet einen eigenen HTTPS-Client mit 120 Sekunden
Gesamtbudget. Die Manifestprüfung bleibt auf 15 Sekunden begrenzt. Damit wird
ein laufender Binärdownload nicht mehr nach 15 Sekunden abgebrochen. TLS- und
Prüfsummenprüfung, Rückfallschutz, Konfiguration und MQTT-Freigaben bleiben
erhalten. Große Konfigurationskopien im HTTP-Callback liegen auf dem Heap;
eine Compilergrenze schützt den kleinen HTTP-Taskstack. USB-Installation auf
ausdrücklichen Benutzerauftrag.

## 0.1.7 — Gerätereiter, blaue Messwerte und AlphaESS-Tagesenergien

Eigenes Register Messwerte & Topics mit AlphaESS-/AC-THOR-Unterregistern und
Topicbasen; getrennte Grundeinstellungen, gemeinsamer erhaltener Entwurf.
Alle grünen Messwert-/Erfolgsfarben durch kontrastreiches Blau ersetzt.
Optionales PV4, getrennte Leistungsrichtungen und sechs gekennzeichnete lokale
Tagesenergien für MQTT; Schema 7 erhält alle bisherigen Ausgaben und schaltet
neue Werte nicht automatisch ein. Stable-Freigabe für Benutzer-OTA; kein Geräteupload durch den Agenten.

## 0.1.6 — freigegebenes Blau-/Silberlayout

Neue Palette, silbergraue Erfolgsstatuszeile mit grünem Häkchen und neutraler
Vorschauhinweis. Eingebettetes SVG-Favicon und 180-px-Touchicon. Diagnose zeigt
Gateway-/Geräte-/Proxyadressen und bestätigte Verbindungen mit grünen Häkchen;
bei Abrufausfall werden diese sofort zurückgenommen. Alle Einstellungen,
Messwertberechnungen und Proxy-/MQTT-Abläufe bleiben unverändert.

## 0.1.5 — AC-THOR-JSON wie HASS

Oxolon-JSON enthält Zeitstempel, Boiler-/Pufferleistung in W und beide
beobachteten Tagesenergien in kWh auch bei unvollständig beobachtetem Tag.
Relaiszuordnung, Left-Integration und Tageswechsel bleiben erhalten.
Vollständigkeit steht separat in Status und Diagnose. Keine Null-Ersatzwerte
bei ungültigen Daten; kein automatischer Import von HASS-Zählerständen.

## 0.1.4 — getrennte MQTT-Vorbelegungen und Speicherhinweise

Getrennte Topicbasen für AlphaESS und AC-THOR belegen vollständige Zieltopics
vor. Jedes Ziel bleibt frei editierbar; Basisänderungen erhalten individuelle
Topics. Pro Messwert kann die Vorbelegung wieder übernommen werden. Schema 6
speichert beide Basen und erhält ältere NVS-Datensätze.

Bei ungespeicherten Änderungen steht der konkrete Sperrgrund bei der
Speichern-Schaltfläche. Ungültige Status-Topicbasen mit abschließendem Slash,
fehlende Messwerttopics, Broker und weitere Formularfehler werden erläutert.
Keine automatische Änderung oder Speicherung von Eingaben.

## 0.1.3 — Stable-OTA-Angebot

Veröffentlichung der WLAN-/MQTT-/Messwertanzeige für esp32-4mb-v1.
Neue Firmware nutzt direkt den Stable-Pfad. Bisherige Entwicklungsfirmware
erreicht dieselbe Stable-Datei über einen kompatiblen Testmanifest-Verweis.
Installation ausschließlich nach eigener Bestätigung auf dem Gateway.

## 0.1.3-dev — letzte Messwerte in der MQTT-Einrichtung

Jede MQTT-Zeile zeigt den letzten Messwert mit Einheit und Gültigkeit.
Aktualisierung erhält Auswahl, Topics und Eingabefokus. Boiler-/Pufferwerte
folgen der gespeicherten Relaiszuordnung; unvollständige Tagesenergien sind
als beobachtete Anteile kenntlich. Funktioniert bei deaktiviertem MQTT.

## 0.1.2-dev — WLAN-Suche, MQTT-Zieltopics und Website

Asynchrone WLAN-Netzsuche mit SSID-Auswahl für beide Profile. Pro Messwert
konfigurierbare MQTT-Aktivierung und vollständiges Zieltopic, Schema 5 mit
Migration der bisherigen Topicbasen und erhaltenem Rückweg. Der globale
MQTT-Schalter bleibt maßgeblich. Offene Messwertbereiche und Tastaturfokus
bleiben beim Aktualisieren erhalten. Text-/Zahlen-/Auswahlfelder sind auch
in Safari einheitlich 44 Pixel hoch.

## 0.1.1-dev — lesender AC-THOR-HTTP-Zugriff

Wählbares HTTP GET /data.jsn für AC-THOR 9s mit festem Leseweg, begrenzten
Antworten und absolutem Zeitbudget. Geprüfte JSON-Typen und Teilgültigkeit,
Relais-/Ausgangstextformate, Protokollanzeige und Schema 4 mit altem Rückweg.
AlphaESS bleibt unabhängig am externen HASS-Proxy; kein automatischer
Proxywechsel und kein standardmäßig aktiviertes MQTT.

## 0.1.0-dev — interner lesender Modbus-Proxy

Wählbarer ESP-Proxy mit konfigurierbarem Port und AC-THOR-IP, zwei begrenzten
Clientplätzen, FC03-Whitelist und gemeinsamer persistenter AlphaESS-Verbindung
für Telemetrie und AC-THOR. Eigene Upstream-TIDs, strenge Antwortzuordnung,
Fristen, Überlast-/Schleifen-/Schreibschutz und WLAN-/OTA-Generationen.
Externer HASS-Proxy bleibt unterstützt. Konfiguration Schema 3 mit v2/v1-
Rückfallquelle, Proxy-Diagnose und Host-Simulatorprüfungen. Kein Geräteupload.

## 0.1.0-dev — weitere AlphaESS-Messwerte und MQTT

Dokumentierte AlphaESS-Leistungen, SoC, Status und Gesamtenergiezähler mit
Frische pro Messwert; bewusste PV-Meter-Rolle für Gesamtsummen. Konfigurierbare
MQTT-Ausgabe für Oxolon mit TLS, numerischen Skalaren, AC-THOR-JSON und
getrennter Datenqualität/Verfügbarkeit. Keine MQTT-Steuereingänge.
Lückenbewusste AC-THOR-Tagesenergie und NVS-Checkpoints; unvollständige Werte
werden ausgelassen. Schema 2 liest alte Einrichtung und erhält den v1-Datensatz.

## 0.1.0-dev — eigene Gateway-Website

Eigene AlphaESS2MQTT-Oberfläche nach FritzGateway-Muster mit Messwertalter,
gespeicherter Einrichtung, zwei WLAN-Profilen, konfigurierbaren direkten oder
externen Proxy-Endpunkten, Diagnose und bestätigtem HTTPS-Pull-OTA-Ablauf.
Begrenzte JSON-Anfragen, Origin-/Tokenprüfung und Konfigurationsrevisionen.
Lokale simulierte Websitevorschau, JavaScript- und Konfigurationsregressionen.
Keine Änderung am bestehenden FRITZ2MQTT und kein Geräteupload.

## 0.1.0-dev — Entwicklungsbeginn

Eigener WLAN-Firmware-Einstieg, streng lesender Modbus-TCP-Kern und zwei
getrennte Adapter für konfigurierbare direkte oder externe Proxy-Endpunkte.
Begrenzte Antwortgrößen, absolute Zeitbudgets, geprüfte FC03-Antwortzuordnung
und simulierte Fehlerfälle. Eigene OTA-Projektgrundlage; noch keine
Hardwareinstallation, MQTT-Veröffentlichung oder Releasefreigabe.

Die ältere Git-Historie stammt aus FRITZ2MQTT und bezeichnet keine
AlphaESS2MQTT-Releases.
