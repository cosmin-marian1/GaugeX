#!/usr/bin/env bash
# Flash GaugeX via SWD (TP2 = SWDIO, TP3 = SWCLK, plus GND/3V3) with OpenOCD.
#
#   ./flash.sh [path/to/gaugex.elf]
#
# Untested on hardware (no board yet); adjust interface/transport if needed.
set -euo pipefail

ELF="${1:-build-target/gaugex.elf}"

if ! command -v openocd >/dev/null 2>&1; then
    echo "openocd not found (sudo dnf install openocd)" >&2
    exit 1
fi

openocd \
    -f interface/stlink.cfg \
    -f target/stm32g4x.cfg \
    -c "program ${ELF} verify reset exit"
