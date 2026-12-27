"""Check actual ESPHome-generated wiring so binary OTA cannot inherit 15 seconds."""
from pathlib import Path
import re
import sys


def verify(source):
    # Read executable statements only; configuration comments are not evidence.
    code = re.sub(r"//[^\n]*", "", source)
    def argument(instance, method):
        values = re.findall(r"\b" + re.escape(instance) + r"->" + method + r"\(([^;()]*)\);", code)
        if len(values) != 1:
            raise ValueError(f"Expected exactly one {instance}->{method}")
        return values[0].strip()

    manifest = argument("gateway_firmware_update", "set_request_parent")
    ota = argument("gateway_firmware_update", "set_ota_parent")
    binary = argument(ota, "set_parent")
    if manifest == binary:
        raise ValueError("Manifest and binary OTA must use separate HTTP clients")
    manifest_ms = int(argument(manifest, "set_timeout").rstrip("UL"))
    binary_ms = int(argument(binary, "set_timeout").rstrip("UL"))
    if manifest_ms != 15000 or not 120000 <= binary_ms <= 300000:
        raise ValueError(f"Unsafe HTTP deadlines: manifest={manifest_ms}, OTA={binary_ms}")
    for client in (manifest, binary):
        if argument(client, "set_verify_ssl") != "true":
            raise ValueError("TLS verification must remain enabled")
    if argument("gateway_firmware_update", "set_update_interval").rstrip("UL") != "4294967295":
        raise ValueError("Automatic update checks must remain disabled")
    return manifest_ms, binary_ms


if __name__ == "__main__":
    manifest, binary = verify(Path(sys.argv[1]).read_text())
    print(f"Generated OTA wiring verified: manifest {manifest} ms; binary {binary} ms; TLS verified; explicit update checks")
