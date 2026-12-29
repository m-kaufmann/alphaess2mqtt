# ESPHome HTTP component

Source: ESPHome 2026.10.1, original combined GPL-3.0/MIT license retained.

Local changes:
- __init__.py: allow multiple independent HTTP clients; OTA binary downloads
  use 120 seconds while the manifest retains its 15-second absolute deadline.
- ota/ota_http_request.cpp: end the container on a non-200 OTA response.
- http_request_idf.h/.cpp and new http_deadline.h: absolute post-connect budget
  armed before request headers, stopped before SDK socket cleanup; RAII cleanup,
  negative header-length rejection and bounded body reads.

Other files are unchanged upstream sources. Update the pinned component as one
versioned unit. The upstream FRITZ2MQTT deadline was also used by its AHA worker.
That device-specific worker is not part of AlphaESS2MQTT; this component is
retained for HTTPS/update transport with its original license and corrections.
