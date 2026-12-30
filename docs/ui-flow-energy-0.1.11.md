# Gateway UI: setup, data flow and source-specific AC-THOR energy

## Scope and baseline

Start from current main 48aa2ff (Stable 0.1.10). Move all device/connection,
PV-meter, proxy and Boiler/Puffer configuration to Einrichtung. Messwerte &
Topics retains two device tabs with measured values, per-value enable flags,
editable complete topics and their bases. Make upstream AlphaESS server,
ESP listener and allowed AC-THOR client roles explicit; external/HASS route
remains selectable. Hide irrelevant AC-THOR Modbus fields for HTTP without
changing stored values or removing Modbus support. Clarify diagnostic direction
and never label the client IP as the proxy server.

Append four optional AC-THOR scalar daily-energy routes (Boiler/Puffer x
solar/grid); preserve every existing route ID, topic, enable flag, JSON contract,
endpoint, proxy and credential. New routes are disabled. Handle schema migration
with real ArduinoJson regression tests, keeping incomplete days explicit.

## Verification

- Inspect current routing/HTTP/proxy code and configuration read-only.
- Draft PR first, then implementation; host/transport/JSON migration tests.
- UI placement, accessible labels, route drafts and desktop/mobile review.
- ESP32 build, OTA partitions and existing update wiring; no device upload,
  live configuration writes or MQTT test publication.
- Root integration PR records the UI decision and checked submodule reference.

Planning commit: git diff --check; implementation begins after draft PR exists.
