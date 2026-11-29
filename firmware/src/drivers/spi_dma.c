#include "drivers/spi_dma.h"

/*
 * TODO(LL): SPI1/SPI2/SPI3 + DMA2, 8-bit, mode 0, CS/DC by software.
 * Operating points 42.5 / 21.25 MHz (APB 170 MHz / 4, / 8).
 * Refs: DS12288 Table 89 (SPI master ceiling); RM0440 SPI/DMAMUX [VERIFY].
 */
void spi_dma_init(void)
{
}

bool spi_dma_send(panel_t p, const uint8_t *buf, size_t len)
{
    (void)p;
    (void)buf;
    (void)len;
    return false;
}

bool spi_dma_busy(panel_t p)
{
    (void)p;
    return false;
}
