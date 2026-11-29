#ifndef GAUGEX_DRIVERS_FDCAN_H
#define GAUGEX_DRIVERS_FDCAN_H

#include <stdbool.h>
#include "can_frame.h"

/*
 * FDCAN1 on PA11 (RX, AF9) / PA12 (TX, AF9), TCAN330G transceiver.
 * `S` = PB0: high = silent (bus monitoring), low = TX enabled.
 * Listen-only is the power-up/detection state; transmit follows detection.
 */
typedef enum {
    FDCAN_LISTEN_ONLY = 0,     /* S high, RX only */
    FDCAN_LOOPBACK_INTERNAL,   /* bench: no ACK needed */
    FDCAN_LOOPBACK_EXTERNAL,
    FDCAN_NORMAL
} fdcan_mode_t;

void fdcan_init(fdcan_mode_t mode);
void fdcan_set_silent(bool silent);
bool fdcan_poll(can_frame_t *out);   /* pop one frame from the RX FIFO */

#endif /* GAUGEX_DRIVERS_FDCAN_H */
