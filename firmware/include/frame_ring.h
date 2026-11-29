#ifndef GAUGEX_FRAME_RING_H
#define GAUGEX_FRAME_RING_H

#include <stddef.h>
#include <stdbool.h>
#include "can_frame.h"

/*
 * Single-producer / single-consumer frame ring.
 * Producer = FDCAN RX ISR, consumer = main loop. Lock-free for one writer and
 * one reader; `size` must be a power of two.
 */
typedef struct {
    can_frame_t *buf;
    size_t       size;      /* power of two */
    volatile size_t head;   /* producer writes */
    volatile size_t tail;   /* consumer writes */
} frame_ring_t;

void   frame_ring_init(frame_ring_t *r, can_frame_t *storage, size_t size_pow2);
size_t frame_ring_used(const frame_ring_t *r);
bool   frame_ring_push(frame_ring_t *r, const can_frame_t *f);
bool   frame_ring_pop(frame_ring_t *r, can_frame_t *f);

#endif /* GAUGEX_FRAME_RING_H */
