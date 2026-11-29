/*
 * Target bring-up skeleton. Calls the LL drivers in order; no UI yet.
 * Bench clock (HSI) until the crystal (A1) is fixed; HSE for the car.
 */
#include <stdint.h>

#include "board_pins.h"
#include "drivers/clock.h"
#include "drivers/fdcan.h"
#include "drivers/spi_dma.h"
#include "drivers/adc.h"
#include "drivers/buttons.h"

int main(void)
{
    clock_init(CLOCK_HSI_BENCH);      /* TODO: CLOCK_HSE_CAR in the car */

    spi_dma_init();
    fdcan_init(FDCAN_LISTEN_ONLY);
    adc_init();

    buttons_t btns;
    buttons_init(&btns);

    for (;;) {
        can_frame_t f;
        while (fdcan_poll(&f)) {
            /* TODO: push to the frame_ring consumed by can_decode */
        }

        buttons_update(&btns, buttons_read_raw(0), buttons_read_raw(1));
        (void)adc_read_vsense_raw();
    }
}
