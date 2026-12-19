#include <assert.h>
#include <stdio.h>
#include "../mp3/join.h"

int main(void)
{
    JoinProbe p = {0};
    uint32_t src[8 * 1152];
    for (unsigned i = 0; i < 8 * 1152; ++i)
        src[i] = i | ((65535u - i) << 16);
    unsigned end = 5 * 1152 + 522;
    join_begin(&p, end);
    /* One glue block, four full FIFO blocks, then the mixed block. */
    join_feed(&p, src, 1152);
    assert(p.drop == 4 * 1152 + 522 - JOIN_SIDE);
    for (unsigned i = 1; i < 5; ++i) join_feed(&p, src + i * 1152, 1152);
    join_feed(&p, src + 5 * 1152, 522 + 47);
    assert(p.count == JOIN_SIDE + 47 && p.active);
    join_feed(&p, src + end + 47, 1152);
    join_feed(&p, src + end + 1199, 1152);
    assert(!p.active && p.count == 2 * JOIN_SIDE);
    for (unsigned i = 0; i < p.count; ++i)
        assert(p.stereo[i] == src[end - JOIN_SIDE + i]);
    join_begin(&p, JOIN_SIDE - 1);
    assert(!p.active && !p.count);
    puts("Join capture passed");
}
