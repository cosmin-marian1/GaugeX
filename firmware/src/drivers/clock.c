#include "drivers/clock.h"

#include <stddef.h>

/*
 * TODO(LL): target implementation.
 *  - bench: HSI, PLL to 170 MHz (HSE broken on the current board, open item A1)
 *  - car:   8 MHz HSE on PF0/PF1 -> PLL -> 170 MHz
 *  - Range 1 boost mode + FLASH_ACR wait states + ART cache/prefetch
 * Refs: DS12288 Rev 6 "Range 1 boost mode" (p. 23-24); RM0440 RCC/FLASH [VERIFY].
 */
void clock_init(clock_src_t src)
{
    (void)src;
}

void clock_get_freqs(clock_freqs_t *out)
{
    if (out == NULL) {
        return;
    }
    out->sysclk_hz = 170000000u;
    out->pclk1_hz  = 170000000u;
    out->pclk2_hz  = 170000000u;
}
