#include "gl.h"
#if GL_DAILY_MIX
/* Low two bits retain the legacy inverted boolean flags. Bits 2..3
 * select album order, 4..5 select a scene, 6..7 store progress. */
void gl_option_get(unsigned node, u16 *entry, u16 *state)
{
    unsigned v = SETTINGS[0x241], n;
    switch (node) {
    case 0x96: n = SETTINGS[0x248] == 0xa5; break;
    case 0x84: n = !(v & 2); break;
    case 0x86: n = !(v & 1); break;
    case 0x94: n = v >> 4 & 3; if (n > (v >> 6)) n = 0; break;
    case 0x95: n = v >> 2 & 3; break;
    default: return;
    }
    entry[6] = n;
    state[2] = 255;
}

unsigned gl_option_set(unsigned leaf, unsigned n, unsigned node)
{
    unsigned v = SETTINGS[0x241];
    switch (node) {
    case 0x96:
        SETTINGS[0x248] = n == 1 ? 0xa5 : 0;
        return 0;
    case 0x84: case 0x86: {
        unsigned mask = node == 0x84 ? 2 : 1;
        v = n ? v & ~mask : v | mask;
        break;
    }
    case 0x94:
        if (n <= (v >> 6)) v = (v & ~48u) | (n << 4);
        break;
    case 0x95:
        if (n < 4) v = (v & ~12u) | (n << 2);
        break;
    default: return leaf;
    }
    SETTINGS[0x241] = v;
    return 0;
}
#endif
