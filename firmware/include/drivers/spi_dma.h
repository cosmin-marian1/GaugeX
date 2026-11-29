#ifndef GAUGEX_DRIVERS_SPI_DMA_H
#define GAUGEX_DRIVERS_SPI_DMA_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

typedef enum {
    PANEL_1 = 0,   /* SPI1 */
    PANEL_2,       /* SPI2 */
    PANEL_3,       /* SPI3 */
    PANEL_COUNT
} panel_t;

void spi_dma_init(void);

/* Start an async transmit; returns false if the channel is busy. */
bool spi_dma_send(panel_t p, const uint8_t *buf, size_t len);
bool spi_dma_busy(panel_t p);

#endif /* GAUGEX_DRIVERS_SPI_DMA_H */
