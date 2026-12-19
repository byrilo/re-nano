#include <assert.h>
#include <string.h>
#include "../mix/control.h"

static uint16_t plays[8192];
int main(void)
{
    Mix m = {0};
    assert(mix_select(&m, plays, 0, 0, 0) == -1);
    for (unsigned n = 1; n <= 8192; n += n < 128 ? 1 : 64) {
        for (unsigned i = 0; i < n; ++i) plays[i] = (i * 13 + n) % 17;
        mix_build(&m, plays, n, n);
        assert(m.count == (n < 50 ? n : 50));
        unsigned char used[8192] = {0};
        for (unsigned i = 0; i < m.count; ++i) {
            assert(m.ids[i] < n && !used[m.ids[i]]);
            used[m.ids[i]] = 1;
        }
        for (unsigned i = 0; i < n; ++i) if (!used[i]) {
            unsigned better = 0;
            for (unsigned j = 0; j < m.count; ++j) better += plays[m.ids[j]] >= plays[i];
            assert(better >= 25);
        }
    }
    for (unsigned i = 0; i < 8192; ++i) plays[i] = i < 25 ? 100 : 0;
    for (unsigned s = 0; s < 1000; ++s) {
        mix_build(&m, plays, 8192, s);
        unsigned hits = 0, first = 0;
        for (int j = 0; j < 50; ++j) {
            hits += m.ids[j] < 25;
            if (j == 24) first = hits;
        }
        assert(hits == 25 && first && first < 25);
    }
    assert(mix_move(&m, -1) == -1);
    int id = mix_move(&m, 1);
    Mix old = m;
    assert(mix_select(&m, plays, 8192, 123, 1499) == id);
    assert(!memcmp(&old, &m, sizeof m));
    mix_select(&m, plays, 8192, 123, 1500);
    assert(!m.pos && memcmp(old.ids, m.ids, sizeof m.ids));
    plays[3] = 65535;
    mix_played(plays, 3);
    assert(plays[3] == 65535);
    memset(plays, 0, sizeof plays);
    mix_build(&m, plays, 100, 1);
    assert(m.count == 50);
}
