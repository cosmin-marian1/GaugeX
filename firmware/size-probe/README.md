# A0 — LVGL 9 size probe

Reproducible measurement of the LVGL 9 flash/RAM footprint on the STM32G474CB
(128 KiB flash, 128 KiB SRAM). Not a runnable firmware; it only creates the
widgets/fonts the real UI needs and links so `arm-none-eabi-size` reports the
cost.

## Result (2026-11-29)

| Config | Flash (text) | RAM (bss) | Verdict |
|---|---:|---:|---|
| Default `lv_conf_template.h` | 273,736 B | 66,076 B | 2.1× over 128 KiB |
| Minimal, Montserrat 28-compressed | 141,484 B | 66,068 B | overflows by 10,412 B |
| Minimal, **custom digits-only 28 px** | **120,400 B** | 66,068 B | **fits, ~10.7 KiB headroom** |

`text` includes `.text + .rodata`; `bss` is mostly the 64 KiB LVGL heap
(`LV_MEM_SIZE`).

Minimal config: `arc` / `bar` / `label` / `scale` (plus `line`/`image`, pulled in
by `lv_scale`), Montserrat 14 as default, RGB565-only draw,
`LV_USE_THEME_DEFAULT 0`, `LV_USE_FLEX/GRID 0`, `LV_MEM_SIZE 64 KiB`, `-Os`.

## Reproduce

```bash
# toolchain (portable, no sudo)
curl -sL -o /tmp/arm.tar.xz \
  https://developer.arm.com/-/media/Files/downloads/gnu/13.3.rel1/binrel/arm-gnu-toolchain-13.3.rel1-x86_64-arm-none-eabi.tar.xz
tar xf /tmp/arm.tar.xz -C /tmp && mv /tmp/arm-gnu-toolchain-13.3.rel1-x86_64-arm-none-eabi /tmp/armgcc

# LVGL 9.6.0
git clone --depth 1 --branch v9.6.0 https://github.com/lvgl/lvgl.git /tmp/lvgl

# build against a 512K link (so the .elf exists to size); the 128K check is the verdict
sed 's/LENGTH = 128K/LENGTH = 512K/' firmware/size-probe/linker.ld > /tmp/linker_probe.ld
cmake -S firmware/size-probe -B /tmp/a0build -G "Unix Makefiles" \
      -DARM_GCC_DIR=/tmp/armgcc/bin -DLVGL_DIR=/tmp/lvgl
cmake --build /tmp/a0build -j
/tmp/armgcc/bin/arm-none-eabi-size /tmp/a0build/a0
```

`custom_font_28.c` was generated with:

```bash
npx lv_font_conv@1.5.3 --font /usr/share/fonts/google-noto/NotoSans-Light.ttf \
  --size 28 --bpp 4 --format lvgl --lv-include lvgl.h \
  -o custom_font_28.c -r 0x20,0x2E,0x2F,0x30-0x39
```

## Files

- `main.c` — creates the target widgets (arc + label, scale, bar, unit label).
- `custom_font_28.c` — digits-only 28 px font (the flash lever).
- `lv_conf.h` — the exact minimal config.
- `startup.c`, `linker.ld` — minimal Cortex-M4 startup and G474CB memory map
  (size-probe only, not a BSP).
- `CMakeLists.txt` — cross build.
