#include "frame_ring.h"

static size_t next_idx(size_t i, size_t size)
{
    return (i + 1u) & (size - 1u);
}

void frame_ring_init(frame_ring_t *r, can_frame_t *storage, size_t size_pow2)
{
    r->buf = storage;
    r->size = size_pow2;
    r->head = 0u;
    r->tail = 0u;
}

size_t frame_ring_used(const frame_ring_t *r)
{
    return (r->head - r->tail) & (r->size - 1u);
}

bool frame_ring_push(frame_ring_t *r, const can_frame_t *f)
{
    size_t h = r->head;
    size_t nh = next_idx(h, r->size);
    if (nh == r->tail) {
        return false;   /* full */
    }
    r->buf[h] = *f;
    r->head = nh;
    return true;
}

bool frame_ring_pop(frame_ring_t *r, can_frame_t *f)
{
    size_t t = r->tail;
    if (t == r->head) {
        return false;   /* empty */
    }
    *f = r->buf[t];
    r->tail = next_idx(t, r->size);
    return true;
}
