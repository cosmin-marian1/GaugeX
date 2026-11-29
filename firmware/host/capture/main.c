/*
 * Headless LVGL capture: renders the 3 tachometers to PPM frames (no SDL).
 * Used to build the demo GIF and the enclosure composite.
 *
 * Build (host):
 *   gcc -O2 -Ifirmware/include -I/path/lvgl -Ifirmware/size-probe \
 *       -DLV_CONF_INCLUDE_SIMPLE -DUI_FONT_BIG='&custom_font_28' \
 *       firmware/src/can_decode.c firmware/src/gauges.c firmware/src/ui.c \
 *       firmware/host/capture/main.c firmware/size-probe/custom_font_28.c \
 *       $(find /path/lvgl/src -name '*.c') -lm -o capture
 */
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>

#include "lvgl.h"
#include "can_decode.h"
#include "gauges.h"
#include "ui.h"

#define W 240
#define H 240
#define NDISP 3
#define FRAMES 96

static uint16_t s_buf[NDISP][W * H];

static void flush_cb(lv_display_t *d, const lv_area_t *a, uint8_t *px)
{
    (void)a;
    (void)px;   /* full-render buffer already holds the pixels */
    lv_display_flush_ready(d);
}

static void feed(obd_state_t *st, uint8_t pid, uint8_t a, uint8_t b, int two)
{
    can_frame_t f = {0};
    f.id = 0x7E8;
    f.dlc = (uint8_t)(two ? 5 : 4);
    f.data[0] = (uint8_t)(two ? 0x04 : 0x03);
    f.data[1] = 0x41;
    f.data[2] = pid;
    f.data[3] = a;
    if (two) {
        f.data[4] = b;
    }
    (void)can_decode_frame(st, &f);
}

static void write_ppm(const char *dir, int frame)
{
    char fn[512];
    snprintf(fn, sizeof(fn), "%s/frame_%03d.ppm", dir, frame);
    FILE *f = fopen(fn, "wb");
    if (!f) {
        perror(fn);
        exit(1);
    }
    fprintf(f, "P6\n%d %d\n255\n", NDISP * W, H);
    for (int y = 0; y < H; y++) {
        for (int d = 0; d < NDISP; d++) {
            for (int x = 0; x < W; x++) {
                uint16_t v = s_buf[d][y * W + x];
                uint8_t r = (uint8_t)((v >> 11) & 0x1F);
                uint8_t g = (uint8_t)((v >> 5) & 0x3F);
                uint8_t b = (uint8_t)(v & 0x1F);
                uint8_t rgb[3] = {
                    (uint8_t)((r * 255) / 31),
                    (uint8_t)((g * 255) / 63),
                    (uint8_t)((b * 255) / 31),
                };
                fwrite(rgb, 1, 3, f);
            }
        }
    }
    fclose(f);
}

int main(int argc, char **argv)
{
    const char *dir = (argc > 1) ? argv[1] : "/tmp/opencode/frames";

    lv_init();
    lv_display_t *disp[NDISP];
    for (int i = 0; i < NDISP; i++) {
        disp[i] = lv_display_create(W, H);
        lv_display_set_user_data(disp[i], (void *)(uintptr_t)i);
        lv_display_set_buffers(disp[i], s_buf[i], NULL, sizeof(s_buf[i]),
                               LV_DISPLAY_RENDER_MODE_FULL);
        lv_display_set_flush_cb(disp[i], flush_cb);
    }

    obd_state_t st;
    can_decode_init(&st);
    ui_t *u = ui_create();

    gauge_t g[GAUGE_COUNT];

    for (int frame = 0; frame < FRAMES; frame++) {
        /* Triangle sweep 800 -> 7600 -> 800 over FRAMES. */
        int half = FRAMES / 2;
        int t = (frame < half) ? frame : (FRAMES - 1 - frame);
        int rpm = 800 + (t * 6800) / (half - 1);
        uint16_t raw = (uint16_t)(rpm * 4);

        feed(&st, OBD_PID_RPM, (uint8_t)(raw >> 8), (uint8_t)raw, 1);
        feed(&st, OBD_PID_OIL_TEMP, 0xAAu, 0, 0);    /* 130 C */
        feed(&st, OBD_PID_COOLANT, 0x88u, 0, 0);     /* 96 C */

        gauges_update(g, &st);
        ui_update(u, g);

        for (int i = 0; i < NDISP; i++) {
            lv_obj_invalidate(lv_display_get_screen_active(disp[i]));
            lv_refr_now(disp[i]);
        }
        write_ppm(dir, frame);
    }

    printf("wrote %d frames to %s\n", FRAMES, dir);
    return 0;
}
