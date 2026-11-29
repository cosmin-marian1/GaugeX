#include "drivers/fdcan.h"

/*
 * TODO(LL): FDCAN1 on PA11/PA12 (AF9).
 *  - listen-only: S high, accept all frames into the RX FIFO
 *  - loopback (internal/external) for the bench: a lone node cannot ACK
 *  - TX kept available; listen-only is only the power-up/detection state
 * Refs: RM0440 FDCAN (test/loopback register) [VERIFY].
 */
void fdcan_init(fdcan_mode_t mode)
{
    (void)mode;
}

void fdcan_set_silent(bool silent)
{
    (void)silent;   /* TODO: PB0 high = silent */
}

bool fdcan_poll(can_frame_t *out)
{
    (void)out;
    return false;   /* TODO(LL): pop from RX FIFO */
}
