#include "drivers/gc9a01.h"

/*
 * TODO: the GC9A01A datasheet is not vendored yet (docs/datasheets). Do not
 * invent command/register values; add GC9A01A.pdf first, then implement:
 *  - reset pulse on PA2 (shared)
 *  - init sequence (sleep out, pixel format RGB565, MADCTL, inversion, ...)
 *  - CASET/RASET window + RAMWR for strip blits
 */
void gc9a01_reset(void)
{
}

void gc9a01_init(panel_t p)
{
    (void)p;
}

void gc9a01_set_window(panel_t p, uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1)
{
    (void)p;
    (void)x0;
    (void)y0;
    (void)x1;
    (void)y1;
}

void gc9a01_blit_strip(panel_t p, const uint16_t *px,
                       uint16_t x, uint16_t y, uint16_t w, uint16_t h)
{
    (void)p;
    (void)px;
    (void)x;
    (void)y;
    (void)w;
    (void)h;
}
