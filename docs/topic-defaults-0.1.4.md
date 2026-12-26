# Getrennte MQTT-Vorbelegungen · 0.1.4

Beauftragt: eine Topicbasis für AlphaESS und eine weitere für AC-THOR, damit
Messwerte in getrennte Oxolon-Units gehen können. Die Basis ist eine
Vorbelegung; jedes vollständige Zieltopic bleibt individuell änderbar.
Das ersetzt den zunächst angekündigten gemeinsamen, zwingenden Präfix.

Fortsetzung auf 315d25d (Speicherhinweise) im weiterhin offenen initialen
Firmware-PR 1, basierend auf Stable 335581f. Die neue Firmware wird wie zuletzt
über den Stable-Kanal bereitgestellt; die Installation bleibt beim Benutzer.
Keine Änderung an HASS, AC-THOR, FritzGateway oder Geräteeinstellungen.

## Bedienung und Migration

- Zwei sichtbare Basisfelder: AlphaESS und AC-THOR. Vorbelegung ist jeweils
  `Basis/Messwertschlüssel`, z.B. `oxolon/L/30/alphaess/grid_power` und
  `oxolon/L/28/acthor/power`. Keine Location oder Unit ist fest eingebaut.
- Das Textfeld jeder Zeile zeigt das vollständige Zieltopic. Genau dieser
  Text wird veröffentlicht; kein weiterer versteckter Präfix wird ergänzt.
- Bei einer Basisänderung folgen leere und bisher unveränderte Standardtopics
  der betreffenden Quelle. Individuelle Ziele bleiben unverändert, auch bei
  Wechsel der anderen Gerätebasis. „Vorbelegung übernehmen“ setzt nur die
  betreffende Zeile im Entwurf zurück. Kein Speichern oder Publish dadurch.
- Gespeicherte vollständige Topics werden beim Update erhalten. Vorhandene
  unabhängige Topics werden nicht automatisch in andere Units verschoben.
  Leere deaktivierte Felder können beim Laden als Vorbelegung angezeigt werden;
  sie werden nur bei aktiviertem Messwert und globaler MQTT-Freigabe ausgegeben.
- Die Gateway-Statusbasis bleibt separat, ausdrücklich als solche bezeichnet.
  Bei leerer Statusbasis wird `AlphaESS-Basis/gateway`, ersatzweise die AC-THOR-
  Basis, als Entwurf vorgeschlagen. Individuelle Statusbasen bleiben erhalten.
- Abschließende Schrägstriche an den beiden Vorbelegungsbasen werden entfernt.
  Vollständige Topics und Statusbasis behalten ihre bisherige strenge Prüfung.
- Schema 6 ergänzt `mqtt.acthor_base`; `mqtt.alpha_base` dient als AlphaESS-
  Vorbelegung. NVS schreibt config_v6 und liest weiter v5/v4/v3/v2/v1. Aktuelle
  Routing-Einträge bleiben vollständige Topics. Passwörter werden nicht gelesen.

## Prüfungen

Node-Regressionen: beide Unitpfade, Normalisierung, Basiswechsel nur für
Standardtopics, Erhalt individueller Ziele und ungültige zweite Basis.
C++-Regression: beide endgültigen Topicpfade werden exakt verwendet, keine
zusätzliche Präfixbildung, gültige/ungültige AC-THOR-Basis. Simulator-/JSON-
Regressionen und vollständiger Firmwarebuild vor Stable-Veröffentlichung.
Browserprüfung: getrennte Gerätebasen, manuelle Ausnahme, Rücksetzen einer
Zeile, Speichern/Wiederladen und weiterhin deaktiviertes MQTT im Simulator.

Browsernachweis erfolgreich: getrennte AlphaESS-/AC-THOR-Pfade, Basiswechsel
bei erhaltenem individuellen Topic, zeilenweises Rücksetzen und persistentes
Speichern/Wiederladen. MQTT blieb im Simulator aus; alle sichtbaren Text-/
Auswahlfelder maßen 44 Pixel. Reale Geräte-Konfigurationen wurden nicht verändert.

OTA wie bisher über System / Firmware → Nach Updates suchen → 0.1.4 bestätigen
→ Update installieren. Stable-Manifest und ältere Kompatibilitätsquelle zeigen
auf dieselbe versionierte Datei. Die Installation führt der Benutzer selbst aus.
