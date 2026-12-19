#include "mix.h"

static uint32_t pick(uint32_t *seed, uint32_t bound)
{
    uint32_t x = *seed;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    *seed = x;
    return (uint32_t)(((uint64_t)x * bound) >> 32);
}

/* Keep the top 25 in descending order. Sample ties at the cutoff uniformly. */
static unsigned favorites(Mix *m, const uint16_t *plays, unsigned n, uint32_t *seed)
{
    unsigned size = 0, tied = 0;
    for (unsigned i = 0; i < n; ++i) {
        unsigned score = plays[i];
        if (!score) continue;
        unsigned last = MIX_HALF - 1;
        unsigned low = size == MIX_HALF ? plays[m->ids[last]] : 0;
        if (size == MIX_HALF) {
            if (score < low) continue;
            if (score == low) {
                unsigned k = pick(seed, ++tied);
                if (k < size && plays[m->ids[last - k]] == low)
                    m->ids[last - k] = i;
                continue;
            }
            /* A higher score displaces a uniformly chosen lowest entry. */
            unsigned width = 1;
            while (width < size && plays[m->ids[last - width]] == low) ++width;
            m->ids[last - pick(seed, width)] = m->ids[last];
            --size;
        }
        unsigned j = size++;
        while (j && plays[m->ids[j - 1]] < score) {
            m->ids[j] = m->ids[j - 1];
            --j;
        }
        m->ids[j] = i;
        if (size == MIX_HALF) {
            unsigned width = 1;
            while (width < size && plays[m->ids[last - width]] == plays[m->ids[last]]) ++width;
            if (low != plays[m->ids[last]]) tied = width;
        }
    }
    return size;
}
