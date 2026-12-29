# Stable 0.1.7

Freigabeauftrag vom Benutzer: den geprüften Entwicklungsstand 77e4828 aus
Entwurfs-PR 2 im Stable-Kanal bereitstellen. Installation ausschließlich durch
den Benutzer. PR 2 bleibt ausdrücklich abhängig von PR 1; kein stiller Merge.
Main enthält weiterhin den älteren Bootstrap. Gegenüber dem geprüften Stand
werden für diese Veröffentlichung nur Versionskennzeichnung und Release-
Dokumentation geändert, keine Messwert-/Transport-/Konfigurationslogik.

## Erhalt bestehender Einstellungen

NVS-Partition, WLAN-Profile, Geräteendpunkte, Proxywahl und Broker-Zugangsdaten
bleiben erhalten. Die bestehende MQTT-Freigabe wird weder ein- noch ausgeschaltet.
Schema 7 liest die bisherigen Konfigurationen weiter. Die 32 bisherigen
Messwertausgaben werden über ihre IDs auf die erweiterte Liste abgebildet:
Topics und Enabled-Flags bleiben unverändert. Alle elf neuen Ausgaben bleiben
deaktiviert. Auch alte implizite Vorbelegungen schalten neue Ausgaben nicht ein.

Dies ist durch den tatsächlichen ArduinoJson-Migrationsweg v6/v7 sowie die
bestehenden Passwort-/Topic-/MQTT-Regressionsprüfungen abgesichert. config_v6
und ältere Konfigurationen bleiben als Rückfall erhalten; erst ausdrückliches
Speichern in der neuen Website schreibt config_v7. Die Veröffentlichung liest
oder verändert keine produktiven Geräteeinstellungen und sendet nichts an MQTT.

## Umfang und Grenzen

Eigenes Register Messwerte & Topics mit AlphaESS-/AC-THOR-Unterregistern,
Topicbasen und Geräteoptionen. Blaue Messwert-/Erfolgspalette, optionales PV4,
getrennte Leistungsrichtungen und sechs qualifizierte Tagesenergiewerte.
[Register, Berechnungen und Grenzen](alphaess-app-values.md) bleiben maßgeblich:
kein Import früherer App-/HASS-Werte; unvollständige Tagesanteile bleiben
gekennzeichnet. Zählerrundung und Hausleistungsintegration können Abweichungen
von der App verursachen. Die erste reale PV4-/Tagesenergieabnahme bleibt bis
zur späteren Benutzerinstallation offen.

## Bereitstellung

Versionierte OTA-/Factorydateien, Manifest, Prüfsummen, Buildmetadaten,
Projekt-/Abhängigkeitsquellen und Lizenzen. Stable- und Kompatibilitätsmanifest
zeigen auf dieselbe geprüfte OTA-Datei. Frühere Versionsdownloads bleiben.
Die Versionsprüfung installiert nichts. Benutzerweg: System / Firmware,
Nach Updates suchen, Version 0.1.7 bestätigen und selbst installieren.

Erforderliche Prüfungen: vollständige Hosttests, ESP32-Build mit unveränderter
4-MiB-/OTA-/NVS-Aufteilung, CI, konkrete OTA-Policy und öffentliche Dateiprüfung.
Ergebnisse werden im PR und in den Build-/Prüfmetadaten dokumentiert.

## Lokale Releaseprüfung

Vollständige Hostprüfung erfolgreich: ASan/UBSan, 22 Python-TCP-/HTTP-/Proxy-/
Codegeneratorprüfungen, Website-Regressionsprüfungen sowie tatsächliche ArduinoJson-
Decoder-/Routenmigrationstests. Der Stable-Build mit ESPHome 2026.10.1/ESP-IDF
5.5.6 ist erfolgreich: App 1154128 Byte, zwei OTA-Slots je 1835008 Byte,
unveränderte NVS-Partition, statisches DRAM 51876 Byte. Gegenüber 77e4828 sind
keine Änderungen an Komponenten oder fachlichen Tests enthalten. Öffentliche
Prüfsummen, konkrete OTA-Policy und CI werden vor Veröffentlichung geprüft und
abschließend im PR dokumentiert.
