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
