#ifndef NANO_MIX_CONTROL_H
#define NANO_MIX_CONTROL_H
#include "mix.h"

/* Call on release of the select key in Daily Mix. Invalidate count on rescan. */
static inline int mix_select(Mix *m, const uint16_t *plays, uint16_t n,
                             uint32_t seed, uint32_t held_ms)
{
    if (!m->count || held_ms >= 1500)
        mix_build(m, plays, n, seed);
    return m->count ? m->ids[m->pos] : -1;
}

static inline int mix_move(Mix *m, int direction)
{
    int next = m->pos + direction;
    if (next < 0 || next >= m->count) return -1;
    m->pos = next;
    return m->ids[next];
}
#endif
