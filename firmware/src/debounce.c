#include "debounce.h"

void debounce_init(debounce_t *d, uint8_t threshold, bool initial)
{
    d->stable = initial;
    d->raw_last = initial;
    d->count = 0u;
    d->threshold = (threshold == 0u) ? 1u : threshold;
}

bool debounce_update(debounce_t *d, bool raw)
{
    if (raw == d->raw_last) {
        if (d->count < 255u) {
            d->count++;
        }
    } else {
        d->raw_last = raw;
        d->count = 1u;   /* this sample already counts at the new level */
    }

    if (d->count >= d->threshold && d->stable != raw) {
        d->stable = raw;
        return true;
    }
    return false;
}
