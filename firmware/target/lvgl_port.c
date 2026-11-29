#include "lvgl_port.h"

#include "lvgl.h"
#include "drivers/gc9a01.h"

#define DISP_W 240
#define DISP_H 240
#define STRIP_H 16

static uint16_t s_draw_buf[DISP_W * STRIP_H];

static void flush_cb(lv_display_t *disp, const lv_area_t *area, uint8_t *px_map)
{
    uint16_t w = (uint16_t)(area->x2 - area->x1 + 1);
    uint16_t h = (uint16_t)(area->y2 - area->y1 + 1);

    /* One logical screen mirrored to the three panels. */
    for (int p = 0; p < PANEL_COUNT; p++) {
        gc9a01_blit_strip((panel_t)p, (const uint16_t *)px_map,
                          (uint16_t)area->x1, (uint16_t)area->y1, w, h);
    }
    lv_display_flush_ready(disp);
}

void lvgl_port_init(void)
{
    lv_init();
    lv_display_t *disp = lv_display_create(DISP_W, DISP_H);
    lv_display_set_buffers(disp, s_draw_buf, NULL, sizeof(s_draw_buf),
                           LV_DISPLAY_RENDER_MODE_PARTIAL);
    lv_display_set_flush_cb(disp, flush_cb);
}
