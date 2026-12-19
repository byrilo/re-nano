#include <assert.h>
#include "../mix/mix.h"

int main(void)
{
    static uint8_t flags[8192];
    Mix m;
    for (unsigned s = 0; s < 1200; ++s) {
        unsigned n = s < 120 ? s : 8192;
        unsigned quota = s % 101;
        unsigned total = s % 2 ? 100 : 50;
        unsigned favorites = s % 4 == 0 ? 0 : s % 4 == 1 ? n : s % 64;
        if (favorites > n) favorites = n;
        for (unsigned j = 0; j < n; ++j) flags[j] = j < favorites;
        mix_build(&m, flags, n, s, (MixOptions){total, quota});
        assert(m.count == (n < total ? n : total) && !m.pos);
        unsigned hits = 0;
        uint8_t used[8192] = {0};
        for (unsigned i = 0; i < m.count; ++i) {
            unsigned id = m.ids[i];
            assert(id < n && !used[id]++ && m.heart[i] == flags[id]);
            hits += m.heart[i];
        }
        assert(hits <= favorites && m.count - hits <= n - favorites);
        assert(hits == quota || (hits < quota && (hits == favorites || hits == m.count)) ||
               (hits > quota && m.count - hits == n - favorites));
    }
}
