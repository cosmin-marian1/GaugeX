#include "drivers/gc9a01.h"

#if defined(GAUGEX_TARGET)

#include <stddef.h>
#include "stm32g4xx_ll_bus.h"
#include "stm32g4xx_ll_gpio.h"
#include "board_pins.h"

/*
 * GC9A01 command codes and the minimal power-on sequence come from
 * docs/datasheets/GC9A01A.pdf (SLPOUT 11h, COLMOD 3Ah, MADCTL 36h, INVON 21h,
 * DISPON 29h, CASET 2Ah, RASET 2Bh, RAMWR 2Ch). Panel-dependent values
 * (MADCTL orientation/BGR, inversion) are marked [VERIFY].
 */

static uint8_t s_chunk[480];   /* 240 px, byte-swapped RGB565 */

static void delay_ms(uint32_t ms)
{
    /* Rough busy loop; RCC-driven timer later. */
    for (volatile uint32_t i = 0; i < ms * 4000u; i++) {
    }
}

static GPIO_TypeDef *port_of(uint32_t n)
{
    switch (n) {
    case 0: return GPIOA;
    case 1: return GPIOB;
    case 2: return GPIOC;
    default: return 0;
    }
}

static void pin_out(uint32_t port, uint32_t pin)
{
    GPIO_TypeDef *p = port_of(port);
    LL_GPIO_SetPinMode(p, 1u << pin, LL_GPIO_MODE_OUTPUT);
    LL_GPIO_SetPinOutputType(p, 1u << pin, LL_GPIO_OUTPUT_PUSHPULL);
    LL_GPIO_SetPinSpeed(p, 1u << pin, LL_GPIO_SPEED_FREQ_HIGH);
}

static void pin_set(uint32_t port, uint32_t pin, bool v)
{
    GPIO_TypeDef *p = port_of(port);
    if (v) {
        LL_GPIO_SetOutputPin(p, 1u << pin);
    } else {
        LL_GPIO_ResetOutputPin(p, 1u << pin);
    }
}

static void cs_assert(panel_t p)
{
    switch (p) {
    case PANEL_1: pin_set(DISP1_CS_PORT, DISP1_CS_PIN, false); break;
    case PANEL_2: pin_set(DISP2_CS_PORT, DISP2_CS_PIN, false); break;
    case PANEL_3: pin_set(DISP3_CS_PORT, DISP3_CS_PIN, false); break;
    default: break;
    }
}

static void cs_release(panel_t p)
{
    switch (p) {
    case PANEL_1: pin_set(DISP1_CS_PORT, DISP1_CS_PIN, true); break;
    case PANEL_2: pin_set(DISP2_CS_PORT, DISP2_CS_PIN, true); break;
    case PANEL_3: pin_set(DISP3_CS_PORT, DISP3_CS_PIN, true); break;
    default: break;
    }
}

static void set_dc(panel_t p, bool data)
{
    switch (p) {
    case PANEL_1: pin_set(DISP1_DC_PORT, DISP1_DC_PIN, data); break;
    case PANEL_2: pin_set(DISP2_DC_PORT, DISP2_DC_PIN, data); break;
    case PANEL_3: pin_set(DISP3_DC_PORT, DISP3_DC_PIN, data); break;
    default: break;
    }
}

static void send_blocking(panel_t p, const uint8_t *d, size_t n)
{
    while (spi_dma_busy(p)) {
    }
    (void)spi_dma_send(p, d, n);
    while (spi_dma_busy(p)) {
    }
}

static void write_cmd(panel_t p, uint8_t cmd)
{
    cs_assert(p);
    set_dc(p, false);
    send_blocking(p, &cmd, 1);
    cs_release(p);
}

static void write_data(panel_t p, const uint8_t *d, size_t n)
{
    cs_assert(p);
    set_dc(p, true);
    send_blocking(p, d, n);
    cs_release(p);
}

#endif /* GAUGEX_TARGET */

void gc9a01_reset(void)
{
#if defined(GAUGEX_TARGET)
    pin_out(DISP_RST_PORT, DISP_RST_PIN);
    pin_set(DISP_RST_PORT, DISP_RST_PIN, true);
    delay_ms(10);
    pin_set(DISP_RST_PORT, DISP_RST_PIN, false);
    delay_ms(10);
    pin_set(DISP_RST_PORT, DISP_RST_PIN, true);
    delay_ms(120);
#endif
}

void gc9a01_init(panel_t p)
{
#if defined(GAUGEX_TARGET)
    /* Reset is shared by all three panels; the caller does gc9a01_reset() once. */
    write_cmd(p, 0x01u);            /* SWRESET */
    delay_ms(120);
    write_cmd(p, 0x11u);            /* SLPOUT */
    delay_ms(120);

    {
        uint8_t colmod = 0x05u;     /* 16-bit RGB565 [VERIFY] */
        write_cmd(p, 0x3Au);        /* COLMOD */
        write_data(p, &colmod, 1);
    }
    {
        uint8_t madctl = 0x00u;     /* orientation / BGR [VERIFY] */
        write_cmd(p, 0x36u);        /* MADCTL */
        write_data(p, &madctl, 1);
    }

    write_cmd(p, 0x21u);            /* INVON [VERIFY] */
    write_cmd(p, 0x29u);            /* DISPON */
    delay_ms(20);
#else
    (void)p;
#endif
}

void gc9a01_set_window(panel_t p, uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1)
{
#if defined(GAUGEX_TARGET)
    uint8_t caset[4] = {(uint8_t)(x0 >> 8), (uint8_t)x0, (uint8_t)(x1 >> 8), (uint8_t)x1};
    uint8_t raset[4] = {(uint8_t)(y0 >> 8), (uint8_t)y0, (uint8_t)(y1 >> 8), (uint8_t)y1};
    write_cmd(p, 0x2Au);            /* CASET */
    write_data(p, caset, 4);
    write_cmd(p, 0x2Bu);            /* RASET */
    write_data(p, raset, 4);
    write_cmd(p, 0x2Cu);            /* RAMWR */
#else
    (void)p;
    (void)x0;
    (void)y0;
    (void)x1;
    (void)y1;
#endif
}

void gc9a01_blit_strip(panel_t p, const uint16_t *px,
                       uint16_t x, uint16_t y, uint16_t w, uint16_t h)
{
#if defined(GAUGEX_TARGET)
    gc9a01_set_window(p, x, y, (uint16_t)(x + w - 1u), (uint16_t)(y + h - 1u));

    cs_assert(p);
    set_dc(p, true);

    uint32_t total = (uint32_t)w * (uint32_t)h;
    uint32_t i = 0;
    while (i < total) {
        uint32_t n = total - i;
        if (n > 240u) {
            n = 240u;
        }
        for (uint32_t k = 0; k < n; k++) {
            uint16_t v = px[i + k];
            s_chunk[2u * k] = (uint8_t)(v >> 8);
            s_chunk[2u * k + 1u] = (uint8_t)(v & 0xFFu);
        }
        send_blocking(p, s_chunk, (size_t)n * 2u);
        i += n;
    }

    cs_release(p);
#else
    (void)p;
    (void)px;
    (void)x;
    (void)y;
    (void)w;
    (void)h;
#endif
}
