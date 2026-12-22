#include "cat.h"
#if GL_DAILY_MIX
#include "cat_art.h"

static void bitmap(int x, int y, const u8 *bits, int w, int h)
{
    for (int j = 0; j < h; j++, bits += (w+7)/8)
        for (int i = 0; i < w; i += 8) {
            unsigned mask = bits[i/8];
            while (mask) {
                unsigned bit = 31 - __builtin_clz(mask);
                int col = i + 7 - bit;
                if (col < w) dot(x+col,y+j);
                mask ^= 1u << bit;
            }
        }
}

static void line(int x, int y, int a, int b)
{
    if ((x < 0 && a < 0) || (x >= 128 && a >= 128) ||
        (y < 0 && b < 0) || (y >= 32 && b >= 32)) return;
    int dx = x < a ? a-x : x-a, dy = y < b ? y-b : b-y;
    int err = dx+dy;
    for (;;) {
        dot(x,y);
        if (x == a && y == b) return;
        int e = 2*err;
        if (e >= dy) { err += dy; x += x < a ? 1 : -1; }
        if (e <= dx) { err += dx; y += y < b ? 1 : -1; }
    }
}

/* Fixed-point sine, one turn in 64 steps. */
static int wave(unsigned t)
{
    static const u8 q[] = {0,6,12,19,24,30,36,41,45,49,53,56,59,61,63,64,64};
    unsigned i = t & 15;
    int v = q[t&16 ? 16-i : i];
    return t&32 ? -v : v;
}

static void tunnel(unsigned t, int beat)
{
    int px[8], py[8];
    for (int k = 0; k < 6; k++) {
        int d = 8*k + (t%8);
        int radius = 3 + d*d/24 + beat/4;
        int cx = 64 + wave(t+k*3)/8, cy = 16 + wave(t*2+k)/20;
        int firstx = 0, firsty = 0, lastx = 0, lasty = 0;
        for (int j = 0; j < 8; j++) {
            int phase = t/2 + j*8 + k;
            int x = cx + radius*wave(phase+16)/64;
            int y = cy + radius*wave(phase)/130;
            if (k) line(px[j],py[j],x,y);
            if (j) line(lastx,lasty,x,y);
            else { firstx = x; firsty = y; }
            lastx = px[j] = x;
            lasty = py[j] = y;
        }
        line(lastx,lasty,firstx,firsty);
    }
}

static void stars(unsigned t)
{
    for (unsigned i = 1; i < 29; i++)
        if (((i+t/4)&7) != 0) dot((i*73+i*i*2)%128,(i*i*11+i*5+3)%31);
}

static void city(unsigned t, const u8 *levels)
{
    stars(t);
    static const u16 moon[] = {12,6,6,7,143,254,124,56};
    sprite(88,1,moon,8);
    line(0,23,127,23);
    for (int i = 0; i < 16; i++) {
        int x = i*8, h = 4+(i*7)%6 + levels[i%12]/3;
        if (i==11 && h>11) h=11;
        for (int y = 23-h; y < 23; y++) {
            dot(x,y);
            dot(x+7,y);
            if ((y+i)%3==0) dot(x+2+(y*i%4),y);
        }
        line(x,23-h,x+7,23-h);
        if (i%4==1) line(x+3,22-h,x+3,20-h);
        for (int j=0; j<3; j++) {
            int a = (x + (t/2+j*3+i)%7);
            if ((t/5+i+j)%3) line(a,25+2*j,a+(i+j)%4,25+2*j);
        }
    }
}

static void orbit(unsigned t, int beat)
{
    stars(t);
    int radius = 8 + beat/6;
    for (int y=-radius; y<=radius; y++)
        for (int x=-radius; x<=radius; x++) {
            int d = x*x+y*y;
            if (d <= radius*radius && d > (radius-2)*(radius-2))
                dot(64+x,16+y);
        }
    for (int i=0; i<128; i++) {
        int phase = i*23+t*(1+i%3);
        int x = (30+i%17)*wave(phase)/64;
        int y = x/6 + (3+i%5)*wave(phase+16)/64;
        if (wave(phase+16)<0 && x*x+y*y < radius*radius) continue;
        dot(64+x,16+y);
        if (i%11==0) dot(65+x,16+y);
    }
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
        unsigned amplitude = (unsigned)v / 96;
        int h = amplitude ? 2 * (32 - __builtin_clz(amplitude)) : 0;
        if (levels[i] > h) h = levels[i]-1;
        levels[i] = h;
    }
    unsigned flags = SETTINGS[0x241], scene = flags >> 4 & 3;
    if (scene && scene <= (flags >> 6)) {
        static unsigned phase;
        int beat = (levels[0]+levels[6])/2;
        if (!PLAY_STATE) phase++;
        if (scene == 1) tunnel(phase,beat);
        if (scene == 2) city(phase,levels);
        if (scene == 3) orbit(phase,beat);
        flush();
        return;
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
