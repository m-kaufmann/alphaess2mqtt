"""Embed the one canonical local website; --check verifies generated source."""
from pathlib import Path
import sys

root = Path(__file__).resolve().parents[1]
folder = root / "components/alphaess_gateway"
html = (folder / "gateway.html").read_text()
assert ')ALPHAESS_PAGE"' not in html
header = '#pragma once\nnamespace esphome::alphaess_gateway {\nstatic const char GATEWAY_PAGE[] = R"ALPHAESS_PAGE(' + html + ')ALPHAESS_PAGE";\n}\n'
target = folder / "gateway_page.h"
if "--check" in sys.argv:
    if not target.exists() or target.read_text() != header:
        raise SystemExit("Embedded page differs; run python3 tools/generate_page.py")
else:
    target.write_text(header)
