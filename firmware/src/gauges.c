#include "gauges.h"

static gauge_t make(float v, float mn, float mx, const char *u, bool present)
{
    gauge_t g;
    g.value = v;
    g.min = mn;
    g.max = mx;
    g.unit = u;
    g.present = present;
    return g;
}

void gauges_update(gauge_t out[GAUGE_COUNT], const obd_state_t *st)
{
    out[GAUGE_SPEED]   = make(st->speed_kmh,   0.0f,  260.0f, "km/h", st->valid_speed);
    out[GAUGE_RPM]     = make(st->rpm,         0.0f, 8000.0f, "rpm",  st->valid_rpm);
    out[GAUGE_COOLANT] = make(st->coolant_c,  40.0f,  130.0f, "C",    st->valid_coolant);
    out[GAUGE_FUEL]    = make(st->fuel_pct,    0.0f,  100.0f, "%",    st->valid_fuel);
    out[GAUGE_BATTERY] = make(st->battery_v,  10.0f,   16.0f, "V",    st->valid_battery);
    out[GAUGE_OIL_TEMP] = make(st->oil_temp_c, 0.0f, 160.0f, "C",    st->valid_oil_temp);
}
