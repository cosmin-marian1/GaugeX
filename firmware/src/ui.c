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

/* One tachometer per panel: RPM, oil temperature, water (coolant) temperature. */
static const gauge_cfg_t k_cfg[UI_GAUGES] = {
    { GAUGE_RPM,      "RPM",  0.0f, 8000.0f },
    { GAUGE_OIL_TEMP, "OIL",  0.0f,  160.0f },
    { GAUGE_COOLANT,  "H2O", 40.0f,  130.0f },
};

struct tach {
    lv_obj_t *scale;
    lv_obj_t *arc;
    lv_obj_t *value;
};

struct ui {
    struct tach t[UI_GAUGES];
};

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

static void make_tach(struct tach *t, lv_obj_t *scr, const gauge_cfg_t *cfg)
{
    t->scale = lv_scale_create(scr);
    lv_obj_set_size(t->scale, 216, 216);
    lv_obj_center(t->scale);
    lv_scale_set_mode(t->scale, LV_SCALE_MODE_ROUND_INNER);
    lv_scale_set_range(t->scale, (int32_t)cfg->min, (int32_t)cfg->max);
    lv_scale_set_total_tick_count(t->scale, 21);
    lv_scale_set_major_tick_every(t->scale, 5);
    lv_scale_set_angle_range(t->scale, 270);
    lv_scale_set_rotation(t->scale, 135);
    lv_scale_set_label_show(t->scale, cfg->id == GAUGE_RPM);
    lv_obj_set_style_line_color(t->scale, lv_color_make(70, 70, 70), LV_PART_MAIN);
    lv_obj_set_style_line_width(t->scale, 2, LV_PART_MAIN);
    lv_obj_set_style_line_color(t->scale, lv_color_make(200, 200, 200), LV_PART_INDICATOR);
    lv_obj_set_style_line_width(t->scale, 3, LV_PART_INDICATOR);
    lv_obj_set_style_text_color(t->scale, lv_color_make(140, 140, 140), LV_PART_MAIN);
    lv_obj_set_style_text_font(t->scale, &lv_font_montserrat_14, LV_PART_MAIN);

    t->arc = lv_arc_create(scr);
    lv_obj_set_size(t->arc, 190, 190);
    lv_obj_center(t->arc);
    lv_arc_set_bg_angles(t->arc, 135, 45);
    lv_arc_set_range(t->arc, (int32_t)cfg->min, (int32_t)cfg->max);
    lv_arc_set_value(t->arc, (int32_t)cfg->min);
    lv_obj_set_style_arc_width(t->arc, 10, LV_PART_MAIN);
    lv_obj_set_style_arc_color(t->arc, lv_color_make(30, 30, 30), LV_PART_MAIN);
    lv_obj_set_style_arc_width(t->arc, 10, LV_PART_INDICATOR);
    lv_obj_set_style_arc_color(t->arc, lv_color_make(255, 255, 255), LV_PART_INDICATOR);
    lv_obj_set_style_arc_rounded(t->arc, true, LV_PART_INDICATOR);
    lv_obj_set_style_bg_opa(t->arc, 0, LV_PART_MAIN);
    lv_obj_set_style_bg_opa(t->arc, 0, LV_PART_KNOB);
    lv_obj_set_style_pad_all(t->arc, 0, LV_PART_KNOB);

    t->value = lv_label_create(scr);
    lv_label_set_text(t->value, "--");
    lv_obj_set_style_text_color(t->value, lv_color_make(255, 255, 255), 0);
    lv_obj_set_style_text_font(t->value, UI_FONT_BIG, 0);
    lv_obj_align(t->value, LV_ALIGN_CENTER, 0, -8);

    lv_obj_t *unit = lv_label_create(scr);
    lv_label_set_text(unit, cfg->unit);
    lv_obj_set_style_text_color(unit, lv_color_make(160, 160, 160), 0);
    lv_obj_set_style_text_font(unit, &lv_font_montserrat_14, 0);
    lv_obj_align(unit, LV_ALIGN_CENTER, 0, 24);
}

ui_t *ui_create(void)
{
    static struct ui s_ui;
    struct ui *u = &s_ui;

    lv_display_t *disp = lv_display_get_next(NULL);
    for (int i = 0; i < UI_GAUGES && disp != NULL; i++) {
        lv_obj_t *scr = lv_display_get_screen_active(disp);
        lv_obj_set_style_bg_color(scr, lv_color_make(0, 0, 0), 0);
        lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
        make_tach(&u->t[i], scr, &k_cfg[i]);
        disp = lv_display_get_next(disp);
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

        lv_arc_set_value(u->t[i].arc, (int32_t)(v + 0.5f));
        lv_obj_set_style_arc_color(u->t[i].arc, heat_color(f), LV_PART_INDICATOR);

        if (src->present) {
            lv_snprintf(buf, sizeof(buf), "%d", (int)(v + 0.5f));
        } else {
            lv_snprintf(buf, sizeof(buf), "--");
        }
        lv_label_set_text(u->t[i].value, buf);
    }
}

int ui_bar_value(const ui_t *u, int idx)
{
    if (idx < 0 || idx >= UI_GAUGES) {
        return -1;
    }
    return (int)lv_arc_get_value(u->t[idx].arc);
}
