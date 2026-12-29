#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
json_include="${ARDUINOJSON_INCLUDE:-firmware/.esphome/build/alphaess2mqtt/managed_components/bblanchon__arduinojson/src}"
if ! test -f "$json_include/ArduinoJson.h"; then
  if test "${1:-}" = --if-available; then
    echo "ArduinoJson decoder tests run after the firmware build in CI (dependency not present in host job)."
    exit 0
  fi
  echo "Build firmware first: decoder tests require its actual ArduinoJson headers." >&2
  exit 1
fi
task_build=$(mktemp -d "${TMPDIR:-/tmp}/alphaess-http-json.XXXXXX")
trap 'rm -rf "$task_build"' EXIT
"${CXX:-clang++}" -std=c++17 -Wall -Wextra -Werror -pedantic -fsanitize=address,undefined -fno-omit-frame-pointer \
  -I components/alphaess_gateway -isystem "$json_include" tests/acthor_json_test.cpp -o "$task_build/json-test"
"$task_build/json-test"

"${CXX:-clang++}" -std=c++17 -Wall -Wextra -Werror -pedantic -fsanitize=address,undefined -fno-omit-frame-pointer \
  -I components/alphaess_gateway -isystem "$json_include" tests/routes_json_test.cpp -o "$task_build/routes-test"
"$task_build/routes-test"
