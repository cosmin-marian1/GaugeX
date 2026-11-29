/* Headless LVGL 9 UI test: black background + three bars (RPM/oil/water). */
#include <stdio.h>
#include <stdint.h>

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

static bool feed(obd_state_t *st, const uint8_t *d, uint8_t n)
{
    can_frame_t f = {0};
    f.id = 0x7E8;
    f.dlc = n;
    for (uint8_t i = 0; i < n; i++) {
        f.data[i] = d[i];
    }
    return can_decode_frame(st, &f);
}

int main(void)
{
    lv_init();
    lv_display_t *d0 = lv_display_create(240, 240);
    lv_display_t *d1 = lv_display_create(240, 240);
    lv_display_t *d2 = lv_display_create(240, 240);
    lv_display_set_user_data(d0, (void *)(uintptr_t)0);
    lv_display_set_user_data(d1, (void *)(uintptr_t)1);
    lv_display_set_user_data(d2, (void *)(uintptr_t)2);

    obd_state_t st;
    can_decode_init(&st);

    uint8_t rpm[] = {0x04, 0x41, 0x0C, 0x3E, 0x80};   /* 4000 rpm */
    uint8_t oil[] = {0x03, 0x41, 0x5C, 0xA0};         /* 120 C */
    uint8_t h2o[] = {0x03, 0x41, 0x05, 0x82};         /* 90 C */

    CHECK(feed(&st, rpm, 5));
    CHECK(feed(&st, oil, 4));
    CHECK(feed(&st, h2o, 4));

    gauge_t g[GAUGE_COUNT];
    gauges_update(g, &st);

    ui_t *u = ui_create();
    ui_update(u, g);

    int v0 = ui_bar_value(u, 0);   /* RPM 4000 */
    int v1 = ui_bar_value(u, 1);   /* oil 120 C */
    int v2 = ui_bar_value(u, 2);   /* water 90 C */

    CHECK(v0 >= 3995 && v0 <= 4005);
    CHECK(v1 >= 118 && v1 <= 122);
    CHECK(v2 >= 88 && v2 <= 92);

    if (failures) {
        printf("%d FAILURE(S)\n", failures);
        return 1;
    }
    printf("UI TEST PASS\n");
    return 0;
}
