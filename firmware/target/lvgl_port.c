#include "lvgl_port.h"

#include "lvgl.h"
#include "drivers/gc9a01.h"

#define DISP_W 240
#define DISP_H 240
#define STRIP_H 12
#define NDISP 3

static uint16_t s_buf[NDISP][DISP_W * STRIP_H];

static void flush_cb(lv_display_t *disp, const lv_area_t *area, uint8_t *px_map)
{
    uintptr_t idx = (uintptr_t)lv_display_get_user_data(disp);
    uint16_t w = (uint16_t)(area->x2 - area->x1 + 1);
    uint16_t h = (uint16_t)(area->y2 - area->y1 + 1);

    if (idx < NDISP) {
        gc9a01_blit_strip((panel_t)idx, (const uint16_t *)px_map,
                          (uint16_t)area->x1, (uint16_t)area->y1, w, h);
    }
    lv_display_flush_ready(disp);
}

void lvgl_port_init(void)
{
    lv_init();
    for (int i = 0; i < NDISP; i++) {
        lv_display_t *d = lv_display_create(DISP_W, DISP_H);
        lv_display_set_user_data(d, (void *)(uintptr_t)i);
        lv_display_set_buffers(d, s_buf[i], NULL, sizeof(s_buf[i]),
                               LV_DISPLAY_RENDER_MODE_PARTIAL);
        lv_display_set_flush_cb(d, flush_cb);
    }
}
