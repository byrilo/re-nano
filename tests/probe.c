#include <assert.h>
#include "fw.h"
#include "../play/probe.h"
int main(void)
{
    u16 stereo[2 * PROBE_FRAMES], mono[PROBE_FRAMES + 1] = {0};
    for (unsigned i = 0; i < PROBE_FRAMES; ++i) {
        stereo[2*i] = 0x9000 + i;
        stereo[2*i+1] = 7;
    }
    probe_copy(mono, stereo);
    for (unsigned i = 0; i < PROBE_FRAMES; ++i)
        assert(mono[i] == 0x9000 + i);
    assert(!mono[PROBE_FRAMES]);
    assert(tail_address(0x01026000, 4) == 0x01026008);
    assert(!tail_address(0, 0));
    assert(!tail_address(0x01026001, 0));
    assert(!tail_address(0x01042000, 0));
    assert(!tail_address(0x01026000, 0xffffffff));
    assert(!tail_address(0x01048460, 0));
    unsigned hits = 0;
    for (unsigned i = 0; i < 959; ++i) {
        int a = probe_slot(289739, i * PROBE_FRAMES);
        int b = probe_slot(601955, i * PROBE_FRAMES);
        if (a >= 0) { assert(a == (i == 1 ? 0 : 1)); ++hits; }
        if (b >= 0) { assert(i == 1 && b == 2); ++hits; }
    }
    assert(hits == 3 && probe_slot(289739, 531072 - 1152) == 1);
    assert(probe_slot(100, 1152) < 0);
}
