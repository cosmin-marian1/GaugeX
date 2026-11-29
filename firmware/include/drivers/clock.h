#ifndef GAUGEX_DRIVERS_CLOCK_H
#define GAUGEX_DRIVERS_CLOCK_H

#include <stdint.h>

typedef enum {
    CLOCK_HSI_BENCH = 0,   /* no crystal (current board, open item A1) */
    CLOCK_HSE_CAR          /* 8 MHz HSE -> PLL -> 170 MHz */
} clock_src_t;

typedef struct {
    uint32_t sysclk_hz;
    uint32_t pclk1_hz;
    uint32_t pclk2_hz;
} clock_freqs_t;

void clock_init(clock_src_t src);
void clock_get_freqs(clock_freqs_t *out);

#endif /* GAUGEX_DRIVERS_CLOCK_H */
