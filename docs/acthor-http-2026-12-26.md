# AC-THOR 9s: ausschließlich lesender HTTP-Adapter

Fortsetzung des initialen Firmware-Entwurfs-PR 1 auf a81eb90 mit abhängiger
Oxolon-Einbindung in PR 38. Beide main-Stände sind geprüft; bewusst bleibt
dieses zusammenhängende Paket auf den dokumentierten Aufgabenbranches.

HASS darf die bestehende AC-THOR-Modbus-Verbindung weiter verwenden. Der neue
ESP-Leseweg verwendet ausschließlich `GET /data.jsn`, ohne Parameter, Body,
Authentifizierung, Schreibbefehle oder Weiterleitungen. AlphaESS bleibt ein
unabhängiger Modbus-Leseendpunkt; eine HTTP-Auswahl ändert dessen Einrichtung
und den internen Proxy nicht. MQTT bleibt standardmäßig deaktiviert.

## Protokoll und Messwerte

HTTP/1.0 mit `Connection: close`, IPv4 und konfigurierbarem Port (Vorgabe 80).
Genau eine Verbindung je Lesezyklus, absolutes Gesamtzeitbudget drei Sekunden
einschließlich Connect, Header und Body. Höchstens 4096 Byte Header und 8192
Byte Body. HTTP 200 ist erforderlich. Content-Length oder Ende der Verbindung
begrenzt die Antwort. Mehrdeutige/doppelte Längen, abgeschnittene Antworten,
Redirects, Content-Encoding und Transfer-Encoding werden abgewiesen. Chunked
wird bewusst nicht unterstützt; das geprüfte Gerät liefert Content-Length.

Die JSON-Auswertung verwendet die ArduinoJson-Version des Firmwarebuilds,
begrenzte Verschachtelung und prüft das vollständige Dokument einschließlich
unerlaubter Nachlaufzeichen. Gerätekennung `ACTHOR` und 9s-Marker 1/2 sind
erforderlich; Marker 2 ist am vorhandenen 9s beobachtet. Andere Gerätetypen
werden nicht als kompatibel angenommen.

| Anzeigewert | HTTP-Feld / Behandlung |
| --- | --- |
| Leistungsteilstatus | `ps_state`, ganzzahlig; nicht als Fehlercode oder Modbus-Statusregister ausgegeben |
| Boiler/Puffer-Zuordnung (ab 0.1.10) | `schicht_flag`, numerisch 0/1, entsprechend dem bisherigen HASS-Register 1057. `rel1_out` ist keine solche 0/1-Zuordnung; beobachtet u. a. `0111` im Heizbetrieb. |
| Ausgänge L1–L3 | `load_state`, Format `1:0 2:1 3:0`; eigene Anzeigemaske mit Bit 0/1/2 für L1/L2/L3 |
| Gesamtleistung | `power_ac9`, ganze Watt, 0–18000 |
| Solaranteil | `power_solar_ac9`, ganze Watt, 0–18000 |
| Netzanteil | `power_grid_ac9`, ganze Watt, 0–18000 |

Sind alle drei Leistungen vorhanden, wird ihre Bilanz innerhalb 1 W geprüft.
Nullwerte bleiben gültige Nullen. Fehlende, null-, falsch typisierte oder
unplausible Einzelwerte werden einzeln ungültig; es gibt keinen Nullersatz.
Fehlerantworten liefern keine alten Werte als neue Messung. Vorhandene Frische-
und Tagesenergielogik bleibt erhalten; ein Neustart macht Tagesenergie teilweise.
Der HTTP-Adapter liest keine HASS-Tageszähler und steuert keine Heizleistung.

## Einrichtung und Rückweg

Website: AC-THOR-Leseprotokoll HTTP oder Modbus wählen. HTTP deaktiviert die
Modbus-Geräte-ID und externe Proxyroute für diesen Endpunkt; der Port bleibt
editierbar. Der Wechsel der Standardports 80/502 erfolgt automatisch, eigene
Ports bleiben erhalten. Übersicht und Diagnose benennen den tatsächlichen Weg.

Schema 4 speichert `acthor_http` unter `config_v4`. v3/v2/v1 bleiben erhalten.
Alte Datensätze behalten bewusst Modbus mit ihrem bisherigen Port und werden
nicht stillschweigend umgestellt. Erst ausdrückliches Speichern von HTTP/Port 80
aktiviert den neuen Weg. Neue neutrale Builds haben HTTP/Port 80 als Vorgabe,
aber weiterhin `0.0.0.0` und somit keine Gerätezugriffe.
WLAN-Geheimnisse werden nicht zurückgelesen; unveränderte Profile behalten sie.
Ein Downgrade verwendet den entsprechenden alten Datensatz, nicht neuere v4-
Änderungen. Kein automatischer Wechsel auf einen anderen Geräte-/Proxyweg.

## Prüfnachweis vor USB

- ASan/UBSan-Hosttests, bestehende Modbus-/Proxy-/Telemetrie-/Konfigurationstests
  und insgesamt 21 Loopback-Transport-/Proxytests erfolgreich.
- HTTP-Transport: ausschließlich festes GET, vollständige/fragmentierte und
  Close-begrenzte Antworten; falscher Status, Redirect, Kodierung, Längen,
  Größen und langsame Teilantworten gegen absolutes Zeitbudget geprüft.
- JSON mit den tatsächlichen ArduinoJson-Headern getestet: Geräteidentität,
  Typen, fehlend/null/Null, Teilgültigkeit, Textzustände und Leistungsbilanz.
  Dieser Test läuft zusätzlich verpflichtend nach dem Firmwarebuild in CI.
- Autorisierter einmaliger HTTP-Leseabruf eines echten 9s mit demselben C++-
  Transport und Decoder: HTTP 200, 2814 Byte, alle sechs Werte gültig.
- Websitevorschau: HTTP/Modbus, Standardports, gesperrte Modbus-Felder und
  Speichern/Wiederverbindung erfolgreich. Alle Vorschauwerte sind simuliert.
- ESPHome 2026.10.1 / ESP-IDF 5.5.6 gebaut: App 1116768 Byte, zwei OTA-Slots
  je 1835008 Byte, NVS 448 KiB; statisches DRAM 48844/180736 Byte.

USB-Installation erfolgt ausschließlich nach dem separaten Benutzerauftrag.
Anlagenspezifische Installationsnachweise gehören in das private Oxolon-Repo.
Keine HASS-/AC-THOR-Änderung, kein MQTT-Publish, kein Release oder OTA-Angebot.
