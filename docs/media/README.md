# Media

Renders of the firmware UI (LVGL tachometers) composited into the 3D enclosure.
Produced from a **headless LVGL capture** (`firmware/host/capture/`), not from a
board.

| File | What |
|---|---|
| `ui_gauges.gif` | the 3 tachometers (RPM / oil / water), RPM sweep |
| `firmware_in_enclosure.png` | hero frame inside the 3D enclosure front render |
| `firmware_in_enclosure.gif` | animated composite, same views |
| `firmware_in_enclosure_rotate.gif` | the enclosure with a slight yaw (pseudo-3D) |
| `firmware_in_enclosure_turntable.gif` | real 3D turntable (±40°), animated screens |

## Regenerate

```bash
# 1. render 96 frames (needs an LVGL 9.6 checkout)
gcc -O0 -Ifirmware/include -I/path/lvgl -Ifirmware/size-probe \
    -DLV_CONF_INCLUDE_SIMPLE -DUI_FONT_BIG='&custom_font_28' \
    firmware/src/can_decode.c firmware/src/gauges.c firmware/src/ui.c \
    firmware/host/capture/main.c firmware/size-probe/custom_font_28.c \
    $(find /path/lvgl/src -name '*.c') -lm -o /tmp/capture
/tmp/capture /tmp/frames

# 2. GIF of the screens + composites
magick /tmp/frames/frame_*.ppm -colors 64 -delay 7 -loop 0 docs/media/ui_gauges.gif
python3 firmware/host/capture/compose.py png /tmp/frames/frame_030.ppm
cp 3d-model/renders/firmware_in_enclosure.png docs/media/
python3 firmware/host/capture/compose.py gif /tmp/frames /tmp/encl
magick /tmp/encl/frame_*.png -resize 640x480 -colors 128 -delay 7 -loop 0 \
       docs/media/firmware_in_enclosure.gif

# 3. slight yaw of the enclosure (pseudo-3D perspective)
python3 firmware/host/capture/rotate.py /tmp/encl/frame_030.png \
        docs/media/firmware_in_enclosure_rotate.gif

# 4. real 3D turntable (±40°) with animated screens
mkdir -p /tmp/tt
for i in $(seq 0 47); do
  yaw=$(python3 -c "import math; print(f'{40*math.sin(2*math.pi*$i/48):.1f}')")
  OPENSCADPATH=3d-model/src openscad -o "/tmp/tt/frame_$(printf %03d $i).png" \
    --imgsize=800,600 --camera=0,0,300,0,0,0 --projection=ortho \
    --colorscheme=Tomorrow -D 'FN=48' -D "YAW=$yaw" \
    firmware/host/capture/turntable.scad
done
python3 firmware/host/capture/turntable_compose.py /tmp/frames /tmp/tt /tmp/tt_out
magick /tmp/tt_out/frame_*.png -resize 640x480 -colors 128 -delay 8 -loop 0 \
       docs/media/firmware_in_enclosure_turntable.gif
```

`compose.py` pastes each 240×240 screen into the three tube centres of
`3d-model/renders/final_front.png`.
