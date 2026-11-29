#include "drivers/buttons.h"

#define BTN_DEBOUNCE_SAMPLES 5u

void buttons_init(buttons_t *b)
{
    debounce_init(&b->b1, BTN_DEBOUNCE_SAMPLES, false);
    debounce_init(&b->b2, BTN_DEBOUNCE_SAMPLES, false);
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
    (void)idx;
    return false;   /* TODO(LL): read PB1 / PB2 */
}
