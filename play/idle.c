#if GL_DAILY_MIX
#include "fw.h"
#include "cat.h"
#include "idle_frames.h"

/* Same activity clock as the stock timeout routine at 0x0306aa54.
 * Never reset the timer or wake a panel that has already gone dark. */
#define LAST_INPUT (*(volatile u32 *)0x0300c804)
static u8 previous[640];
static u8 shown;

int gl_idle(void)
{
    u32 elapsed = TICKS - LAST_INPUT;
    if (SETTINGS[0x248] != 0xa5 || elapsed < 500 || fw_msg_test(24) ||
        fw_msg_test(31) || fw_msg_test(23)) {
        if (shown) {
            for (unsigned i = 0; i < sizeof previous; i++) SCREEN[i] = previous[i];
            shown = 0;
            fw_msg_post(38);
            FW(0x03050444, void, unsigned)(6);
        }
        return 0;
    }
    unsigned frame = idle_tick[((elapsed - 500) / 10) % 40];
    if (shown == frame + 1) return 1;
    if (!shown)
        for (unsigned i = 0; i < sizeof previous; i++) previous[i] = SCREEN[i];
    shown = frame + 1;
    for (unsigned i = 0; i < 64; i++) {
        unsigned pair = idle_seq[idle_map[i][1]][frame/2];
        unsigned tile = idle_map[i][0] + ((pair >> ((frame & 1)*4)) & 15);
        unsigned addr = (i >> 2) * 40 + (i & 3);
        for (unsigned col = 0; col < 8; col++)
            SCREEN[addr + col*5] = idle_tile[tile][col];
    }
    flush();
    return 1;
}
#endif
