#ifndef GAUGEX_GAUGES_H
#define GAUGEX_GAUGES_H

#include <stdbool.h>
#include "can_decode.h"

typedef enum {
    GAUGE_SPEED = 0,
    GAUGE_RPM,
    GAUGE_COOLANT,
    GAUGE_FUEL,
    GAUGE_BATTERY,
    GAUGE_OIL_TEMP,
    GAUGE_COUNT
} gauge_id_t;

typedef struct {
    float value;
    float min;
    float max;
    const char *unit;
    bool present;   /* value decoded / PID exposed by the car */
} gauge_t;

/* Map decoded OBD state onto the fixed gauge set. Pure function. */
void gauges_update(gauge_t out[GAUGE_COUNT], const obd_state_t *st);

#endif /* GAUGEX_GAUGES_H */
