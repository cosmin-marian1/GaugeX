#ifndef GAUGEX_UI_H
#define GAUGEX_UI_H

#include "gauges.h"

/*
 * LVGL 9 gauge UI: black background, three vertical bars (RPM / oil / water)
 * whose colour runs white -> red with the value. Header is LVGL-free.
 */
typedef struct ui ui_t;

ui_t *ui_create(void);
void  ui_update(ui_t *ui, const gauge_t g[GAUGE_COUNT]);

/* Test hook: bar value (0..1000) for gauge idx (0=RPM, 1=OIL, 2=H2O). */
int   ui_bar_value(const ui_t *ui, int idx);

#endif /* GAUGEX_UI_H */
