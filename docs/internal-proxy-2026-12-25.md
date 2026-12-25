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

## Implementierung und feste Grenzen

- Intern ist standardmäßig aus. Aktivieren benötigt einen direkten,
  konfigurierten AlphaESS-Upstream, dessen Geräte-ID, einen freien Listen-Port
  und genau eine erlaubte AC-THOR-IP. Port 80/3232, Loopback/Multicast,
  Selbstadressen, gleiche Upstream-/Clientadresse und der Einrichtungs-AP als
  Upstream werden abgewiesen. Der Listener bindet nur die aktuelle STA-Adresse.
- Zwei Clients, pro Client höchstens ein Frame und eine Antwort mit je 260 Byte.
  Weitere Verbindungen werden geschlossen. Aufträge anderer IPs oder Geräte-IDs
  gelangen nicht zum Upstream. Pipelining bleibt im TCP-Puffer und wird seriell
  abgearbeitet. Idlefrist 1500 ms, Fragmentfrist 1000 ms, Auftragsfrist ab erstem
  Byte 3000 ms, einzelner Upstreamzugriff höchstens 1000 ms.
- Ausschließlich FC03 und Mengen 1–125 ohne Adressüberlauf. Andere Funktionen,
  einschließlich FC16 und FC23, erhalten lokal Exception 01. Ungültige FC03-
  Parameter erhalten 03, falsches Ziel 0B. Nicht zuordenbare MBAP-Header schließen
  die Verbindung. Upstream-Exceptions werden unverändert mit Client-TID gegeben;
  Transport-/Framingfehler werden 0B. Es gibt keinen Messwertcache im Antwortweg.
- Derselbe AlphaESS-Worker besitzt Listener, Clients und genau eine persistente
  Upstream-Verbindung. Jede Anfrage bekommt eine eigene Upstream-TID; Client-
  TID und Rohregisterworte bleiben bei der Antwort erhalten. Fehler verwerfen
  die Upstream-Verbindung; der nächste Auftrag kann neu verbinden. Keine
  versteckte Wiederholung verlängert die Auftragsfrist.
- Eigene Messgruppen erhalten spätestens nach zwei abgearbeiteten externen
  Aufträgen eine Gelegenheit. Ihr Zyklusbudget bleibt drei Sekunden; bei hoher
  Last können einzelne Messwerte auslaufen, ohne dem AC-THOR alte Antworten zu
  liefern. Der AC-THOR-Reader für dessen eigene Messwerte bleibt unabhängig.
- WLAN-Verlust, IP-/Generationenwechsel, Neustart und OTA verwerfen Clients und
  offene Upstream-Antworten. Die UI/Hauptschleife verwendet nur feste Statistik-
  Snapshots. Zähler gelten seit dem letzten Start des Proxy-Workers bzw. seiner
  WLAN-Generation. Der AlphaESS-Worker erhält im internen Modus 12 KiB Stack;
  der Server reserviert feste Clientpuffer im Heap. Socketbudget einschließlich
  zwei Proxyclients, Listener, MQTT, HTTP/OTA, mDNS und SNTP: maximal 16.

Die Betriebsart wird durch Speichern und angekündigten Gateway-Neustart
angewendet. Extern/HASS schaltet den ESP-Listener vollständig aus und verwendet
den eingetragenen externen AlphaESS-Endpunkt. Ein übergeordnetes Netzwerk darf
keine absichtlich widersprüchlichen Weiterleitungen aufsetzen; die IP-Freigabe
ist keine Benutzeranmeldung oder Verschlüsselung des Modbus-Protokolls.

Konfigurationsschema 3 speichert `config_v3` und liest bei Bedarf v2/v1.
Vorherige Datensätze bleiben erhalten. Ein Downgrade verwendet den damaligen
Datensatz, nicht neuere v3-Änderungen. Ohne ältere Konfiguration ist der offene
Einrichtungs-AP der Rückweg; reale NVS-/OTA-Rückfallabnahme steht aus.

Protokollgrundlagen: [MODBUS Application Protocol V1.1b3](https://www.modbus.org/docs/Modbus_Application_Protocol_V1_1b3.pdf)
und [TCP/IP Implementation Guide V1.0b](https://www.modbus.org/docs/Modbus_Messaging_Implementation_Guide_V1_0b.pdf).

## Prüfung

Sanitizer-Tests prüfen die Whitelist für alle 256 Funktionsbytes sowie Grenzen,
Konfiguration, faire Zugriffsgelegenheiten und Schleifenschutz. Derselbe
portable Serverkern läuft im Host-Probeprogramm und im ESP-Worker. Zwölf Proxy-
Sockettests plus sechs Transporttests prüfen kurze Verbindungen, dauerhafte
und parallele Clients mit gleichen Client-TIDs, eigene Abfragen auf derselben
Upstream-Verbindung unter Last, Fragmentierung/Pipelining, maximale Frames,
ungültige Header, gültig aufgebaute FC16-/FC23-Schreibversuche, Adressfilter,
Überlast, Zeitbudgets, Ausfall/Exceptions/Wiederverbindung sowie verworfene
Antworten nach Pause oder schnellem Generationswechsel. Weitere Decoder-/MQTT-
und Website-Regressionen bleiben Bestandteil des gemeinsamen Hostlaufs.

Die lokale Websitevorschau wurde schmal und bei 1280 × 900 geprüft:
Aktivierung bleibt mit extern markiertem Upstream unzulässig; intern mit
direktem Ziel und AC-THOR-IP speichern, simulierten Neustart/Diagnose prüfen,
danach zurück auf einen externen Proxy speichern und Wiederverbindung prüfen.
Alle Browserdaten und Zustandsänderungen waren ausdrücklich simuliert; die
Vorschau öffnet keinen Modbus-Listener und verbindet sich mit keinem Gerät.

Vollständiger Docker-Build mit ESPHome 2026.10.1 / ESP-IDF 5.5.6 und
Partitionsprüfung erfolgreich: App 1108304 Byte, beide OTA-Slots jeweils
1835008 Byte, NVS 448 KiB, statisches DRAM 48836/180736 Byte. Das Socketbudget
16 wird vom generierten Profil übernommen. CI wird am aktuellen PR-Head
nachgeführt. Erst reale Hardware kann Laufzeit-Heap, WLAN-
Ausfälle, AC-THOR-Toleranzen, Parallelbetrieb und OTA-Wiederherstellung belegen.
Kein Geräteupload, HASS-/AC-THOR-Wechsel, produktiver MQTT-Publish, Release,
Merge oder Deployment.
