#if GL_DAILY_MIX
#include "fw.h"
#include "cat.h"
#include "session.h"
int gl_mix_active(void);

/* Stock digits occupy the status strip between the time and mode icons.
 * Five-bit columns, top pixel first. Even DAILY MIX 100/100 fits in 64 px. */
static const u8 digit[10][3] = {
    {31,17,31},{18,31,16},{29,21,23},{21,21,31},{7,4,31},
    {23,21,29},{31,21,29},{1,1,31},{31,21,31},{23,21,31}
};
static unsigned number(u8 *out, unsigned n)
{
    unsigned width = 0;
    if (n >= 10) width = number(out,n/10);
    for (unsigned j=0;j<3;j++) out[width++] = digit[n%10][j];
    out[width++] = 0;
    return width;
}

void gl_mix_counter(unsigned index, unsigned total)
{
    if (!gl_mix_active()) {
        FW(0x0307bc98,void,unsigned,unsigned)(index,total);
        return;
    }
    static const u8 title[] = {
        31,17,14,0, 30,5,30,0, 17,31,17,0, 31,16,16,0, 3,28,3,0,0,
        31,2,4,2,31,0, 17,31,17,0, 27,4,27,0,0
    };
    u8 line[64];
    unsigned w = sizeof title;
    __builtin_memcpy(line,title,w);
    w += number(line+w,SESSION->list.pos+1);
    line[w++]=24; line[w++]=4; line[w++]=3; line[w++]=0;
    w += number(line+w,SESSION->list.count);
    unsigned left=(64-w)/2;
    for (unsigned x=0;x<64;x++)
        SCREEN[(40+x)*5+3] = x-left < w ? line[x-left]<<1 : 0;
}

/* Return with virtual coordinates, never the absolute All Songs row. */
unsigned gl_mix_back(unsigned window, u16 *args)
{
    if (window == 2 && args[0] == 1) {
        if (gl_mix_active()) {
            args[0] = 0;
            args[1] = 0x87;
        } else if (args[1] == 0x87) args[1] = 0x5a;
    }
    return FW(0x0306bbca,unsigned,unsigned,u16 *)(window,args);
}
#endif
