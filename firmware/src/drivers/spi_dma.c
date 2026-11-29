#include "drivers/spi_dma.h"

#if defined(GAUGEX_TARGET)
#include "stm32g4xx_ll_bus.h"
#include "stm32g4xx_ll_dma.h"
#include "stm32g4xx_ll_dmamux.h"
#include "stm32g4xx_ll_gpio.h"
#include "stm32g4xx_ll_spi.h"
#include "board_pins.h"

typedef struct {
    DMA_TypeDef *dma;
    uint32_t     ch;
    uint32_t     dmamux_ch;
    uint32_t     req;
} dma_map_t;

/* DMAMUX request ids from the ST headers (SPI1_TX=11, SPI2_TX=13, SPI3_TX=15). */
static const dma_map_t k_dma[PANEL_COUNT] = {
    { DMA1, LL_DMA_CHANNEL_1, LL_DMAMUX_CHANNEL_0, LL_DMAMUX_REQ_SPI1_TX },
    { DMA1, LL_DMA_CHANNEL_2, LL_DMAMUX_CHANNEL_1, LL_DMAMUX_REQ_SPI2_TX },
    { DMA1, LL_DMA_CHANNEL_3, LL_DMAMUX_CHANNEL_2, LL_DMAMUX_REQ_SPI3_TX },
};

static SPI_TypeDef *spi_of(panel_t p)
{
    switch (p) {
    case PANEL_1: return SPI1;
    case PANEL_2: return SPI2;
    case PANEL_3: return SPI3;
    default:      return 0;
    }
}

static void gpio_af(GPIO_TypeDef *port, uint32_t pin, uint32_t af)
{
    LL_GPIO_SetPinMode(port, pin, LL_GPIO_MODE_ALTERNATE);
    LL_GPIO_SetPinOutputType(port, pin, LL_GPIO_OUTPUT_PUSHPULL);
    LL_GPIO_SetPinSpeed(port, pin, LL_GPIO_SPEED_FREQ_HIGH);
    if (pin <= LL_GPIO_PIN_7) {
        LL_GPIO_SetAFPin_0_7(port, pin, af);
    } else {
        LL_GPIO_SetAFPin_8_15(port, pin, af);
    }
}

static void gpio_out(GPIO_TypeDef *port, uint32_t pin)
{
    LL_GPIO_SetPinMode(port, pin, LL_GPIO_MODE_OUTPUT);
    LL_GPIO_SetPinOutputType(port, pin, LL_GPIO_OUTPUT_PUSHPULL);
    LL_GPIO_SetPinSpeed(port, pin, LL_GPIO_SPEED_FREQ_HIGH);
}
#endif

void spi_dma_init(void)
{
#if defined(GAUGEX_TARGET)
    LL_AHB2_GRP1_EnableClock(LL_AHB2_GRP1_PERIPH_GPIOA);
    LL_AHB2_GRP1_EnableClock(LL_AHB2_GRP1_PERIPH_GPIOB);
    LL_AHB1_GRP1_EnableClock(LL_AHB1_GRP1_PERIPH_DMA1);
    LL_APB2_GRP1_EnableClock(LL_APB2_GRP1_PERIPH_SPI1);
    LL_APB1_GRP1_EnableClock(LL_APB1_GRP1_PERIPH_SPI2);
    LL_APB1_GRP1_EnableClock(LL_APB1_GRP1_PERIPH_SPI3);

    /* Display 1: PA5 SCK / PA7 MOSI (AF5), PA4 CS / PA3 DC (out). */
    gpio_af(GPIOA, LL_GPIO_PIN_5, LL_GPIO_AF_5);
    gpio_af(GPIOA, LL_GPIO_PIN_7, LL_GPIO_AF_5);
    gpio_out(GPIOA, LL_GPIO_PIN_4);
    gpio_out(GPIOA, LL_GPIO_PIN_3);

    /* Display 2: PB13 SCK / PB15 MOSI (AF5), PB12 CS / PB14 DC (out). */
    gpio_af(GPIOB, LL_GPIO_PIN_13, LL_GPIO_AF_5);
    gpio_af(GPIOB, LL_GPIO_PIN_15, LL_GPIO_AF_5);
    gpio_out(GPIOB, LL_GPIO_PIN_12);
    gpio_out(GPIOB, LL_GPIO_PIN_14);

    /* Display 3: PB3 SCK / PB5 MOSI (AF6), PB6 CS / PB7 DC (out). */
    gpio_af(GPIOB, LL_GPIO_PIN_3, LL_GPIO_AF_6);
    gpio_af(GPIOB, LL_GPIO_PIN_5, LL_GPIO_AF_6);
    gpio_out(GPIOB, LL_GPIO_PIN_6);
    gpio_out(GPIOB, LL_GPIO_PIN_7);

    /* Shared reset on PA2. */
    gpio_out(GPIOA, LL_GPIO_PIN_2);
    LL_GPIO_SetOutputPin(GPIOA, LL_GPIO_PIN_2);

    /* SPI mode 0, 8-bit, /4 (42.5 MHz from 170, 4 MHz from HSI 16). */
    LL_SPI_InitTypeDef init;
    LL_SPI_StructInit(&init);
    init.TransferDirection = LL_SPI_FULL_DUPLEX;
    init.Mode              = LL_SPI_MODE_MASTER;
    init.DataWidth         = LL_SPI_DATAWIDTH_8BIT;
    init.ClockPolarity     = LL_SPI_POLARITY_LOW;
    init.ClockPhase        = LL_SPI_PHASE_1EDGE;
    init.NSS               = LL_SPI_NSS_SOFT;
    init.BaudRate          = LL_SPI_BAUDRATEPRESCALER_DIV4;
    init.BitOrder          = LL_SPI_MSB_FIRST;
    init.CRCCalculation    = LL_SPI_CRCCALCULATION_DISABLE;

    (void)LL_SPI_Init(SPI1, &init);
    (void)LL_SPI_Init(SPI2, &init);
    (void)LL_SPI_Init(SPI3, &init);
    LL_SPI_Enable(SPI1);
    LL_SPI_Enable(SPI2);
    LL_SPI_Enable(SPI3);

    /* DMA: one TX channel per panel, memory -> SPI DR, 8-bit. */
    for (uint32_t i = 0; i < PANEL_COUNT; i++) {
        LL_DMAMUX_SetRequestID(DMAMUX1, k_dma[i].dmamux_ch, k_dma[i].req);
        LL_DMA_SetDataTransferDirection(k_dma[i].dma, k_dma[i].ch,
                                        LL_DMA_DIRECTION_MEMORY_TO_PERIPH);
        LL_DMA_SetChannelPriorityLevel(k_dma[i].dma, k_dma[i].ch, LL_DMA_PRIORITY_HIGH);
        LL_DMA_SetMode(k_dma[i].dma, k_dma[i].ch, LL_DMA_MODE_NORMAL);
        LL_DMA_SetPeriphIncMode(k_dma[i].dma, k_dma[i].ch, LL_DMA_PERIPH_NOINCREMENT);
        LL_DMA_SetMemoryIncMode(k_dma[i].dma, k_dma[i].ch, LL_DMA_MEMORY_INCREMENT);
        LL_DMA_SetPeriphSize(k_dma[i].dma, k_dma[i].ch, LL_DMA_PDATAALIGN_BYTE);
        LL_DMA_SetMemorySize(k_dma[i].dma, k_dma[i].ch, LL_DMA_MDATAALIGN_BYTE);
    }
#endif
}

bool spi_dma_send(panel_t p, const uint8_t *buf, size_t len)
{
#if defined(GAUGEX_TARGET)
    if (p >= PANEL_COUNT) {
        return false;
    }
    SPI_TypeDef *spi = spi_of(p);
    const dma_map_t *m = &k_dma[p];
    if (spi == 0 || LL_DMA_IsEnabledChannel(m->dma, m->ch) != 0) {
        return false;   /* busy */
    }
    LL_DMA_ConfigAddresses(m->dma, m->ch, (uint32_t)buf, (uint32_t)&spi->DR,
                           LL_DMA_DIRECTION_MEMORY_TO_PERIPH);
    LL_DMA_SetDataLength(m->dma, m->ch, len);
    LL_SPI_EnableDMAReq_TX(spi);
    LL_DMA_EnableChannel(m->dma, m->ch);
    return true;
#else
    (void)p;
    (void)buf;
    (void)len;
    return false;
#endif
}

bool spi_dma_busy(panel_t p)
{
#if defined(GAUGEX_TARGET)
    if (p >= PANEL_COUNT) {
        return false;
    }
    return LL_DMA_IsEnabledChannel(k_dma[p].dma, k_dma[p].ch) != 0;
#else
    (void)p;
    return false;
#endif
}
