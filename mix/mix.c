#include "mix.h"

static unsigned score_at(const uint16_t *plays, unsigned id)
{
    return plays[id];
}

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
        unsigned score = score_at(plays, i);
        if (!score) continue;
        unsigned last = MIX_HALF - 1;
        unsigned low = size == MIX_HALF ? score_at(plays, m->ids[last]) : 0;
        if (size == MIX_HALF) {
            if (score < low) continue;
            if (score == low) {
                unsigned k = pick(seed, ++tied);
                if (k < size && score_at(plays, m->ids[last - k]) == low)
                    m->ids[last - k] = i;
                continue;
            }
            /* A higher score displaces a uniformly chosen lowest entry. */
            unsigned width = 1;
            while (width < size && score_at(plays, m->ids[last - width]) == low) ++width;
            m->ids[last - pick(seed, width)] = m->ids[last];
            --size;
        }
        unsigned j = size++;
        while (j && score_at(plays, m->ids[j - 1]) < score) {
            m->ids[j] = m->ids[j - 1];
            --j;
        }
        m->ids[j] = i;
        if (size == MIX_HALF) {
            unsigned width = 1;
            while (width < size && score_at(plays, m->ids[last - width]) == score_at(plays, m->ids[last])) ++width;
            if (low != score_at(plays, m->ids[last])) tied = width;
        }
    }
    return size;
}

void mix_build(Mix *m, const uint16_t *plays, uint16_t n, uint32_t seed)
{
    if (!seed) seed = 0x791eca45;
    unsigned fixed = plays ? favorites(m, plays, n, &seed) : 0;
    unsigned room = MIX_SIZE - fixed, seen = 0;
    for (unsigned i = 0; i < n; ++i) {
        unsigned j = 0;
        while (j < fixed && m->ids[j] != i) ++j;
        if (j != fixed) continue;
        unsigned slot = seen < room ? seen : pick(&seed, seen + 1);
        if (slot < room) m->ids[fixed + slot] = i;
        ++seen;
    }
    m->count = n < MIX_SIZE ? n : MIX_SIZE;
    m->pos = 0;
    for (unsigned i = 0; i < m->count; ++i)
        m->heart[i] = i < fixed;
    for (unsigned i = m->count; i > 1; --i) {
        unsigned j = pick(&seed, i);
        uint16_t tmp = m->ids[i - 1];
        m->ids[i - 1] = m->ids[j];
        m->ids[j] = tmp;
        uint8_t heart = m->heart[i - 1];
        m->heart[i - 1] = m->heart[j];
        m->heart[j] = heart;
    }
}
