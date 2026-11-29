# Disclaimer

GaugeX is a **concept / design study**, not a product.

- **Not built or tested on hardware.** The PCB and enclosure exist only as
  design files, models and renders; no physical board was fabricated or
  brought up.
- **Firmware validated on a PC only**: compilation, host unit tests
  (`docs/TESTING.md`), a headless LVGL 9 test and an SDL simulator. The LL/HAL
  drivers, the GC9A01 init sequence, the CAN timing and the 170 MHz clock path
  have never run on silicon.
- **`[VERIFY]` values** are unconfirmed against a physical part or bench.
- **Not automotive-safe.** Do not connect it to a vehicle or rely on it for
  safety, emissions or road use without a full bring-up and proper automotive
  validation.
- Nothing here is a guarantee of fitness for any purpose.

The code and hardware design are published for study and as a portfolio piece.
