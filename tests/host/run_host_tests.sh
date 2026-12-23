#!/bin/sh
# Builds the firmware modules for the PC and runs the host test suite.
# Usage: ./run_host_tests.sh
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
ROOT=$(cd "$HERE/../.." && pwd)
OUT=${TMPDIR:-/tmp}/smart_watch_host_tests
g++ -std=c++11 -O1 -g -Wall -Wextra \
  -I"$HERE/shim" -I"$ROOT/firmware/smart_watch" \
  "$HERE/shim/shim.cpp" "$HERE/test_main.cpp" \
  "$ROOT"/firmware/smart_watch/buttons.cpp \
  "$ROOT"/firmware/smart_watch/clock.cpp \
  "$ROOT"/firmware/smart_watch/alarm.cpp \
  "$ROOT"/firmware/smart_watch/sensor.cpp \
  "$ROOT"/firmware/smart_watch/display.cpp \
  "$ROOT"/firmware/smart_watch/buzzer.cpp \
  "$ROOT"/firmware/smart_watch/storage.cpp \
  "$ROOT"/firmware/smart_watch/app.cpp \
  -o "$OUT"
"$OUT"
