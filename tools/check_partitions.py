"""Verify the generated 4 MiB layout and actual app size before any device upload."""
import csv
import pathlib
import sys


def number(text):
    text = text.strip()
    scale = {"K": 1024, "M": 1024 * 1024}.get(text[-1:].upper(), 1)
    return int(text[:-1] if scale != 1 else text, 0) * scale


def main():
    partitions = []
    end = 0
    for row in csv.reader(pathlib.Path(sys.argv[1]).read_text().splitlines()):
        if not row or row[0].lstrip().startswith("#"):
            continue
        name, kind, subtype, offset, size = [v.strip() for v in row[:5]]
        alignment = 65536 if kind == "app" else 4096
        start = number(offset) if offset else (end + alignment - 1) // alignment * alignment
        length = number(size)
        if start < end or start + length > 4 * 1024 * 1024:
            raise SystemExit("Overlapping or oversized flash partition")
        partitions.append((name, kind, subtype, start, length))
        end = start + length
    slots = [p for p in partitions if p[1] == "app" and p[2] in ("ota_0", "ota_1")]
    if len(slots) != 2 or {p[2] for p in slots} != {"ota_0", "ota_1"}:
        raise SystemExit("Exactly two OTA application slots required")
    for subtype in ("nvs", "ota"):
        if not any(p[1:3] == ("data", subtype) for p in partitions):
            raise SystemExit("Missing persistent/OTA metadata partition")
    app_size = pathlib.Path(sys.argv[2]).stat().st_size
    if app_size <= 0 or any(app_size > p[4] for p in slots):
        raise SystemExit("Firmware does not fit both OTA slots")
    print(f"4 MiB layout verified; app {app_size} bytes; OTA slots {[p[4] for p in slots]}; NVS retained")


if __name__ == "__main__":
    main()
