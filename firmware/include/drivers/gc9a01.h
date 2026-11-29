#ifndef GAUGEX_DRIVERS_GC9A01_H
#define GAUGEX_DRIVERS_GC9A01_H

#include <stdint.h>
#include "drivers/spi_dma.h"

/*
 * GC9A01 240x240 round panel, write-only SPI (SCK+MOSI).  CS/DC per panel,
 * RST shared. Init sequence and command values must come from the GC9A01A
 * datasheet (not vendored yet) - do not invent register values here.
 */
void gc9a01_reset(void);
void gc9a01_init(panel_t p);
void gc9a01_set_window(panel_t p, uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1);

/* Send an RGB565 strip; pixels are row-major, w*h. */
void gc9a01_blit_strip(panel_t p, const uint16_t *px,
                       uint16_t x, uint16_t y, uint16_t w, uint16_t h);

#endif /* GAUGEX_DRIVERS_GC9A01_H */
