#include "ui.h"

#include "lvgl.h"

LV_FONT_DECLARE(custom_font_28);

#ifndef UI_FONT_BIG
#define UI_FONT_BIG (&lv_font_montserrat_14)
#endif

#define UI_GAUGES 3

typedef struct {
    gauge_id_t id;
    const char *unit;
    float min;
    float max;
} gauge_cfg_t;

/* Order: RPM, oil temperature, water (coolant) temperature. */
static const gauge_cfg_t k_cfg[UI_GAUGES] = {
    { GAUGE_RPM,      "RPM",   0.0f, 8000.0f },
    { GAUGE_OIL_TEMP, "OIL",   0.0f,  160.0f },
    { GAUGE_COOLANT,  "H2O",  40.0f,  130.0f },
};

struct ui {
    lv_obj_t *bar[UI_GAUGES];
    lv_obj_t *value[UI_GAUGES];
};

static int to_bar(float f)
{
    if (f < 0.0f) {
        return 0;
    }
    if (f > 1.0f) {
        f = 1.0f;
    }
    return (int)(f * 1000.0f + 0.5f);
}

/* White (cold) -> red (hot). */
static lv_color_t heat_color(float f)
{
    if (f < 0.0f) {
        f = 0.0f;
    }
    if (f > 1.0f) {
        f = 1.0f;
    }
    uint8_t gb = (uint8_t)(255.0f * (1.0f - f));
    return lv_color_make(255u, gb, gb);
}

ui_t *ui_create(void)
{
    static struct ui s_ui;
    struct ui *u = &s_ui;
    lv_obj_t *scr = lv_screen_active();

    lv_obj_set_style_bg_color(scr, lv_color_make(0, 0, 0), 0);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);

    for (int i = 0; i < UI_GAUGES; i++) {
        int col = 40 + i * 80;

        u->value[i] = lv_label_create(scr);
        lv_label_set_text(u->value[i], "--");
        lv_obj_set_style_text_color(u->value[i], lv_color_make(255, 255, 255), 0);
        lv_obj_set_style_text_font(u->value[i], UI_FONT_BIG, 0);
        lv_obj_set_pos(u->value[i], col - 35, 22);
        lv_obj_set_width(u->value[i], 70);
        lv_obj_set_style_text_align(u->value[i], LV_TEXT_ALIGN_CENTER, 0);

        u->bar[i] = lv_bar_create(scr);
        lv_obj_set_size(u->bar[i], 22, 120);
        lv_obj_set_pos(u->bar[i], col - 11, 62);
        lv_bar_set_orientation(u->bar[i], LV_BAR_ORIENTATION_VERTICAL);
        lv_bar_set_range(u->bar[i], 0, 1000);
        lv_bar_set_value(u->bar[i], 0, LV_ANIM_OFF);

        lv_obj_set_style_bg_color(u->bar[i], lv_color_make(0x22, 0x22, 0x22), LV_PART_MAIN);
        lv_obj_set_style_bg_opa(u->bar[i], LV_OPA_COVER, LV_PART_MAIN);
        lv_obj_set_style_radius(u->bar[i], 6, LV_PART_MAIN);
        lv_obj_set_style_bg_color(u->bar[i], lv_color_make(255, 255, 255), LV_PART_INDICATOR);
        lv_obj_set_style_bg_opa(u->bar[i], LV_OPA_COVER, LV_PART_INDICATOR);
        lv_obj_set_style_radius(u->bar[i], 6, LV_PART_INDICATOR);

        lv_obj_t *unit = lv_label_create(scr);
        lv_label_set_text(unit, k_cfg[i].unit);
        lv_obj_set_style_text_color(unit, lv_color_make(160, 160, 160), 0);
        lv_obj_set_style_text_font(unit, &lv_font_montserrat_14, 0);
        lv_obj_set_pos(unit, col - 35, 188);
        lv_obj_set_width(unit, 70);
        lv_obj_set_style_text_align(unit, LV_TEXT_ALIGN_CENTER, 0);
    }

    return u;
}

void ui_update(ui_t *u, const gauge_t g[GAUGE_COUNT])
{
    char buf[16];

    for (int i = 0; i < UI_GAUGES; i++) {
        const gauge_t *src = &g[k_cfg[i].id];
        float v = src->value;
        float span = k_cfg[i].max - k_cfg[i].min;
        float f = (span > 0.0f) ? (v - k_cfg[i].min) / span : 0.0f;

        lv_bar_set_value(u->bar[i], to_bar(f), LV_ANIM_OFF);
        lv_obj_set_style_bg_color(u->bar[i], heat_color(f), LV_PART_INDICATOR);

        if (src->present) {
            lv_snprintf(buf, sizeof(buf), "%d", (int)(v + 0.5f));
        } else {
            lv_snprintf(buf, sizeof(buf), "--");
        }
        lv_label_set_text(u->value[i], buf);
    }
}

int ui_bar_value(const ui_t *u, int idx)
{
    if (idx < 0 || idx >= UI_GAUGES) {
        return -1;
    }
    return (int)lv_bar_get_value(u->bar[idx]);
}
