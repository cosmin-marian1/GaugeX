#include "drivers/gc9a01.h"

#if defined(GAUGEX_TARGET)

#include <stddef.h>
#include "stm32g4xx_ll_bus.h"
#include "stm32g4xx_ll_gpio.h"
#include "board_pins.h"

/* Command codes below are [VERIFY] against the GC9A01A datasheet (not vendored
 * yet). The init sequence is intentionally not guessed. */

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

static void write_cmd(panel_t p, uint8_t cmd)
{
    cs_assert(p);
    set_dc(p, false);
    (void)spi_dma_send(p, &cmd, 1);
    cs_release(p);
}

static void write_data(panel_t p, const uint8_t *d, size_t n)
{
    cs_assert(p);
    set_dc(p, true);
    (void)spi_dma_send(p, d, n);
    cs_release(p);
}

#endif /* GAUGEX_TARGET */

void gc9a01_reset(void)
{
#if defined(GAUGEX_TARGET)
    pin_out(DISP_RST_PORT, DISP_RST_PIN);
    pin_set(DISP_RST_PORT, DISP_RST_PIN, true);
    for (volatile uint32_t i = 0; i < 100000u; i++) {
    }
    pin_set(DISP_RST_PORT, DISP_RST_PIN, false);
    for (volatile uint32_t i = 0; i < 100000u; i++) {
    }
    pin_set(DISP_RST_PORT, DISP_RST_PIN, true);
    for (volatile uint32_t i = 0; i < 100000u; i++) {
    }
#endif
}

void gc9a01_init(panel_t p)
{
    /* TODO: sleep-out / pixel format RGB565 / MADCTL / inversion sequence from
     * the GC9A01A datasheet. Do not invent register values. */
    (void)p;
}

void gc9a01_set_window(panel_t p, uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1)
{
#if defined(GAUGEX_TARGET)
    uint8_t caset[4] = {(uint8_t)(x0 >> 8), (uint8_t)x0, (uint8_t)(x1 >> 8), (uint8_t)x1};
    uint8_t raset[4] = {(uint8_t)(y0 >> 8), (uint8_t)y0, (uint8_t)(y1 >> 8), (uint8_t)y1};
    write_cmd(p, 0x2Au);            /* CASET [VERIFY] */
    write_data(p, caset, 4);
    write_cmd(p, 0x2Bu);            /* RASET [VERIFY] */
    write_data(p, raset, 4);
    write_cmd(p, 0x2Cu);            /* RAMWR [VERIFY] */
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
    for (uint32_t i = 0; i < (uint32_t)w * (uint32_t)h; i++) {
        uint8_t b[2] = {(uint8_t)(px[i] >> 8), (uint8_t)(px[i] & 0xFFu)};
        (void)spi_dma_send(p, b, 2);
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
