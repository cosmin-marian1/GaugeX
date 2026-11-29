# Testing status

What is verified automatically and what is still open. Design values live in
their owners (`pcb/DESIGN.md`, `pcb/README.md`, `pcb/BOM.md`,
`firmware/ARCHITECTURE.md`); open checks in `pcb/OPEN-ITEMS.md`.

## Verified (host + CI)

| Check | How | Status |
|---|---|---|
| OBD-II / ISO-TP decode, gauges, ring buffer, debounce | `cd firmware && cmake -S . -B build && cmake --build build && ctest --test-dir build` | pass (1 test) |
| LVGL 9 UI (headless) | `cmake -S firmware -B build-ui -DLVGL_DIR=... -DLV_CONF_DIR=size-probe && ctest --test-dir build-ui` | pass (2 tests) |
| SDL2 simulator (headless) | `SDL_VIDEODRIVER=dummy ./build-sim/sim 100` | exit 0 |
| Pin parity vs KiCad netlist | `python3 firmware/tools/check_pins.py` | **25/25** |
| Target build + flash fit | `firmware/target` (CMSIS/LL/HAL + LVGL) | **126,692 B / 128 KiB** |
| CI | `.github/workflows/firmware.yml` | green |

## Not verified (needs hardware)

These are the real bring-up risks; none can be closed on a PC.

- **Power**: 12 V -> 3.3 V rail, current, thermal; TVS clamping (an unclamped
  ISO 7637-2 5a pulse needs a 3 kW class part, `pcb/OPEN-ITEMS.md` B7).
- **Clock**: HSE 8 MHz is blocked by **A1** (Y1 footprint); bring-up runs on
  HSI 16 MHz until A1 is fixed.
- **Displays**: GC9A01 init — MADCTL orientation/BGR and inversion are
  `[VERIFY]` in `firmware/src/drivers/gc9a01.c`; SPI at 42.5 MHz and the DMA
  strip timing are untested.
- **CAN**: FDCAN loopback, then a 2-node bus; OBD-II detection, supported-PID
  discovery, per-car profiles.
- **ADC**: VSENSE divider against a multimeter.
- **Buttons**: EXTI + debounce on the real board.
- **LVGL on target**: three panels, ~12 KiB SRAM headroom, no tearing.
- **Multi-frame ISO-TP** from a real ECU.

## Notes

- Flash headroom is small (~4 KiB with LVGL); see `firmware/ARCHITECTURE.md` §9.
- The firmware is data-driven: `can_signals.csv` + detection (§4.1) is the
  place to add per-car behaviour, not code.
