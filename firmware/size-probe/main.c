/* A0 size probe: the exact widgets + fonts the real UI will use.
 * Not a runnable app; built only to measure flash/RAM with arm-none-eabi-size. */
#include "lvgl.h"

LV_FONT_DECLARE(custom_font_28);

static void build_ui(void)
{
    lv_obj_t *scr = lv_screen_active();

    /* speed: arc + big number */
    lv_obj_t *arc = lv_arc_create(scr);
    lv_obj_set_size(arc, 220, 220);
    lv_arc_set_range(arc, 0, 260);
    lv_arc_set_value(arc, 120);
    lv_obj_center(arc);

    lv_obj_t *speed = lv_label_create(scr);
    lv_label_set_text(speed, "120");
    lv_obj_set_style_text_font(speed, &custom_font_28, 0);
    lv_obj_center(speed);

    /* rpm: round scale */
    lv_obj_t *rpm = lv_scale_create(scr);
    lv_scale_set_mode(rpm, LV_SCALE_MODE_ROUND_INNER);
    lv_scale_set_range(rpm, 0, 8000);
    lv_scale_set_total_tick_count(rpm, 9);
    lv_scale_set_major_tick_every(rpm, 1);
    lv_obj_set_size(rpm, 240, 240);

    /* temperature: bar */
    lv_obj_t *bar = lv_bar_create(scr);
    lv_obj_set_size(bar, 200, 10);
    lv_bar_set_range(bar, 0, 120);
    lv_bar_set_value(bar, 90, LV_ANIM_OFF);

    /* small unit label */
    lv_obj_t *unit = lv_label_create(scr);
    lv_label_set_text(unit, "km/h");
    lv_obj_set_style_text_font(unit, &lv_font_montserrat_14, 0);
}

int main(void)
{
    lv_init();
    lv_display_create(240, 240);
    build_ui();
    for (;;) { }
}
