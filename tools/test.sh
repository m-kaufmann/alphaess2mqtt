#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
task_build=$(mktemp -d "${TMPDIR:-/tmp}/alphaess2mqtt-tests.XXXXXX")
trap 'rm -rf "$task_build"' EXIT
cxx=${CXX:-clang++}
flags=(-std=c++17 -Wall -Wextra -Werror -pedantic -fsanitize=address,undefined -fno-omit-frame-pointer -I components/alphaess_gateway)
"$cxx" "${flags[@]}" tests/modbus_read_test.cpp -o "$task_build/modbus-read-test"
"$task_build/modbus-read-test"
"$cxx" "${flags[@]}" tests/web_config_test.cpp -o "$task_build/web-config-test"
"$task_build/web-config-test"
"$cxx" "${flags[@]}" tests/telemetry_test.cpp -o "$task_build/telemetry-test"
"$task_build/telemetry-test"
"$cxx" "${flags[@]}" tests/alpha_day_energy_test.cpp -o "$task_build/alpha-day-test"
"$task_build/alpha-day-test"
"$cxx" "${flags[@]}" tests/proxy_test.cpp -o "$task_build/proxy-test"
"$task_build/proxy-test"
"$cxx" "${flags[@]}" -pthread tests/proxy_probe.cpp -o "$task_build/proxy-probe"
"$cxx" "${flags[@]}" tests/tcp_probe.cpp -o "$task_build/tcp-probe"
"$cxx" "${flags[@]}" tests/http_probe.cpp -o "$task_build/http-probe"
ALPHAESS_HTTP_PROBE="$task_build/http-probe" ALPHAESS_PROXY_PROBE="$task_build/proxy-probe" ALPHAESS_TCP_PROBE="$task_build/tcp-probe" python3 -m unittest discover -s tests -p 'test_*.py' -v
python3 -m py_compile components/alphaess_gateway/__init__.py tools/generate_page.py tools/preview_website.py
python3 tools/generate_page.py --check
node tests/website_test.js

bash tools/test_http_json.sh --if-available
