# Media

| File | What |
|---|---|
| `pcb_3d.png` | PCB, KiCad 3D render (top, perspective) |
| `firmware_in_enclosure_turntable.gif` | real 3D turntable (±40°) with the animated firmware screens |

## Regenerate

PCB:

```bash
kicad-cli pcb render -o docs/media/pcb_3d.png --width 1600 --height 1200 \
  --side top --perspective --floor --quality high pcb/GaugeX/GaugeX.kicad_pcb
```

Turntable (needs an LVGL 9.6 checkout):

```bash
# 1. render 96 UI frames with a headless LVGL build
gcc -O0 -Ifirmware/include -I/path/lvgl -Ifirmware/size-probe \
    -DLV_CONF_INCLUDE_SIMPLE -DUI_FONT_BIG='&custom_font_28' \
    firmware/src/can_decode.c firmware/src/gauges.c firmware/src/ui.c \
    firmware/host/capture/main.c firmware/size-probe/custom_font_28.c \
    $(find /path/lvgl/src -name '*.c') -lm -o /tmp/capture
/tmp/capture /tmp/frames

# 2. render the turntable; the display glass is bright green (detected later)
mkdir -p /tmp/tt
for i in $(seq 0 47); do
  yaw=$(python3 -c "import math; print(f'{40*math.sin(2*math.pi*$i/48):.1f}')")
  OPENSCADPATH=3d-model/src openscad -o "/tmp/tt/frame_$(printf %03d $i).png" \
    --imgsize=800,600 --camera=0,0,300,0,0,0 --projection=ortho \
    --colorscheme=Tomorrow -D 'FN=48' -D "YAW=$yaw" \
    firmware/host/capture/turntable.scad
done

# 3. paste the UI into the green screens and build the GIF
python3 firmware/host/capture/turntable_compose.py /tmp/frames /tmp/tt /tmp/tt_out
magick /tmp/tt_out/frame_*.png -resize 640x480 -colors 128 -delay 8 -loop 0 \
       docs/media/firmware_in_enclosure_turntable.gif
```

`turntable.scad` lives outside `3d-model/` on purpose (AGENTS.md rule 3); it
includes the model via `OPENSCADPATH=3d-model/src`.
