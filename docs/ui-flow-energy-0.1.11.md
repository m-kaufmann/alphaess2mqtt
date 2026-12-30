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

## Implemented behavior

Einrichtung now contains all connections, proxy setup, PV-meter role and the
Boiler/Puffer assignment. The unified AlphaESS selector serializes to the same
existing flags: ESP proxy=(enabled,true / via_proxy,false), external proxy=
(enabled,false / via_proxy,true), standalone direct=(both false). Changing this
selection never replaces addresses. AlphaESS host/port/unit remain the upstream
parameters; proxy IP is the ESP WLAN address; client_ip remains an incoming
client allowlist, not the upstream destination. TCP/proxy execution code is not
changed. AC-THOR HTTP hides Modbus route and unit fields and preserves the
saved unit on submission; Modbus selection still exposes them.

Diagnostics show the direction of read requests, both server/client addresses,
and distinguish an open client connection from historical request counts.
New sources append at route indices 43–46. Existing 43 entries including JSON
at index 42 remain unchanged. Configuration schema 8 loads v1–v7 without writing
NVS at boot; only an explicit save writes config_v8, retaining older keys.
Actual ArduinoJson tests cover v5/v6/v7/v8, malformed inputs and request bounds.

The four optional scalar kWh topics are boiler_solar_energy_today,
boiler_grid_energy_today, puffer_solar_energy_today, puffer_grid_energy_today.
They use independently observed source totals from 0.1.10, require valid source
power and a complete current day, and never turn missing data into zero.
Partial observations remain visible with an explicit no-export note. Existing
five-field Oxolon JSON still contains total Boiler/Puffer energy, not fractions.

Host ASan/UBSan and 25 Python tests passed. Website helpers and actual decoder/
migration tests passed. The isolated browser Save/restart preserved upstream,
proxy, AC-THOR endpoint, stored HTTP-irrelevant unit and a custom JSON topic;
new routes remained off. All visible input/select fields measured 44 px.
390-pixel mobile view had no horizontal page overflow. No live settings changed.
Version 0.1.11 is prepared for Stable publication; installation remains a separate user action.

## Build verification

ESPHome 2026.10.1 / ESP-IDF 5.5.6: OTA app 1162560 bytes, static DRAM 52284
bytes. Two 1835008-byte OTA slots and NVS layout retained. Generated clients:
manifest 15000 ms, binary download 120000 ms, TLS verified, manual checks only.
Post-build actual ArduinoJson tests passed. No changes to internal_proxy.cpp,
modbus_proxy.h, acthor_http.h, acthor_json.h, day_energy.h or the device read
worker compared with Stable 0.1.10. Complete live configuration remained equal
in the final read-only comparison: installed 0.1.10, revision 11, MQTT connected.
