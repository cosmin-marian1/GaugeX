#ifndef GAUGEX_DEBOUNCE_H
#define GAUGEX_DEBOUNCE_H

#include <stdint.h>
#include <stdbool.h>

/*
 * Sample-count debounce: the stable state only changes after `threshold`
 * consecutive samples at the new level. Pure logic, host-testable.
 */
typedef struct {
    bool    stable;
    bool    raw_last;
    uint8_t count;
    uint8_t threshold;
} debounce_t;

void debounce_init(debounce_t *d, uint8_t threshold, bool initial);

/* Feed one raw sample. Returns true when the stable state changed. */
bool debounce_update(debounce_t *d, bool raw);

#endif /* GAUGEX_DEBOUNCE_H */
