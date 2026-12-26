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

icons = '#pragma once\nnamespace esphome::alphaess_gateway {\n'
for name, symbol in [('favicon.svg', 'GATEWAY_FAVICON'), ('apple-touch-icon.png', 'GATEWAY_TOUCH_ICON')]:
    data = (folder / 'icons' / name).read_bytes()
    icons += 'static const unsigned char ' + symbol + '[] = {\n'
    icons += '\n'.join(','.join(str(v) for v in data[i:i+24]) + ',' for i in range(0,len(data),24))
    icons += '\n};\n'
icons += '}\n'
icon_target = folder / 'gateway_icons.h'
if '--check' in sys.argv:
    if not icon_target.exists() or icon_target.read_text() != icons:
        raise SystemExit('Embedded icons differ; run python3 tools/generate_page.py')
else:
    icon_target.write_text(icons)
