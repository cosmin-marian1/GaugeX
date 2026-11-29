#ifndef GAUGEX_CAN_DECODE_H
#define GAUGEX_CAN_DECODE_H

#include <stdint.h>
#include <stdbool.h>
#include "can_frame.h"

/*
 * OBD-II / ISO 15765-4 (11-bit, 500/250 kbit/s) response decoder.
 *
 * Hard rule (AGENTS.md): only mode 01 read responses are consumed; the decoder
 * never builds or transmits frames.
 */

#define OBD_REQ_FUNC     0x7DFu   /* functional request id (TX side, informational) */
#define OBD_RESP_BASE    0x7E8u   /* first ECU response id */
#define OBD_RESP_LAST    0x7EFu   /* last ECU response id  */

#define OBD_MODE_CURRENT 0x01u    /* mode 01: show current data */
#define OBD_MODE_RESP    0x41u    /* mode 01 positive response */

/* PIDs we decode (a subset; the UI only shows what the car reports). */
enum {
    OBD_PID_SUPPORTED_00 = 0x00,
    OBD_PID_ENGINE_LOAD  = 0x04,
    OBD_PID_COOLANT      = 0x05,
    OBD_PID_FUEL_PRESS   = 0x0A,
    OBD_PID_RPM          = 0x0C,
    OBD_PID_SPEED        = 0x0D,
    OBD_PID_INTAKE_TEMP  = 0x0F,
    OBD_PID_THROTTLE     = 0x11,
    OBD_PID_FUEL_LEVEL   = 0x2F,
    OBD_PID_BARO         = 0x33,
    OBD_PID_BATTERY      = 0x42,
    OBD_PID_OIL_TEMP     = 0x5C,
};

#define OBD_SUPPORTED_SLOTS 7     /* 0x00,0x20,0x40,0x60,0x80,0xA0,0xC0 */

typedef struct {
    uint8_t  buf[64];
    uint16_t len;
    uint16_t total;
    uint8_t  next_seq;
    bool     active;
} isotp_rx_t;

typedef struct {
    /* decoded values + validity */
    float rpm;
    float speed_kmh;
    float coolant_c;
    float intake_c;
    float throttle_pct;
    float fuel_pct;
    float battery_v;
    float baro_kpa;
    float engine_load_pct;
    float oil_temp_c;
    bool  valid_rpm;
    bool  valid_speed;
    bool  valid_coolant;
    bool  valid_intake;
    bool  valid_throttle;
    bool  valid_fuel;
    bool  valid_battery;
    bool  valid_baro;
    bool  valid_engine_load;
    bool  valid_oil_temp;

    /* supported-PID bitmaps, index = pid / 0x20 (0..6) */
    uint32_t supported[OBD_SUPPORTED_SLOTS];
    uint8_t  supported_seen;  /* bit i set once supported[i] was received */

    /* ISO-TP reassembly state, one slot per response id 0x7E8..0x7EF */
    isotp_rx_t rx[8];
} obd_state_t;

void can_decode_init(obd_state_t *st);

/* Feed one CAN frame. Returns true when a new value or bitmap was decoded. */
bool can_decode_frame(obd_state_t *st, const can_frame_t *f);

/* True if the car advertised the given PID in a received supported-bitmap. */
bool can_decode_pid_supported(const obd_state_t *st, uint8_t pid);

#endif /* GAUGEX_CAN_DECODE_H */
