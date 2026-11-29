#include "ui.h"

#include "lvgl.h"

LV_FONT_DECLARE(custom_font_28);

/* Big-number font: override with -DUI_FONT_BIG=&my_font on the target. */
#ifndef UI_FONT_BIG
#define UI_FONT_BIG (&lv_font_montserrat_14)
#endif

struct ui {
    lv_obj_t *speed_arc;
    lv_obj_t *speed_label;
    lv_obj_t *rpm_scale;
    lv_obj_t *coolant_bar;
    lv_obj_t *fuel_bar;
    lv_obj_t *battery_label;
};

static struct ui g_ui;

ui_t *ui_create(void)
{
    struct ui *u = &g_ui;
    lv_obj_t *scr = lv_screen_active();

    u->speed_arc = lv_arc_create(scr);
    lv_obj_set_size(u->speed_arc, 220, 220);
    lv_arc_set_range(u->speed_arc, 0, 260);
    lv_obj_center(u->speed_arc);

    u->speed_label = lv_label_create(scr);
    lv_label_set_text(u->speed_label, "--");
    lv_obj_set_style_text_font(u->speed_label, UI_FONT_BIG, 0);
    lv_obj_center(u->speed_label);

    u->rpm_scale = lv_scale_create(scr);
    lv_scale_set_mode(u->rpm_scale, LV_SCALE_MODE_ROUND_INNER);
    lv_scale_set_range(u->rpm_scale, 0, 8000);
    lv_scale_set_total_tick_count(u->rpm_scale, 9);
    lv_scale_set_major_tick_every(u->rpm_scale, 1);
    lv_obj_set_size(u->rpm_scale, 240, 240);
    lv_obj_align(u->rpm_scale, LV_ALIGN_CENTER, 0, 0);

    u->coolant_bar = lv_bar_create(scr);
    lv_obj_set_size(u->coolant_bar, 200, 8);
    lv_bar_set_range(u->coolant_bar, 40, 130);
    lv_obj_align(u->coolant_bar, LV_ALIGN_BOTTOM_MID, 0, -30);

    u->fuel_bar = lv_bar_create(scr);
    lv_obj_set_size(u->fuel_bar, 200, 8);
    lv_bar_set_range(u->fuel_bar, 0, 100);
    lv_obj_align(u->fuel_bar, LV_ALIGN_BOTTOM_MID, 0, -16);

    u->battery_label = lv_label_create(scr);
    lv_label_set_text(u->battery_label, "--");
    lv_obj_align(u->battery_label, LV_ALIGN_TOP_RIGHT, -8, 8);

    return u;
}

void ui_update(ui_t *u, const gauge_t g[GAUGE_COUNT])
{
    char buf[16];

    if (g[GAUGE_SPEED].present) {
        lv_arc_set_value(u->speed_arc, (int32_t)g[GAUGE_SPEED].value);
        lv_snprintf(buf, sizeof(buf), "%.0f", (double)g[GAUGE_SPEED].value);
    } else {
        lv_arc_set_value(u->speed_arc, 0);
        lv_snprintf(buf, sizeof(buf), "--");
    }
    lv_label_set_text(u->speed_label, buf);

    if (g[GAUGE_COOLANT].present) {
        lv_bar_set_value(u->coolant_bar, (int32_t)g[GAUGE_COOLANT].value, LV_ANIM_OFF);
    }
    if (g[GAUGE_FUEL].present) {
        lv_bar_set_value(u->fuel_bar, (int32_t)g[GAUGE_FUEL].value, LV_ANIM_OFF);
    }

    if (g[GAUGE_BATTERY].present) {
        lv_snprintf(buf, sizeof(buf), "%.1f V", (double)g[GAUGE_BATTERY].value);
    } else {
        lv_snprintf(buf, sizeof(buf), "--");
    }
    lv_label_set_text(u->battery_label, buf);
}

int ui_arc_value(const ui_t *u)
{
    return (int)lv_arc_get_value(u->speed_arc);
}
