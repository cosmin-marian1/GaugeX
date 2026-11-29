#include "can_decode.h"

#include <string.h>

/* ISO-TP / OBD-II single-frame and multi-frame reassembly. */
void can_decode_init(obd_state_t *st)
{
    memset(st, 0, sizeof(*st));
}

static uint8_t supported_index(uint8_t pid)
{
    if ((pid & 0x1Fu) != 0u) {
        return 0xFFu;
    }
    uint8_t idx = (uint8_t)(pid / 0x20u);
    return (idx < OBD_SUPPORTED_SLOTS) ? idx : 0xFFu;
}

static bool parse_payload(obd_state_t *st, const uint8_t *p, uint16_t len)
{
    if (len < 2u) {
        return false;
    }
    if (p[0] != OBD_MODE_RESP) {
        return false;   /* only mode 01 positive responses are consumed */
    }
    uint8_t pid = p[1];

    uint8_t sidx = supported_index(pid);
    if (sidx != 0xFFu) {
        if (len < 6u) {
            return false;
        }
        st->supported[sidx] = ((uint32_t)p[2] << 24) | ((uint32_t)p[3] << 16) |
                              ((uint32_t)p[4] << 8) | (uint32_t)p[5];
        st->supported_seen |= (uint8_t)(1u << sidx);
        return true;
    }

    if (len < 3u) {
        return false;
    }
    uint8_t a = p[2];
    uint8_t b = (len >= 4u) ? p[3] : 0u;

    switch (pid) {
    case OBD_PID_RPM:
        st->rpm = ((float)a * 256.0f + (float)b) / 4.0f;
        st->valid_rpm = true;
        return true;
    case OBD_PID_SPEED:
        st->speed_kmh = (float)a;
        st->valid_speed = true;
        return true;
    case OBD_PID_COOLANT:
        st->coolant_c = (float)a - 40.0f;
        st->valid_coolant = true;
        return true;
    case OBD_PID_INTAKE_TEMP:
        st->intake_c = (float)a - 40.0f;
        st->valid_intake = true;
        return true;
    case OBD_PID_THROTTLE:
        st->throttle_pct = (float)a * 100.0f / 255.0f;
        st->valid_throttle = true;
        return true;
    case OBD_PID_FUEL_LEVEL:
        st->fuel_pct = (float)a * 100.0f / 255.0f;
        st->valid_fuel = true;
        return true;
    case OBD_PID_BATTERY:
        if (len < 4u) {
            return false;
        }
        st->battery_v = ((float)a * 256.0f + (float)b) / 1000.0f;
        st->valid_battery = true;
        return true;
    case OBD_PID_BARO:
        st->baro_kpa = (float)a;
        st->valid_baro = true;
        return true;
    case OBD_PID_ENGINE_LOAD:
        st->engine_load_pct = (float)a * 100.0f / 255.0f;
        st->valid_engine_load = true;
        return true;
    case OBD_PID_OIL_TEMP:
        st->oil_temp_c = (float)a - 40.0f;
        st->valid_oil_temp = true;
        return true;
    default:
        return false;
    }
}

bool can_decode_frame(obd_state_t *st, const can_frame_t *f)
{
    if (f->extended || f->id < OBD_RESP_BASE || f->id > OBD_RESP_LAST) {
        return false;
    }
    if (f->dlc == 0u || f->dlc > CAN_MAX_DATA) {
        return false;
    }

    isotp_rx_t *r = &st->rx[f->id - OBD_RESP_BASE];
    const uint8_t *d = f->data;
    uint8_t type = (uint8_t)(d[0] >> 4);

    switch (type) {
    case 0x0: {                     /* single frame */
        uint8_t n = (uint8_t)(d[0] & 0x0Fu);
        if (n == 0u || n > 7u || (uint16_t)(1u + n) > f->dlc) {
            return false;
        }
        memset(r, 0, sizeof(*r));
        return parse_payload(st, &d[1], n);
    }
    case 0x1: {                     /* first frame */
        if (f->dlc < 2u) {
            return false;
        }
        uint16_t total = (uint16_t)(((uint16_t)(d[0] & 0x0Fu) << 8) | d[1]);
        if (total <= 6u || total > sizeof(r->buf)) {
            memset(r, 0, sizeof(*r));
            return false;
        }
        memset(r, 0, sizeof(*r));
        r->total = total;
        r->next_seq = 1u;
        r->active = true;
        uint8_t n = (uint8_t)(f->dlc - 2u);
        if (n > 6u) {
            n = 6u;
        }
        memcpy(r->buf, &d[2], n);
        r->len = n;
        return false;
    }
    case 0x2: {                     /* consecutive frame */
        if (!r->active) {
            return false;
        }
        uint8_t seq = (uint8_t)(d[0] & 0x0Fu);
        if (seq != r->next_seq) {
            memset(r, 0, sizeof(*r));
            return false;
        }
        uint16_t remain = (uint16_t)(r->total - r->len);
        uint8_t n = (uint8_t)(f->dlc - 1u);
        if (n > remain) {
            n = (uint8_t)remain;
        }
        memcpy(&r->buf[r->len], &d[1], n);
        r->len = (uint16_t)(r->len + n);
        r->next_seq = (uint8_t)((seq + 1u) & 0x0Fu);
        if (r->len >= r->total) {
            r->active = false;
            return parse_payload(st, r->buf, r->total);
        }
        return false;
    }
    case 0x3:                       /* flow control: not answered in decode */
    default:
        return false;
    }
}

bool can_decode_pid_supported(const obd_state_t *st, uint8_t pid)
{
    uint8_t sidx = supported_index(pid);
    if (sidx != 0xFFu) {
        return (st->supported_seen & (uint8_t)(1u << sidx)) != 0u;
    }

    uint8_t base = (uint8_t)(pid & 0xE0u);           /* 0x00,0x20,... */
    uint8_t idx  = (uint8_t)(base / 0x20u);
    if (idx >= OBD_SUPPORTED_SLOTS) {
        return false;
    }
    if ((st->supported_seen & (uint8_t)(1u << idx)) == 0u) {
        return false;
    }
    uint8_t n = (uint8_t)(pid - base);               /* 1..31 */
    if (n == 0u || n > 31u) {
        return false;
    }
    return ((st->supported[idx] >> (32u - n)) & 1u) != 0u;
}
