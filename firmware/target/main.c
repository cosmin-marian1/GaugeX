/*
 * Target bring-up. Drivers + optional LVGL UI.
 * Bench clock (HSI) until the crystal (A1) is fixed; HSE for the car.
 */
#include <stdint.h>

#include "drivers/clock.h"
#include "drivers/fdcan.h"
#include "drivers/spi_dma.h"
#include "drivers/gc9a01.h"
#include "drivers/adc.h"
#include "drivers/buttons.h"
#include "can_decode.h"
#include "gauges.h"

#if defined(GAUGEX_WITH_LVGL)
#include "lvgl.h"
#include "ui.h"
#include "lvgl_port.h"
#endif

static obd_state_t g_obd;

int main(void)
{
    clock_init(CLOCK_HSI_BENCH);      /* TODO: CLOCK_HSE_CAR in the car */

    spi_dma_init();
    fdcan_init(FDCAN_LISTEN_ONLY);
    adc_init();

    /* Shared reset, then per-panel init commands. */
    gc9a01_reset();
    gc9a01_init(PANEL_1);
    gc9a01_init(PANEL_2);
    gc9a01_init(PANEL_3);

    buttons_t btns;
    buttons_init(&btns);
    can_decode_init(&g_obd);

#if defined(GAUGEX_WITH_LVGL)
    lvgl_port_init();
    ui_t *ui = ui_create();
#endif

    gauge_t g[GAUGE_COUNT];

    for (;;) {
        can_frame_t f;
        while (fdcan_poll(&f)) {
            (void)can_decode_frame(&g_obd, &f);
        }
        buttons_update(&btns, buttons_read_raw(0), buttons_read_raw(1));

#if defined(GAUGEX_WITH_LVGL)
        gauges_update(g, &g_obd);
        ui_update(ui, g);
        lv_timer_handler();
        lv_tick_inc(5);
#endif

        /* Coarse ~5 ms; a SysTick-backed tick replaces this later. */
        for (volatile uint32_t i = 0; i < 20000u; i++) {
        }
    }
}
