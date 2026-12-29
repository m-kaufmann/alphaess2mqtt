# WLAN-Suche, Messwerttopics und UI · 0.1.2-dev

Fortsetzung des initialen Änderungspakets in Entwurfs-PR 1 auf Grundlage
15bf584 (HTTP-Leseadapter). Die Oxolon-Einbindung bleibt im abhängigen
Entwurfs-PR 38. Kein Wechsel auf main und keine Freigabe zur Veröffentlichung
von Firmwaremanifesten. USB-Installation auf dem vorhandenen Gerät wurde für
dieses Paket ausdrücklich beauftragt; konkrete Gerätedaten und die Abnahme
stehen ausschließlich im privaten Oxolon-Repo.

## Verhalten

- „WLANs suchen“ startet nur auf Anforderung einen asynchronen ESP-IDF-Scan.
  Die bestehende WLAN-Konfiguration bleibt bestehen; kein Aufruf der
  ESPHome-Neuverbindungsroutine. Ergebnisse kommen über den offiziellen
  Scan-Listener, höchstens 32 eindeutige sichtbare SSIDs, stärkstes Signal
  zuerst. Timeout 20 s, erneute Suche frühestens nach 10 s. Origin-/CSRF-
  geschützter POST startet, GET liest nur den Ergebnis-Cache.
- Beide WLAN-Profile bieten dieselbe Ergebnisliste mit Signalstärke und
  Schutzstatus. Auswahl setzt die SSID im Formular; Speichern übernimmt sie.
  Manuelle Eingabe bleibt möglich. Kein Lesen von WLAN-Passwörtern.
- Messwerte: 21 AlphaESS-Felder, sechs AC-THOR-Felder, Boiler-/Pufferleistung,
  deren Tagesenergien und separat der bestehende Oxolon-JSON-Verbund.
  Jeder Eintrag hat Aktivierung und ein vollständiges Zieltopic. Der globale
  MQTT-Schalter bleibt maßgeblich. Keine Abonnements oder Steuerbefehle.
- Nur frische, gültige und endliche Werte werden ausgegeben. Unvollständige
  Tagesenergien werden ausgelassen. Identische aktive Topics und Kollisionen
  mit quality/availability werden abgelehnt. QoS 0, ohne Retain für Messwerte.
- Schema 5 speichert 32 geordnete, benannte Routeneinträge. Alte AlphaESS-
  Topicbasen werden auf genau dieselben Feldtopics abgebildet; das bisherige
  AC-THOR-JSON bleibt ein separater Eintrag. Neue Konfiguration schreibt
  config_v5, liest weiterhin v4/v3/v2/v1. Bodylimit 12 KiB, JSON-Ausgabe 16 KiB.
- Der Öffnungszustand „Weitere Messwerte“ und fokussierte Summary bleiben
  beim Neuaufbau der Karten erhalten. Text-, Zahlen- und Auswahlfelder haben
  explizit 44 Pixel Höhe einschließlich Safari; Checkboxen bleiben passend.
- HASS, AC-THOR, FritzGateway und produktive MQTT-Einbindungen werden durch
  dieses Paket nicht geändert. AlphaESS bleibt am externen HASS-Proxy.

## Prüfungen vor USB

Hosttests mit ASan/UBSan, 21 TCP-/HTTP-/Proxy-Simulatorfälle, echte ArduinoJson-
Tests, Website-Syntax und Validierung erfolgreich. Neue Regressionen prüfen
selektive Topics, einzelne AC-THOR-Felder, unvollständige Tagesenergie,
Topic-Kollisionen und global deaktiviertes MQTT. Docker-Build ESPHome
2026.10.1/ESP-IDF 5.5.6 und Partitionsprüfung werden vor Installation wiederholt.

Browserabnahme der lokalen Simulation: Suche findet WLANs mit RSSI/Schutz,
Auswahl übernimmt nur den Entwurf. Speichern erhält eine ausgewählte Route
und deren Topic bei weiterhin ausgeschaltetem MQTT. Alle sichtbaren Input-
und Select-Felder messen 44 Pixel; offener Messwertbereich bleibt über mehrere
Drei-Sekunden-Aktualisierungen offen. Kein produktiver MQTT-Test beauftragt.

## Ergänzung 0.1.3-dev: Messwerte direkt bei den MQTT-Topics

Auf Grundlage e8bde51 im selben initialen Entwurfspaket zeigt jede Zeile unter
„Messwerte und Zieltopics“ den letzten bekannten Wert mit Einheit, Datenalter
und Gültigkeit. AlphaESS-/AC-THOR-Felder verwenden ihre einzelne Messqualität.
Boiler-/Pufferleistungen folgen der gespeicherten Relaiszuordnung; Tagesenergien
zeigen bei fehlender Vollständigkeit den beobachteten Anteil mit Datum und
klarer Ausgabesperre. Der JSON-Verbund zeigt seine enthaltenen Messwerte;
unvollständige Tagesenergien bleiben darin ausgelassen.

Die Anzeige verwendet ausschließlich die vorhandenen lokalen Statusdaten und
funktioniert bei ausgeschaltetem MQTT. Kein neuer Geräteabruf, MQTT-Versand
oder Konfigurationsschreibvorgang wird dadurch ausgelöst. Aktualisierungen
ersetzen nur Wert-/Statustexte, erhalten also Checkboxen, Topics und Fokus.
Unbekannt bleibt „—“, Null bleibt Null; alte Werte bleiben als nicht aktuell
sichtbar. Zahlreiche Zeilen bilden keine eigene Live-Region, damit Screenreader
bei periodischen Aktualisierungen nicht ständig unterbrochen werden.

Regressionen: Einheiten, Null/Unbekannt, einzelne Gültigkeit, alte Werte bei
Verbindungsausfall, Relaiszuordnung, vollständige/unvollständige Tagesenergien
und JSON-Feldumfang; zusätzlich Browserprüfung mit ungespeichertem Topic und
fokussiertem Eingabefeld über mehrere Aktualisierungen.
