# Firmware

STM32G474CB firmware. Design: [`ARCHITECTURE.md`](ARCHITECTURE.md).
Host-testable core runs on x86; MCU drivers and LVGL UI come next.

## Layout

| Path | Contents |
|---|---|
| `include/` | public headers: `board_pins.h`, `can_frame.h`, `can_decode.h`, `gauges.h` |
| `src/` | host-testable core: `can_decode.c` (OBD-II / ISO-TP), `gauges.c` |
| `host/` | host unit tests (`test_main.c`) |
| `drivers/` | MCU drivers (clock, fdcan, spi_dma, gc9a01, adc, buttons) — TODO |
| `size-probe/` | A0 LVGL 9 flash/RAM measurement |

## Host tests

```bash
cmake -S . -B build && cmake --build build
ctest --test-dir build --output-on-failure
```

`can_decode` consumes **only mode 01 read responses** (AGENTS.md rule 6). It
handles ISO-TP single-frame and multi-frame reassembly, decodes a core PID set
(RPM, speed, coolant, intake, throttle, fuel level, battery, baro, engine load)
and the supported-PID bitmaps.

## Status

- [x] `board_pins.h` (transcribed from `pcb/DESIGN.md` §5)
- [x] parity check `board_pins.h` vs KiCad netlist
- [x] `can_decode` + `gauges` + host tests
- [x] drivers skeleton (clock, fdcan, spi_dma, gc9a01, adc, buttons),
      `frame_ring`, `debounce`
- [ ] drivers LL implementation (needs board + CubeG4)
- [ ] LVGL UI + MCU integration
