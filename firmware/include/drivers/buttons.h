#ifndef GAUGEX_DRIVERS_BUTTONS_H
#define GAUGEX_DRIVERS_BUTTONS_H

#include <stdbool.h>
#include "debounce.h"

typedef struct {
    debounce_t b1;
    debounce_t b2;
} buttons_t;

void buttons_init(buttons_t *b);

/* Core, host-testable: feed raw levels (true = pressed). */
void buttons_update(buttons_t *b, bool raw1, bool raw2);
bool buttons_pressed(const buttons_t *b, int idx);

/* Target-only: read PB1 / PB2. */
bool buttons_read_raw(int idx);

#endif /* GAUGEX_DRIVERS_BUTTONS_H */
