#include "cat.h"
#if GL_DAILY_MIX
#include "cat_art.h"

static void bitmap(int x, int y, const u8 *bits, int w, int h)
{
    for (int j = 0; j < h; j++, bits += (w+7)/8)
        for (int i = 0; i < w; i++)
            if (bits[i/8] & (128 >> (i&7))) dot(x+i,y+j);
}

void gl_cat_scene(void)
{
    static u32 last;
    static u8 levels[12], frame;
    static const u8 origins[] = {27,33,88,82};
    u32 now = TICKS;
    if (BANK || (now-last < 5 && !fw_msg_test(58))) return;
    last = now;
    fw_msg_clear(58);
    fw_msg_clear(248);
    clear_screen();
    volatile short *bands = (volatile short *)0x0300b7c4;
    for (int i = 0; i < 12; i++) {
        int v = PLAY_STATE ? 0 : bands[i];
        if (v < 0) v = -v;
        int h = 0;
        for (int a = v/96; a; a >>= 1) h += 2;
        if (levels[i] > h) h = levels[i]-1;
        levels[i] = h;
    }
    for (int side = 0; side < 2; side++) {
        const u8 *channel = levels+6*side;
        for (int i = 0; i < 7; i++) {
            int x = side ? 105+3*i : 21-3*i;
            int h = i == 6 ? (channel[4]+channel[5])/2 : channel[i];
            for (int j = 0; j <= h; j++) dot(x,16+j-h/2);
        }
    }
    const u8 *pose = motion[frame];
    bitmap(pose[1],pose[2],faces[pose[0]],35,26);
    /* Each note packs a 3-bit x offset, a sprite bit and a 4-bit y offset. */
    for (int i = 0; i < 4; i++) {
        unsigned n = pose[3+i];
        bitmap(origins[i]+(n&7),11*(i&1)+(n>>4),notes[(n>>3)&1],7,7);
    }
    if (!PLAY_STATE && ++frame == 100) frame = 0;
    flush();
}
#endif
