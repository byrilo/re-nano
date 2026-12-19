#ifndef NANO_JOIN_H
#define NANO_JOIN_H
#include <stdint.h>

enum { JOIN_SIDE = 320 };
typedef struct {
    uint32_t drop, count, active;
    uint32_t stereo[2 * JOIN_SIDE];
} JoinProbe;

/* remaining counts old frames that have not yet left the FIFO. */
static inline void join_begin(JoinProbe *p, unsigned remaining)
{
    p->active = remaining >= JOIN_SIDE;
    p->drop = p->active ? remaining - JOIN_SIDE : 0;
    p->count = 0;
}

static inline void join_feed(JoinProbe *p, const volatile uint32_t *src, unsigned n)
{
    if (!p->active) return;
    unsigned skip = n < p->drop ? n : p->drop;
    p->drop -= skip;
    for (unsigned i = skip; i < n; ++i) {
        p->stereo[p->count++] = src[i];
        if (p->count == 2 * JOIN_SIDE) {
            p->active = 0;
            break;
        }
    }
}
#endif
