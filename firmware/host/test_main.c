/* Host test for the pure decode/gauges core. No HAL, no board. */
#include <stdio.h>
#include <math.h>

#include "can_decode.h"
#include "gauges.h"

static int failures;

#define CHECK(cond)                                                       \
    do {                                                                  \
        if (!(cond)) {                                                    \
            printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond);        \
            failures++;                                                   \
        }                                                                 \
    } while (0)

static can_frame_t make_frame(uint32_t id, const uint8_t *d, uint8_t n)
{
    can_frame_t f = {0};
    f.id = id;
    f.dlc = n;
    for (uint8_t i = 0; i < n && i < CAN_MAX_DATA; i++) {
        f.data[i] = d[i];
    }
    return f;
}

static bool feed(obd_state_t *st, uint32_t id, const uint8_t *d, uint8_t n)
{
    can_frame_t f = make_frame(id, d, n);
    return can_decode_frame(st, &f);
}

static void test_single_frame(void)
{
    obd_state_t st;
    can_decode_init(&st);

    /* mode 01, PID 0x0D speed = 100 km/h */
    uint8_t speed[] = {0x03, 0x41, 0x0D, 0x64};
    CHECK(feed(&st, 0x7E8, speed, 4));
    CHECK(st.valid_speed);
    CHECK(fabsf(st.speed_kmh - 100.0f) < 0.01f);

    /* mode 01, PID 0x0C rpm: A=0x1A B=0xF8 -> 1726 */
    uint8_t rpm[] = {0x04, 0x41, 0x0C, 0x1A, 0xF8};
    CHECK(feed(&st, 0x7E8, rpm, 5));
    CHECK(st.valid_rpm);
    CHECK(fabsf(st.rpm - 1726.0f) < 0.5f);

    /* a non-mode-01 frame must be ignored */
    uint8_t other[] = {0x03, 0x62, 0x0D, 0x64};
    CHECK(!feed(&st, 0x7E8, other, 4));
}

static void test_supported_pids(void)
{
    obd_state_t st;
    can_decode_init(&st);

    /* supported PID bitmap for 0x00..0x20 = 0xBE1FA813 */
    uint8_t sup[] = {0x06, 0x41, 0x00, 0xBE, 0x1F, 0xA8, 0x13};
    CHECK(feed(&st, 0x7E8, sup, 7));
    CHECK(st.supported_seen & 0x01u);
    CHECK(can_decode_pid_supported(&st, OBD_PID_RPM));     /* bit 20 set */
    CHECK(can_decode_pid_supported(&st, OBD_PID_SPEED));   /* bit 19 set */
    CHECK(can_decode_pid_supported(&st, OBD_PID_COOLANT)); /* bit 26 set */
}

static void test_multiframe(void)
{
    obd_state_t st;
    can_decode_init(&st);

    /* ISO-TP: total 10 bytes, "0x41 0x49" + 8 data bytes (PID 0x49 unknown) */
    uint8_t ff[] = {0x10, 0x0A, 0x41, 0x49, 0x01, 0x02};
    CHECK(!feed(&st, 0x7E8, ff, 6));
    uint8_t cf[] = {0x21, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08};
    (void)feed(&st, 0x7E8, cf, 7);   /* just must not crash */
}

static void test_gauges(void)
{
    obd_state_t st;
    can_decode_init(&st);

    uint8_t speed[] = {0x03, 0x41, 0x0D, 0x50};   /* 80 km/h */
    (void)feed(&st, 0x7E8, speed, 4);

    uint8_t cool[] = {0x03, 0x41, 0x05, 0x78};    /* 120 - 40 = 80 C */
    (void)feed(&st, 0x7E8, cool, 4);

    gauge_t g[GAUGE_COUNT];
    gauges_update(g, &st);

    CHECK(g[GAUGE_SPEED].present);
    CHECK(fabsf(g[GAUGE_SPEED].value - 80.0f) < 0.01f);
    CHECK(!g[GAUGE_RPM].present);                 /* never decoded */
    CHECK(g[GAUGE_COOLANT].present);
    CHECK(fabsf(g[GAUGE_COOLANT].value - 80.0f) < 0.01f);
}

int main(void)
{
    test_single_frame();
    test_supported_pids();
    test_multiframe();
    test_gauges();

    if (failures) {
        printf("%d FAILURE(S)\n", failures);
        return 1;
    }
    printf("ALL TESTS PASS\n");
    return 0;
}
