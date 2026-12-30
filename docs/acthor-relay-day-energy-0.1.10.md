# Stable 0.1.10: AC-THOR relay and daily energy correction

## Authorized scope and basis

Start from current main 91c1f00, Stable 0.1.9. Fix the HTTP relay decoder after
observing rel1_out="0111" during approximately 6 kW heating. Verify the actual
relay-bit meaning before assigning Boiler/Puffer. Show AC-THOR daily total
energies on the overview and investigate separate grid/solar daily portions.
The existing five-field Oxolon JSON must retain total Boiler/Puffer energy,
independent of supply source. Preserve all settings, full topics and MQTT flags.
Publish the verified next Stable; no device upload or device configuration change.

## Verification plan

- Compare vendor protocol/reference implementation and recorded HTTP responses.
- Regression tests for relay states, malformed responses, energy continuity,
  restart/migration, grid/solar split and unchanged five-field JSON totals.
- Website tests and desktop/mobile visual review with simulated values.
- Firmware build, partition/OTA limits and release manifest/hash verification.
- Commit/push the checked change, publish Stable 0.1.10, document limits.

Implementation starts only after the matching draft PR exists. This planning
commit is checked with git diff --check; runtime tests apply to implementation.

## Verified protocol findings

The existing HASS template uses holding register 1057 as its 0/1 assignment
(Boiler=0, Puffer=1 with the currently saved setting). The manufacturer's
[control documentation, page 2](https://download.my-pv.com/acthor/Documentation-Controls_AC-THOR_AC-THOR%209s_EN241205.pdf)
identifies this as stratification. The corresponding HTTP field is schicht_flag.
The real device in M2 returned schicht_flag=0 while rel1_out="0111" at 5908 W;
therefore neither decimal conversion nor selecting a bit from rel1_out is used.
The existing relay_state route ID is preserved; its UI caption is clarified.
Missing/invalid schicht_flag remains unknown; there is no guessed fallback.

Total energy continues using power_ac9. Independent integrations use
power_solar_ac9 and power_grid_ac9 (the device's attribution, not an independent
physical source measurement). They retain independent continuity and completeness.
Existing energy_v1 and config_v7 stay intact. The optional supply_v1 checkpoint
restores only already observed portions; older total energy is never assigned
retroactively to one source. No source-specific MQTT outputs are added or enabled.
The JSON contract remains exactly zeitstempel, puffer_leistung, boiler_leistung,
puffer_energie_heute and boiler_energie_heute, with the last two being TOTAL kWh.
The scalar daily routes retain their existing full-day gate; JSON includes marked
observed partial-day totals. Previous missed heating cannot be reconstructed.

## Validation

- ASan/UBSan C++ energy/proxy/configuration tests and 25 local Python tests.
- Actual ArduinoJson decoder and configuration/route migration tests.
- Regression from the observed 5908 W/0111/schicht_flag=0 response; invalid flag
  types remain invalid even if rel1_out looks like 0001.
- Mixed 2000 W solar + 4000 W grid example: source portions sum to 6000 W total
  integration, while the unchanged JSON publishes total kWh only.
- Website helpers cover known zero, unknown portions, partial days and offline.

Build, visual and publication checks are recorded below after completion.

## Build and UI review

ESPHome 2026.10.1 / ESP-IDF 5.5.6: OTA app 1157488 bytes, static DRAM 52060
bytes. Two 1835008-byte OTA slots and NVS layout retained. Generated clients:
manifest 15000 ms, binary download 120000 ms, TLS verified, manual checks only.
Local full host suite passed; post-build actual ArduinoJson tests passed.
Website reviewed with simulated data at desktop and 390-pixel mobile width;
no horizontal page overflow, matching total/source pairs and explicit partial-day
labels. The preview now serves the existing icons as the firmware already does.
No device update and no configuration POST or MQTT test publication performed.
