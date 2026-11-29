#ifndef GAUGEX_UI_H
#define GAUGEX_UI_H

#include "gauges.h"

/*
 * LVGL 9 gauge UI. Header is LVGL-free (opaque handle) so the host core build
 * does not need LVGL; ui.c includes lvgl.h.
 */
typedef struct ui ui_t;

ui_t *ui_create(void);
void  ui_update(ui_t *ui, const gauge_t g[GAUGE_COUNT]);

/* Test hook: current speed arc value. */
int   ui_arc_value(const ui_t *ui);

#endif /* GAUGEX_UI_H */
