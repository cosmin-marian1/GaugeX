# GaugeX — firmware architecture

Status: **draft, plan** (no code yet). This file is the firmware design record; it
owns nothing that the PCB already owns. Values with a single owner elsewhere are
linked, not restated: pin allocation → `pcb/DESIGN.md` §5, parts → `pcb/BOM.md`,
board → `pcb/README.md`, electrical → `pcb/DESIGN.md`.

The one firmware-owned artifact is `board_pins.h` (a single header). It is the
firmware's *transcription* of `pcb/DESIGN.md` §5; a parity check (see §6) keeps it
in sync with the KiCad netlist, so the two sources cannot drift silently.

---

## 1. Scope and posture

One firmware image for every car preset; the hardware is the same, only the shell
changes (`firmware/README.md`). Three round GC9A01 panels show gauges; input is
CAN from the vehicle plus two buttons and a 12 V sense line.

**CAN posture:** the hardware *and* firmware are **TX-capable**, and transmit
is **required** for OBD-II polling (mode 01 read requests). **Listen-only is the
power-up and detection state** (transceiver `S` pin driven high from firmware →
FDCAN bus monitoring); the firmware stays passive until the protocol is detected
(§4.1), then issues rate-limited requests. This refines the earlier
"listen-only, never transmit" wording — see Appendix B for the repo-wide wording
audit and proposed edits.

---

## 2. Hardware recap (link to `pcb/DESIGN.md` §5, §6)

| Block | Part / pins | Notes |
|---|---|---|
| MCU | STM32G474CBU6, UFQFPN48, Cortex-M4F | 170 MHz, 128 KB flash, 128 KB SRAM |
| Display 1 | GC9A01, SPI1 (PA5 SCK, PA7 MOSI, PA4 CS, PA3 DC) | 240×240 RGB565, write-only |
| Display 2 | GC9A01, SPI2 (PB13 SCK, PB15 MOSI, PB12 CS, PB14 DC) | 240×240 RGB565, write-only |
| Display 3 | GC9A01, SPI3 (PB3 SCK, PB5 MOSI, PB6 CS, PB7 DC) | 240×240 RGB565, write-only |
| Display RST | PA2, shared by all three | |
| CAN | FDCAN1 (PA11 RX, PA12 TX) + TCAN330G | `S` = PB0, `SHDN` = GND |
| Buttons | PB1 (BTN1), PB2 (BTN2) | EXTI |
| 12 V sense | PA1 = ADC1_IN2 | divider, `pcb/DESIGN.md` |
| Debug | SWD (PA13/PA14) | PB3 = SPI3_SCK is also SWO → SWD-only |
| Test pads | USART1 (PA9/PA10) | bootloader + printf |
| LED / BOOT0 | PB9 / PB8 | |

AF numbers are audited in `pcb/review/pins_names.md` §2 against DS12288 Rev 6
Table 13 (printed pp. 73–79): SPI1/2 = AF5, SPI3 = AF6, FDCAN1 = AF9,
USART1 = AF7, SWD = AF0, TIM2_CH1 = AF1. No register values are invented here.

---

## 3. Layers

```
┌─────────────────────────────────────────────────────────────┐
│ app/                                                         │
│   can_decode   (pure logic, host-testable)                  │
│   gauges       (pure logic, host-testable)                  │
│   ui           (LVGL glue or minimal renderer)              │
└───────────────▲─────────────────────────────────────────────┘
                │  decoded signal values / gauge state
┌───────────────┴─────────────────────────────────────────────┐
│ drivers/                                                     │
│   clock      (RCC: HSI bench / HSE+PLL 170 MHz in car)      │
│   fdcan      (FDCAN1, bus-monitoring + loopback + TX)       │
│   spi_dma    (SPI1/2/3 + DMA2, strip blits)                 │
│   gc9a01     (panel init, memory-write windows)             │
│   adc        (ADC1_IN2, VSENSE)                             │
│   buttons    (PB1/PB2, EXTI + debounce)                     │
└─────────────────────────────────────────────────────────────┘
```

- `drivers/` talks to silicon; no gauge logic, no CAN protocol knowledge.
- `app/` is pure logic + state; `can_decode` and `gauges` must compile and run on
  x86 with no HAL, so they are testable on the host.

---

## 4. Data flow

```
 FDCAN1 Rx FIFO
   │  (RX ISR, non-blocking, copy to ring buffer, clear IT)
   ▼
 ring buffer  (power-of-2, single producer / single consumer)
   │
   ▼  main loop: can_decode drains ring, parses frames
 gauge state  (speed, rpm, level, …)
   │
   ▼  ui renders changed region into a strip
 strip buffer (or LVGL draw buffer)  ◄── DMA2 source
   │
   ▼  SPIx TX via DMA (async), CS/DC toggled by driver
 GC9A01 (1 of 3 panels)
```

- The ISR only copies a frame into the ring buffer and clears the interrupt flag;
  all parsing happens in the main loop.
- Rendering is **in strips** (a horizontal band of the 240×240 panel), double-
  buffered and sent by DMA so the CPU overlaps SPI transfer with the next strip.
- A full 240×240 RGB565 frame is 921,600 bits = 112.5 KiB and does **not** fit in
  SRAM as a whole framebuffer; strip rendering is mandatory.

### 4.1 CAN profile, detection, and PID discovery

Per-car behaviour is **data, not code**. A *can_profile* (a data file) holds:

- bitrate — 500 k / 250 k (OBD-II baseline);
- ID format — 11-bit / 29-bit;
- request list — mode 01 PIDs, request ID `0x7DF`;
- response ID range — `0x7E8`–`0x7EF`;
- signal table — `can_signals.csv` (PID → {name, formula, unit, range}) → gauge
  mapping.

**Detection sequence** (runs at power-up, listen-only / `S` high):

1. **Passive first**: monitor the bus on each candidate bitrate × ID-format
   combo (500 k/11-bit, 500 k/29-bit, 250 k/11-bit, 250 k/29-bit) and score
   which combo yields valid frames (valid CRC, plausible IDs).
2. **Timeout**: if no combo is confirmed within `T_detect` (default 5 s,
   `[VERIFY]`), stop probing, show a "no bus" state, and re-probe periodically.
3. Only **after** a combo is detected does the firmware drop `S` low and issue
   **rate-limited** mode 01 requests.

**Supported-PID discovery**: read mode 01 PIDs `0x00`, `0x20`, `0x40`, `0x60`,
`0x80`, `0xA0`, `0xC0` (the supported-PID bitmaps). The UI shows only the gauges
whose PIDs the car exposes; absent PIDs hide their gauge.

**Hard rule (see `AGENTS.md`):** the firmware issues **only mode 01 read
requests**; it never sends write/clear/security modes.

---

## 5. Pin mapping — `board_pins.h` (single header)

`board_pins.h` is the one place the firmware reads pin/port/AF numbers. It is
authored in work item B1 from the table below, which transcribes `pcb/DESIGN.md`
§5. A comment at the top cites `pcb/DESIGN.md` §5 as the design owner.

| Signal | Pin | AF | Source |
|---|---|---:|---|
| SPI1_SCK  (DISP1_SCK)  | PA5  | AF5  | DS12288 T13; `pins_names.md` §2 |
| SPI1_MOSI (DISP1_MOSI) | PA7  | AF5  | 〃 |
| DISP1_CS               | PA4  | GPIO | 〃 |
| DISP1_DC               | PA3  | GPIO | 〃 |
| SPI2_SCK  (DISP2_SCK)  | PB13 | AF5  | 〃 |
| SPI2_MOSI (DISP2_MOSI) | PB15 | AF5  | 〃 |
| DISP2_CS               | PB12 | GPIO | 〃 |
| DISP2_DC               | PB14 | GPIO | 〃 |
| SPI3_SCK  (DISP3_SCK)  | PB3  | AF6  | 〃 (PB3 = SWO) |
| SPI3_MOSI (DISP3_MOSI) | PB5  | AF6  | 〃 |
| DISP3_CS               | PB6  | GPIO | 〃 |
| DISP3_DC               | PB7  | GPIO | 〃 |
| DISP_RST (shared)      | PA2  | GPIO | 〃 |
| FDCAN1_RX              | PA11 | AF9  | 〃 |
| FDCAN1_TX              | PA12 | AF9  | 〃 |
| CAN_SILENT             | PB0  | GPIO | high = silent; pad 17 |
| BTN1                   | PB1  | GPIO/EXTI | pad 18 |
| BTN2                   | PB2  | GPIO/EXTI | pad 19 |
| VSENSE (12 V)          | PA1  | ADC1_IN2 (analog) | 〃 |
| USART1_TX / RX         | PA9 / PA10 | AF7 | test pads / bootloader |
| LED                    | PB9  | GPIO | |
| BOOT0                  | PB8  | system | |
| SWDIO / SWCLK          | PA13 / PA14 | AF0 | |

Backlight PWM (PA0 / TIM2_CH1) is **out of scope**: `BL_PWM` reaches only TP10,
while BL1/BL2/BL3 are tied to +3V3 through R14/R15/R16 (0 Ω).

A second board (`board_pins_nucleo.h`, STM32G474RE on the NUCLEO-G474RE) is
future work, not authored now. It is a different package (LQFP64), so pin numbers
differ; every line will be marked `[VERIFY]`.

---

## 6. Parity check — header vs netlist

The check compares `board_pins.h` against the **KiCad netlist export**, not
against `pins_names.md` (which is a review snapshot, not the source):

```bash
kicad-cli sch export netlist --format kicadsexpr \
  --output /tmp/opencode/pins.net pcb/GaugeX/GaugeX.kicad_sch
```

A small script (CI) parses `pins.net` for `CAN_RX`, `CAN_TX`, `DISP{1,2,3}_{SCK,
MOSI,CS,DC}`, `DISP_RST`, `BTN1`, `BTN2`, `VSENSE` and asserts each maps to the
pin/port in `board_pins.h`. AF numbers are *not* derivable from the netlist, so
the AF column is checked by hand against `pins_names.md` §2 (already audited).

---

## 7. Clocks

- **Bench**: HSI (no external crystal). The 8 MHz HSE cannot start on the current
  board until open item A1 (Y1 footprint) is closed (`pcb/OPEN-ITEMS.md` §A1).
- **Car**: 8 MHz HSE on PF0/PF1 → PLL → 170 MHz (AHB/APB1/APB2 max 170 MHz,
  DS12288 Rev 6, functional overview, printed p. 29).
- SPI kernel clock = fPCLK (APB2 for SPI1, APB1 for SPI2/3), divided by the SPI
  prescaler to ≤ the limit in §8.
- **Boost mode / wait states**: at 170 MHz the core must run in **Range 1 boost
  mode** with the matching Flash **wait states** and the ART accelerator
  (cache + prefetch) enabled; the exact `FLASH_ACR` latency is `[VERIFY]` in
  RM0440 (FLASH). DS12288 Rev 6, "Range 1 boost mode" (printed p. 23–24).

---

## 8. Frame-time budget

Full frame per panel = 240 × 240 px × 16 bpp = **921,600 bits**.

SPI ceiling and the two operating points (APB 170 MHz ÷ prescaler):

| Limit / point | Value | Source / verdict |
|---|---|---:|
| G474 SPI master ceiling | 75 Mbit/s | DS12288 Rev 6, Table 89 (SPI characteristics), printed p. 199; 2.7 V < VDD < 3.6 V, V1 |
| GC9A01 max write SCL | 100 Mbit/s (SCL min 10 ns) | GC9A01A datasheet; **`[VERIFY]`** — add `GC9A01A.pdf` to `docs/datasheets/` |
| Operating point A | 42.5 MHz | 170 MHz APB ÷ 4 (SPI prescaler, `[VERIFY]` RM0440) |
| Operating point B | 21.25 MHz | 170 MHz APB ÷ 8 (SPI prescaler, `[VERIFY]` RM0440) |

| Update | Time @ 42.5 MHz | fps @ 42.5 MHz | Time @ 21.25 MHz | fps @ 21.25 MHz |
|---|---|---|---:|---|
| Full redraw, one panel (921,600 b) | 21.68 ms | 46.1 | 43.37 ms | 23.1 |
| Full redraw, three panels (sequential) | 65.05 ms | 15.4 | 130.11 ms | 7.7 |
| One strip, H = 16 (240×16×16 = 61,440 b) | 1.446 ms | — | 2.891 ms | — |

Both operating points are below the datasheet ceiling. Strip height `H` is a
build parameter (default **H = 16**); gauge updates touch a few strips per frame,
so steady-state cost is a fraction of the full redraw.

---

## 9. RAM and flash budget

Authoritative totals (DS12288 Rev 6): flash **128 KB** (order-code "B", printed
p. 232); SRAM **128 KB** = SRAM1 80 KB @0x2000 0000 + SRAM2 16 KB @0x2001 4000 +
CCM 32 KB @0x1000 0000 (aliased @0x2001 8000 for DMA) — §3.5, printed p. 20.
Note: the "512 KB / 96 KB / 32 KB" figures on p. 1 are the **family max (xE)**,
not the CB.

Strip buffer is sized **by calculation per display**, `H` parameterised:

```
strip_buffer = 2 × 240 × H × 2 bytes     # double-buffered, per display
default H = 16  →  15,360 B / display  →  46,080 B for 3 displays (45 KiB)
```

| Item | Size | Verdict |
|---|---:|---|
| Flash total | 128 KB | DS12288 p. 232 |
| SRAM total | 128 KB | DS12288 §3.5 p. 20 |
| Strip buffers, 3 displays, H=16 | 45 KiB | formula above |
| **No-LVGL** RAM (buffers + app + drivers) | 45 KiB + ~15–25 KiB | `[VERIFY]` (measure per milestone) |
| **No-LVGL** flash | not yet measured | B1 milestone |
| **LVGL 9** RAM (LVGL heap 64 KiB + static) | 66,068 B | **measured (A0)** |
| **LVGL 9** flash, minimal + custom digits font | **120,400 B** | **measured (A0)** — fits 128 KiB, ~10.7 KiB headroom |
| **Full target** (LVGL 9 + drivers + HAL, 3 tachometers) | **126,736 B** | **measured** — fits 128 KiB, **4.3 KiB headroom** |
| **LVGL 9** flash, minimal + Montserrat 28-compressed | 141,484 B | measured — overflows by 10,412 B |
| **LVGL 9** flash, default template | 273,736 B | measured (A0), reference |

**LVGL 9 and strip buffers do not stack:** with LVGL 9 the LVGL *draw buffer is
the DMA source*, so the strip buffers above are replaced, not added.

**A0 measurement** (LVGL 9.6.0, `arm-none-eabi-gcc` 13.3.1, `-Os`, Cortex-M4F,
`arm-none-eabi-size`): minimal config = arc / bar / label / scale (plus line and
image, required by `lv_scale`), RGB565-only draw, `LV_USE_THEME_DEFAULT 0`,
`LV_USE_FLEX/GRID 0`, `LV_MEM_SIZE` 64 KiB. With Montserrat 14 (default) and a
**custom digits-only 28 px font** (`lv_font_conv` 1.5.3, chars `0-9 . /`) the
size is **120,400 B flash + 66,068 B RAM → fits 128 KiB flash with ~10.7 KiB
headroom**. Stock Montserrat 28-compressed pushes it to 141,484 B (overflow by
10,412 B); the full LVGL template is 273,736 B. Decision input: LVGL 9 is viable
on the G474CB **only** with a trimmed font and the minimal widget set; the 64 KiB
LVGL heap plus a draw buffer leaves ~47 KiB of SRAM for app + stack. A
hand-rolled renderer avoids both. Probe: `firmware/size-probe/`.

---

## 10. Host-testable modules and PC test plan

`can_decode` and `gauges` are pure functions (no HAL, no FreeRTOS): they take a
decoded frame / sensor state and return gauge state. They are built for x86 with
a thin shim and unit-tested on the host.

**PC test setup (SocketCAN + replay):**

```bash
sudo modprobe vcan
sudo ip link add dev vcan0 type vcan
sudo ip link set up vcan0
candump vcan0 -l            # capture a live log
canplayer -I candump.log    # replay the log into vcan0
```

Test harness feeds replayed frames into a ring-buffer mock → `can_decode` →
asserts `gauges` outputs. Negative tests: CRC/bit errors, out-of-order, bus-off,
and "never ACK/TX while in the power-up/detection state".

---

## 11. LVGL 9 PC simulator on Fedora (SDL2)

```bash
sudo dnf install SDL2-devel cmake ninja-build gcc g++ pkg-config
# F45 fallback if SDL2-devel is absent: sudo dnf install sdl2-compat-devel SDL3-devel   [VERIFY]
git clone --recursive https://github.com/lvgl/lvgl.git   # LVGL 9.x; [VERIFY] exact tag
# LVGL 9 SDL driver: lv_drivers/sdl, or lv_port_pc_eclipse    # [VERIFY] repo
cmake -B build -G Ninja && ninja -C build
```

The PC simulator runs `ui` with replayed CAN logs to develop gauges before the
board exists (track A). MCU-side LVGL 9 is deferred until the A0 size measurement
(see §12).

---

## 12. Build, flash, and order of work

Toolchain: **CMake + `arm-none-eabi-gcc` + CMSIS/LL from STM32CubeG4** (no
CubeIDE). Flashing is **SWD** (TP2/TP3) via OpenOCD, or the **USART1 bootloader**
(PA9/PA10). DFU is *not* used: USB DFU needs PA11/PA12, which are the FDCAN pins.

Fedora packages (verified against `dnf` 2026-11-29):

```bash
sudo dnf install arm-none-eabi-gcc-cs arm-none-eabi-binutils-cs arm-none-eabi-newlib \
                 cmake ninja-build make gcc g++ pkg-config \
                 openocd can-utils \
                 SDL2-devel          # [VERIFY] on F45; see §11 fallback
```

Debugging uses the **host gdb** (already present at `/usr/bin/gdb`, multiarch —
`--enable-targets=…arm-linux-gnu…`; `set architecture arm` is accepted), so no
separate `arm-none-eabi-gdb` is required.

### Order of work — one deliverable per step

**Track A — host only (no board):**

| # | Step | Deliverable |
|---|---|---|
| A0 | Empty LVGL project for G474 (target widgets + fonts), CMake + LL | `arm-none-eabi-size` report → fixes flash budget |
| A5 | `can_decode` + `gauges`, host-tested | green x86 unit tests |
| A6 | `ui` on the LVGL PC simulator | gauge renders from replayed log |

**Track B — needs a board:**

| # | Step | Deliverable |
|---|---|---|
| B1 | `board_pins.h` + `clock` (HSI bench) | SysTick/LED blink |
| B2 | `spi_dma` + `gc9a01` init, panel 1 | solid frame on DISP1 |
| B3 | Three panels, strip/DMA (H parameterised) | static image on 3 panels |
| B4 | `fdcan`: loopback first, then 2-node bus | frames seen in loopback, then on real bus |
| B7 | `buttons` + `adc` + `S`-pin firmware glue | board smoke test |

FDCAN bench note: a lone listen-only node cannot ACK the bus, so the driver is
validated with **FDCAN loopback modes first** (`[VERIFY]` RM0440 FDCAN test /
loopback register), then a **2-node setup** for the real bus. TX capability is
kept in the driver from the start; listen-only is the power-up/detection state,
and transmit follows detection.

---

## 13. RM0440 reference (to be added)

RM0440 is not in `docs/datasheets/` yet. It will be added **extracted by
chapter** (FDCAN, SPI, DMA/DMAMUX, RCC, ADC, GPIO) with an index, never the whole
PDF loaded at once. Until then, register-level citations are `[VERIFY]`.

---

## 14. Open questions

1. **GC9A01 max write SCL** — confirm against `GC9A01A.pdf` (add it to
   `docs/datasheets/`) and confirm the two operating points (42.5 / 21.25 MHz).
2. **LVGL on MCU** — decide after the A0 size measurement whether LVGL fits; the
   fallback is a minimal hand-rolled renderer.
3. **OBD-II baseline** — OBD-II ISO 15765-4 as the baseline (J1962 pins 6/14,
   500/250 kbit/s, 11/29-bit IDs, request `0x7DF`, responses `0x7E8`–`0x7EF`)
   `[VERIFY]`; optional per-car profiles as data files.
4. **Strip height `H`** — default 16; tune once real panels are in hand.
5. **HSE in car vs HSI bench** — confirm the bring-up stays on HSI until A1 is
   closed.

---

## Appendix B — CAN posture wording audit

The design is now "TX-capable; transmit required for OBD-II polling, listen-only
as the power-up/detection state". Every repo hit for `never transmit` /
`listen-only` (and car-specific wording) with a proposed replacement line (none
edited yet — awaiting approval):

| File:line | Current text (excerpt) | Proposed replacement |
|---|---|---|
| `pcb/STATE.md:14` | `CAN listen-only, never transmit.` | `CAN hardware/firmware TX-capable. Transmit is REQUIRED for OBD-II polling; listen-only is the power-up and detection state (S pin high, FDCAN bus monitoring).` |
| `pcb/DESIGN.md:15` | `CAN: listen-only by default.` | `CAN: TX-capable; transmit required for OBD-II polling, listen-only as the power-up/detection state (S pin high).` |
| `pcb/DESIGN.md:193` | `high = listen-only` | `high = silent (listen-only power-up/detection state)` |
| `pcb/DESIGN.md:265–269` | `continuous listen-only reception … what listen-only needs … silent/listen-only` | factual (transceiver capability) — no change, or note "(power-up/detection state)" on line 269. |
| `README.md:5` | `with a listen-only CAN interface.` | **applied** — `with a CAN interface: TX-capable, listen-only at power-up for bus detection.` |
| `README.md:72` | `CAN is listen-only by default (\`S\` pin on the transceiver).` | **applied** — `CAN is TX-capable for OBD-II polling; listen-only at power-up (S pin high = bus monitoring).` |
| `docs/archive/SCHEMATIC.md:47` | `S tied to PB0 (silent/listen-only)` | archived — leave, or `(silent/listen-only power-up state, firmware-driven)`. |
| `docs/archive/GaugeX_PCB_spec.md:13` | `listen-only by default, never disturbs the bus.` | `TX-capable for OBD-II polling, listen-only at power-up.` |
| `docs/archive/GaugeX_PCB_spec.md:35` | `S pin for silent/listen-only` | factual — no change. |
| `docs/archive/GaugeX_PCB_spec.md:71` | `drive high for listen-only (TCAN330G S pin)` | `drive high for listen-only power-up state (TCAN330G S pin, firmware-driven)`. |
| `docs/archive/GaugeX_PCB_spec.md:109` | car-specific OBD / gateway note (historical) | archived — leave as history; the design is universal. |
| `pcb/review/pins_names.md:65` | `GPIO (CAN silent, high = listen-only)` | factual (pin-function audit) — no change. |
| `pcb/review/pins_names.md:156` | `silent/listen-only, high = silent` | factual — no change. |
| `docs/datasheets/INDEX.md:58–59` | `use TCAN330G for listen-only; TCAN334 not suitable for continuous listen-only` | factual (part-selection) — no change. |
| `pcb/GaugeX/GaugeX.kicad_sch:12` | `CAN listen-only` (sheet comment) | `CAN TX-capable, listen-only power-up` — **requires approval (AGENTS rule 3)**, and `.net` is regenerated from the schematic. |
| `pcb/GaugeX/GaugeX.net:19` | `CAN listen-only` (value string) | generated from the schematic — do not hand-edit. |

No file above was modified. Awaiting wording approval before editing any of them.
