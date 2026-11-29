#ifndef GAUGEX_CAN_FRAME_H
#define GAUGEX_CAN_FRAME_H

#include <stdint.h>
#include <stdbool.h>

#define CAN_MAX_DATA 8

/* A single CAN data frame, HAL-free. */
typedef struct {
    uint32_t id;
    uint8_t  dlc;
    uint8_t  data[CAN_MAX_DATA];
    bool     extended;
    bool     fd;
} can_frame_t;

#endif /* GAUGEX_CAN_FRAME_H */
