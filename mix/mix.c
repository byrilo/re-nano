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

/* Two disjoint reservoirs. Adjust the quotas before sampling so even
 * an empty Favorites list or a tiny library can fill the requested mix. */
void mix_build(Mix *m, const volatile uint8_t *flags, unsigned songs,
               uint32_t seed, MixOptions options)
{
    if (!seed) seed = 0x791eca45;
    unsigned n = options.total > MIX_SIZE ? MIX_SIZE : options.total;
    if (n > songs) n = songs;
    unsigned available = 0;
    if (flags)
        for (unsigned i = 0; i < songs; ++i) available += !!flags[i];
    unsigned f = options.favorites < n ? options.favorites : n;
    if (f > available) f = available;
    if (n - f > songs - available) f = n - (songs - available);
    unsigned seen[2] = {0, 0};
    for (unsigned i = 0; i < songs; ++i) {
        unsigned fav = flags && flags[i];
        unsigned capacity = fav ? f : n - f;
        if (!capacity) continue;
        unsigned k = seen[fav]++;
        if (k >= capacity) k = pick(&seed, k + 1);
        if (k < capacity) {
            unsigned row = fav ? k : f + k;
            m->ids[row] = i;
            m->heart[row] = fav;
        }
    }
    m->count = n;
    m->pos = 0;
    for (unsigned i = n; i > 1; --i) {
        unsigned j = pick(&seed, i);
        uint16_t id = m->ids[j];
        uint8_t heart = m->heart[j];
        m->ids[j] = m->ids[i-1];
        m->heart[j] = m->heart[i-1];
        m->ids[i-1] = id;
        m->heart[i-1] = heart;
    }
}
