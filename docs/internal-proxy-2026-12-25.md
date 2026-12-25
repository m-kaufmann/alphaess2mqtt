# Interner lesender Modbus-Proxy

Folgeauftrag: AC-THOR soll AlphaESS über den ESP32 auslesen können. HASS bleibt
als externer Proxy wählbar. Kein Geräteupload, keine Geräteparameteränderung
und keine produktive MQTT-Veröffentlichung.

Bewusste Grundlage ist Firmware-Stand 2931401 mit Messwerten/MQTT in Entwurfs-
PR 1 und der abhängigen Oxolon-Einbindung in PR 38. Beide Aufgabenbranches
werden im dokumentierten initialen Paket fortgeführt; kein Merge erforderlich
oder beauftragt. Die ursprüngliche FritzGateway-Firmware bleibt unverändert.

Vorgesehen: standardmäßig ausgeschalteter TCP-Listener, konfigurierbarer Port
und zugelassene AC-THOR-IPv4, genau zwei begrenzte Clientplätze. Ausschließlich
FC03, feste MBAP-/PDU-Grenzen, ein offener Auftrag je Client, Original-TID für
Clientantworten und eigene Upstream-TIDs. Schreib-/Mischfunktionen werden vor
jedem Upstreamzugriff abgefangen. Keine gecachten Ersatzantworten.

Im internen Modus verwaltet genau ein Worker Listener/Clients und eine
persistente AlphaESS-Verbindung; eigene Abfragen werden dazwischen seriell
ausgeführt. Externe Aufträge erhalten Vorrang mit begrenzten Serien, damit
eigene Messungen weiter Gelegenheit bekommen. Feste Fristen begrenzen
Fragmentierung, inaktive Clients, Warteschlange und Upstreamzugriff. WLAN-
Wechsel, Neustart und OTA schließen den Dienst und verwerfen alte Antworten.

Intern bedeutet direkter AlphaESS-Upstream, kein automatisches Umgehen oder
Verketten eines konfigurierten externen Proxys. Selbstadressen, gleiche
Upstream-/Clientadresse und Konflikte mit HTTP/OTA werden abgefangen. Extern
bedeutet deaktivierter ESP-Listener und bisheriger konfigurierbarer Endpunkt.
Website zeigt Betriebsart, Listener, aktive Clients und Fehlerzähler.

Prüfweg: pure Framing-/Schreibsperren-/Konfigurationstests mit Sanitizern,
portable Hosttests desselben Proxy-Kerns mit lokalen Modbus-Simulatoren:
kurze und persistente Verbindungen, Fragmente, parallele Clients/TIDs,
Überlast/Timeouts, Upstreamausfall/Wiederverbindung, Rohdaten und Exceptions,
gemeinsamer Upstream mit eigenen Abfragen, Pausen/Generationen, Schleifenschutz;
Websiteprüfung und vollständiger ESP32-Build mit OTA-Partitionsprüfung und CI.
Reale AC-THOR-/WLAN-/Proxy-/Dauerabnahme folgt am späteren ESP.
