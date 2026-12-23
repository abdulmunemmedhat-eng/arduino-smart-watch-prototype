#!/bin/sh
# Builds the firmware for an Arduino Uno.
#
#   ./scripts/build.sh            compile, print flash/RAM usage
#   ./scripts/build.sh --export   also write build/smart_watch.ino.hex
#
# Requires arduino-cli, the arduino:avr core and the LiquidCrystal library:
#   arduino-cli core install arduino:avr
#   arduino-cli lib install LiquidCrystal
set -e
ROOT=$(cd "$(dirname "$0")/.." && pwd)
SKETCH="$ROOT/firmware/smart_watch"
FQBN=${FQBN:-arduino:avr:uno}

if ! command -v arduino-cli >/dev/null 2>&1; then
  echo "arduino-cli not found in PATH" >&2
  exit 1
fi

if [ "$1" = "--export" ]; then
  mkdir -p "$ROOT/build"
  arduino-cli compile --fqbn "$FQBN" --warnings all --output-dir "$ROOT/build" "$SKETCH"
  echo "hex written to $ROOT/build/smart_watch.ino.hex"
else
  arduino-cli compile --fqbn "$FQBN" --warnings all "$SKETCH"
fi
