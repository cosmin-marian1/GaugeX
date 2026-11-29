#include "ui.h"

#include "lvgl.h"

LV_FONT_DECLARE(custom_font_28);

#ifndef UI_FONT_BIG
#define UI_FONT_BIG (&lv_font_montserrat_14)
#endif

#define UI_GAUGES   3
#define NUM_LABELS  5
#define LABEL_RADIUS 52

typedef struct {
    gauge_id_t id;
    const char *unit;
    float min;
    float max;
} gauge_cfg_t;

static const gauge_cfg_t k_cfg[UI_GAUGES] = {
    { GAUGE_RPM,      "RPM",  0.0f, 8000.0f },
    { GAUGE_OIL_TEMP, "OIL",  0.0f,  160.0f },
    { GAUGE_COOLANT,  "H2O", 40.0f,  130.0f },
};

struct tach {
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
    /* Outer tick ring (no labels; numbers are placed manually inside). */
    lv_obj_t *scale = lv_scale_create(scr);
    lv_obj_set_size(scale, 216, 216);
    lv_obj_center(scale);
    lv_scale_set_mode(scale, LV_SCALE_MODE_ROUND_INNER);
    lv_scale_set_range(scale, (int32_t)cfg->min, (int32_t)cfg->max);
    lv_scale_set_total_tick_count(scale, 21);
    lv_scale_set_major_tick_every(scale, 5);
    lv_scale_set_angle_range(scale, 270);
    lv_scale_set_rotation(scale, 135);
    lv_scale_set_label_show(scale, false);
    lv_obj_set_style_line_color(scale, lv_color_make(70, 70, 70), LV_PART_MAIN);
    lv_obj_set_style_line_width(scale, 2, LV_PART_MAIN);
    lv_obj_set_style_line_color(scale, lv_color_make(200, 200, 200), LV_PART_INDICATOR);
    lv_obj_set_style_line_width(scale, 3, LV_PART_INDICATOR);

    /* Colored fill ring, inside the ticks. */
    t->arc = lv_arc_create(scr);
    lv_obj_set_size(t->arc, 186, 186);
    lv_obj_center(t->arc);
    lv_arc_set_bg_angles(t->arc, 135, 45);
    lv_arc_set_range(t->arc, (int32_t)cfg->min, (int32_t)cfg->max);
    lv_arc_set_value(t->arc, (int32_t)cfg->min);
    lv_obj_set_style_arc_width(t->arc, 8, LV_PART_MAIN);
    lv_obj_set_style_arc_color(t->arc, lv_color_make(30, 30, 30), LV_PART_MAIN);
    lv_obj_set_style_arc_width(t->arc, 8, LV_PART_INDICATOR);
    lv_obj_set_style_arc_color(t->arc, lv_color_make(255, 255, 255), LV_PART_INDICATOR);
    lv_obj_set_style_arc_rounded(t->arc, true, LV_PART_INDICATOR);
    lv_obj_set_style_bg_opa(t->arc, 0, LV_PART_MAIN);
    lv_obj_set_style_bg_opa(t->arc, 0, LV_PART_KNOB);
    lv_obj_set_style_pad_all(t->arc, 0, LV_PART_KNOB);

    /* Fixed numbers, inside the ring. */
    for (int k = 0; k < NUM_LABELS; k++) {
        float frac = (float)k / (float)(NUM_LABELS - 1);
        float val = cfg->min + frac * (cfg->max - cfg->min);
        int angle = (135 + (int)(270.0f * frac)) % 360;
        int32_t c = lv_trigo_cos(angle);
        int32_t s = lv_trigo_sin(angle);
        int dx = (int)((LABEL_RADIUS * c) >> LV_TRIGO_SHIFT);
        int dy = (int)((LABEL_RADIUS * s) >> LV_TRIGO_SHIFT);

        lv_obj_t *lbl = lv_label_create(scr);
        char b[8];
        lv_snprintf(b, sizeof(b), "%d", (int)(val + 0.5f));
        lv_label_set_text(lbl, b);
        lv_obj_set_style_text_color(lbl, lv_color_make(150, 150, 150), 0);
        lv_obj_set_style_text_font(lbl, &lv_font_montserrat_14, 0);
        lv_obj_align(lbl, LV_ALIGN_CENTER, dx, dy);
    }

    /* Center value + unit. */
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
