#pragma once
#include "gl.h"
#if GL_DAILY_MIX
#define SCREEN ((volatile u8 *)0x03007790)
#define BANK (*(volatile u8 *)0x0300c7d8)

static inline void clear_screen(void)
{
    for (unsigned x = 0; x < 128; x++)
        for (unsigned p = 0; p < 4; p++)
            SCREEN[x*5+p] = 0;
}

static inline void dot(int x, int y)
{
    if ((unsigned)x < 128 && (unsigned)y < 32)
        SCREEN[x*5+y/8] |= 1u << (y&7);
}

static inline void flush(void)
{
    FW(0x030653f8, void, int,int,int,int)(0,0,128,31);
}

static inline void sprite(int x, int y, const u16 *rows, int h)
{
    for (int i = 0; i < h; i++)
        for (unsigned bits = rows[i], j = 0; bits; bits >>= 1, j++)
            if (bits&1) dot(x+j,y+i);
}

#endif
