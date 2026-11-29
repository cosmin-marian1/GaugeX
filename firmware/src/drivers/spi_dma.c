#include "drivers/spi_dma.h"

#if defined(GAUGEX_TARGET)
#include "stm32g4xx_ll_bus.h"
#include "stm32g4xx_ll_gpio.h"
#include "stm32g4xx_ll_spi.h"
#include "board_pins.h"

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
#endif
}

bool spi_dma_send(panel_t p, const uint8_t *buf, size_t len)
{
#if defined(GAUGEX_TARGET)
    SPI_TypeDef *spi = spi_of(p);
    if (spi == 0) {
        return false;
    }
    /* TODO(DMA): hand off to DMA2 via DMAMUX (RM0440 DMA request mapping
     * [VERIFY]); blocking now so the display path works. */
    for (size_t i = 0; i < len; i++) {
        while (LL_SPI_IsActiveFlag_TXE(spi) == 0) {
        }
        LL_SPI_TransmitData8(spi, buf[i]);
    }
    while (LL_SPI_IsActiveFlag_TXE(spi) == 0) {
    }
    while (LL_SPI_IsActiveFlag_BSY(spi) != 0) {
    }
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
    SPI_TypeDef *spi = spi_of(p);
    return (spi != 0) && (LL_SPI_IsActiveFlag_BSY(spi) != 0);
#else
    (void)p;
    return false;
#endif
}
