/* Headless LVGL 9 UI test: builds the gauges, feeds a decoded state, checks
 * the arc value. No SDL; used in CI without a display. */
#include <stdio.h>
#include <math.h>

#include "lvgl.h"

#include "can_decode.h"
#include "gauges.h"
#include "ui.h"

static int failures;

#define CHECK(cond)                                                       \
    do {                                                                  \
        if (!(cond)) {                                                    \
            printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond);        \
            failures++;                                                   \
        }                                                                 \
    } while (0)

int main(void)
{
    lv_init();
    lv_display_create(240, 240);

    obd_state_t st;
    can_decode_init(&st);

    /* 100 km/h */
    uint8_t speed[] = {0x03, 0x41, 0x0D, 0x64};
    can_frame_t f = {0};
    f.id = 0x7E8;
    f.dlc = 4;
    for (int i = 0; i < 4; i++) {
        f.data[i] = speed[i];
    }
    (void)can_decode_frame(&st, &f);

    gauge_t g[GAUGE_COUNT];
    gauges_update(g, &st);

    ui_t *u = ui_create();
    ui_update(u, g);

    CHECK(ui_arc_value(u) == 100);

    if (failures) {
        printf("%d FAILURE(S)\n", failures);
        return 1;
    }
    printf("UI TEST PASS\n");
    return 0;
}
