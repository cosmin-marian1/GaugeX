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

Optional headless LVGL 9 UI test (no SDL, runs in CI):

```bash
cmake -S . -B build-ui -DLVGL_DIR=/path/to/lvgl -DLV_CONF_DIR=size-probe
cmake --build build-ui && ctest --test-dir build-ui --output-on-failure
```

## SDL2 simulator (PC)

```bash
cmake -S . -B build-sim -DBUILD_SIM=ON \
      -DLVGL_DIR=/path/to/lvgl -DLV_CONF_DIR=host/sim
cmake --build build-sim -j
./build-sim/sim            # window; Esc/close to quit
SDL_VIDEODRIVER=dummy ./build-sim/sim 200   # headless smoke test
```

`host/sim/main.c` replays synthetic OBD-II mode 01 responses through
`can_decode` -> `gauges` -> `ui` (speed sweep, rpm, coolant, fuel, battery).

`can_decode` consumes **only mode 01 read responses** (AGENTS.md rule 6). It
handles ISO-TP single-frame and multi-frame reassembly, decodes a core PID set
(RPM, speed, coolant, intake, throttle, fuel level, battery, baro, engine load)
and the supported-PID bitmaps.

## Target build (STM32G474CB)

CMSIS/LL/HAL are STM32CubeG4 submodules (not vendored):

```bash
cmake -S firmware/target -B build-target \
      -DARM_GCC_DIR=/path/to/arm-none-eabi/bin \
      -DCMSIS_CORE=/path/to/STM32CubeG4/Drivers/CMSIS/Include \
      -DCMSIS_DEVICE=/path/to/cmsis_device_g4 \
      -DHAL_DIR=/path/to/stm32g4xx_hal_driver
cmake --build build-target
```

Add the LVGL 9 UI (fits 128 KiB, ~2.7 KiB headroom):

```bash
cmake -S firmware/target -B build-target -DGAUGEX_WITH_LVGL=ON \
      -DLVGL_DIR=/path/to/lvgl  # + the four paths above
```

Notes:
- `clock`/`spi`/`adc`/`buttons` use LL. **G4 has no FDCAN LL**, so `fdcan`
  uses the HAL (`stm32g4xx_hal_fdcan.c`).
- `spi_dma_send` is blocking for now; the DMA2/DMAMUX handoff is a TODO
  (RM0440 request mapping `[VERIFY]`).
- GC9A01 init sequence is a TODO until `GC9A01A.pdf` is in `docs/datasheets/`.

## Status

- [x] `board_pins.h` (transcribed from `pcb/DESIGN.md` §5)
- [x] parity check `board_pins.h` vs KiCad netlist
- [x] `can_decode` + `gauges` + host tests
- [x] `frame_ring`, `debounce`
- [x] `ui` (LVGL 9) + headless UI test
- [x] SDL2 simulator
- [x] drivers: clock (LL), spi (LL, blocking), adc (LL), buttons (LL),
      fdcan (HAL), gc9a01 (plumbing)
- [x] target cross-build (`firmware/target`, bring-up ELF)
- [x] **LVGL 9 on target**: 3 displays, full ELF **126,736 B flash** (fits 128 KiB,
      ~4.3 KiB headroom), bss 85,668 B (~12.6 KiB SRAM free)
- [x] 1 ms SysTick (`LVGL` tick) and `firmware/target/flash.sh` (OpenOCD/SWD)
- [ ] GC9A01 module datasheet (pinout / BL), theme/styling
- [ ] MCU integration on hardware
