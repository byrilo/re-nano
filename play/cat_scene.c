#include "cat.h"
#if GL_DAILY_MIX
void gl_cat_scene(void)
{
    static u32 last;
    static u8 levels[12];
    static const u16 head[] = {0x7e0,0x1818,0x2004,0x4422,0x4662,0x4fe2,
        0x9ff9,0x9ff9,0x9999,0x9999,0x9ff9,0x9e79,0xdbdb,0x7e0,0x3c0};
    static const u16 note[] = {28,20,20,23,7};
    u32 now = TICKS;
    if (BANK || (now-last < 6 && !fw_msg_test(58))) return;
    last = now;
    fw_msg_clear(58);
    fw_msg_clear(248);
    clear_screen();
    volatile short *bands = (volatile short *)0x0300b7c4;
    int peak = 0;
    for (int i = 0; i < 12; i++) {
        int v = PLAY_STATE ? 0 : bands[i];
        if (v < 0) v = -v;
        int h = 0;
        for (int a = v/96; a; a >>= 1) h += 2;
        if (levels[i] > h) h = levels[i]-1;
        levels[i] = h;
        if (h > peak) peak = h;
        int x = i < 6 ? 36-i*7 : 89+(i-6)*7;
        for (int j = 0; j <= h; j++)
            for (int dx = 0; dx < 3; dx++) dot(x+dx,16+j-h/2);
    }
    int y = 11-peak/4;
    for (int i = 0; i < 15; i++) {
        u16 row = head[i];
        if (i == 8 && now%320 < 15) row = 0x9ff9;
        if (i == 12 && peak > 12) row = 0xde79;
        for (int j = 0; j < 16; j++)
            if (row & (1<<j))
                for (int dx = 0; dx < 2; dx++) dot(48+j*2+dx,y+i);
    }
    if (peak) {
        sprite(42,12-now/10%10,note,5);
        sprite(81,13-(now/10+5)%10,note,5);
    }
    flush();
}
#endif
