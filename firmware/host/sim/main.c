/*
 * LVGL 9 + SDL2 PC simulator.
 *
 * Replays synthetic OBD-II mode-01 responses through can_decode -> gauges ->
 * ui, so the gauge layout can be developed without the board.
 *
 * Usage:
 *   ./sim [max_frames]          # 0 or omitted = run until the window closes
 *   SDL_VIDEODRIVER=dummy ./sim 200   # headless smoke test
 */
#include <SDL2/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "lvgl.h"
#include "can_decode.h"
#include "gauges.h"
#include "ui.h"

static obd_state_t g_state;

static void feed_obd(uint8_t pid, uint8_t a, uint8_t b, bool two_bytes)
{
    can_frame_t f = {0};
    f.id = 0x7E8;
    f.dlc = two_bytes ? 5u : 4u;
    f.data[0] = two_bytes ? 0x04u : 0x03u;   /* ISO-TP single frame */
    f.data[1] = 0x41u;                       /* mode 01 response */
    f.data[2] = pid;
    f.data[3] = a;
    if (two_bytes) {
        f.data[4] = b;
    }
    (void)can_decode_frame(&g_state, &f);
}

static int quit_watch(void *userdata, SDL_Event *e)
{
    (void)userdata;
    /* Exit before the LVGL SDL driver deletes a display that ui_update still
     * holds pointers into (WINDOWEVENT_CLOSE -> lv_display_delete). */
    if (e->type == SDL_QUIT ||
        (e->type == SDL_WINDOWEVENT && e->window.event == SDL_WINDOWEVENT_CLOSE)) {
        _exit(0);   /* immediate exit: skip cleanup that crashes mid-teardown */
    }
    return 1;
}

int main(int argc, char **argv)
{
    int selfclose = (argc > 1 && strcmp(argv[1], "--selfclose") == 0);
    int max_frames = (argc > 1 && !selfclose) ? atoi(argv[1]) : 0;

    lv_init();
    lv_display_t *d1 = lv_sdl_window_create(240, 240);
    lv_display_t *d2 = lv_sdl_window_create(240, 240);
    lv_display_t *d3 = lv_sdl_window_create(240, 240);
    if (d1 == NULL || d2 == NULL || d3 == NULL) {
        fprintf(stderr, "sim: cannot create SDL windows\n");
        return 1;
    }
    lv_sdl_mouse_create();
    lv_sdl_keyboard_create();
    SDL_AddEventWatch(quit_watch, NULL);
    lv_display_set_user_data(d1, (void *)(uintptr_t)0);
    lv_display_set_user_data(d2, (void *)(uintptr_t)1);
    lv_display_set_user_data(d3, (void *)(uintptr_t)2);

    can_decode_init(&g_state);
    ui_t *ui = ui_create();

    uint32_t last = SDL_GetTicks();
    uint32_t step = 0;
    int frames = 0;
    gauge_t g[GAUGE_COUNT];

    for (;;) {
        uint32_t now = SDL_GetTicks();
        if (now - last >= 50u) {
            last = now;
            step++;

            uint8_t speed = (uint8_t)((step * 3u) % 241u);
            uint16_t rpm = (uint16_t)(800u + (step * 41u) % 6200u);
            uint16_t raw = (uint16_t)(rpm * 4u);

            feed_obd(OBD_PID_SPEED, speed, 0, false);
            feed_obd(OBD_PID_RPM, (uint8_t)(raw >> 8), (uint8_t)raw, true);
            feed_obd(OBD_PID_COOLANT, 0x78u, 0, false);      /* 80 C */
            feed_obd(OBD_PID_OIL_TEMP, 0xA0u, 0, false);     /* 120 C */
            feed_obd(OBD_PID_FUEL_LEVEL, 0xB2u, 0, false);   /* ~70 % */
            feed_obd(OBD_PID_BATTERY, 0x37u, 0x14u, true);   /* 14.1 V */

            gauges_update(g, &g_state);
            ui_update(ui, g);
        }

        lv_timer_handler();
        frames++;
        if (selfclose && frames == 40) {
            SDL_Event q;
            SDL_memset(&q, 0, sizeof(q));
            q.type = SDL_QUIT;
            SDL_PushEvent(&q);
        }
        if (max_frames > 0 && frames >= max_frames) {
            return 0;
        }
        SDL_Delay(5);
    }
}
