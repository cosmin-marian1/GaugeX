#include "drivers/buttons.h"

#if defined(GAUGEX_TARGET)
#include "stm32g4xx_ll_bus.h"
#include "stm32g4xx_ll_gpio.h"
#include "board_pins.h"
#endif

#define BTN_DEBOUNCE_SAMPLES 5u

void buttons_init(buttons_t *b)
{
    debounce_init(&b->b1, BTN_DEBOUNCE_SAMPLES, false);
    debounce_init(&b->b2, BTN_DEBOUNCE_SAMPLES, false);

#if defined(GAUGEX_TARGET)
    LL_AHB2_GRP1_EnableClock(LL_AHB2_GRP1_PERIPH_GPIOB);
    LL_GPIO_SetPinMode(GPIOB, LL_GPIO_PIN_1, LL_GPIO_MODE_INPUT);   /* PB1 */
    LL_GPIO_SetPinMode(GPIOB, LL_GPIO_PIN_2, LL_GPIO_MODE_INPUT);   /* PB2 */
#endif
}

void buttons_update(buttons_t *b, bool raw1, bool raw2)
{
    (void)debounce_update(&b->b1, raw1);
    (void)debounce_update(&b->b2, raw2);
}

bool buttons_pressed(const buttons_t *b, int idx)
{
    return (idx != 0) ? b->b2.stable : b->b1.stable;
}

bool buttons_read_raw(int idx)
{
#if defined(GAUGEX_TARGET)
    if (idx != 0) {
        return LL_GPIO_IsInputPinSet(GPIOB, LL_GPIO_PIN_2) != 0u;
    }
    return LL_GPIO_IsInputPinSet(GPIOB, LL_GPIO_PIN_1) != 0u;
#else
    (void)idx;
    return false;
#endif
}
