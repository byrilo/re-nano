#if GL_DAILY_MIX
#include "fw.h"
#include "gl.h"

unsigned gl_mix_count(void);
int gl_mix_item(unsigned row);
unsigned gl_mix_heart(unsigned row);
int gl_mix_choose(unsigned row);
int gl_mix_open(unsigned songs, unsigned request);

#ifndef MIX_BROWSER_TEST
#define TITLE (*(volatile u16 *)0x0300e7f4)
#define CURSOR ((volatile u16 *)0x0300ea58)
#define STOCK_NAME FW(0x0307b290, void, u16 *, u32)
#define REFILL FW(0x0307b2ae, void, void)
#endif

/* Mod23 keeps the visible row in [6] and the highlighted screen line in
 * [11]. Its level-zero All Songs index has the same order as the mix IDs. */
unsigned gl_folder_count(unsigned songs, unsigned request)
{
    if (gl_mix_open(songs, request) < 0) return 0;
    TITLE = 0x87;
    unsigned n = gl_mix_count();
    if (request == 0x8b || CURSOR[6] >= n)
        CURSOR[6] = CURSOR[11] = CURSOR[12] = 0;
    return n;
}

void gl_folder_name(u16 *text, unsigned row)
{
    int id = gl_mix_item(row);
    if (id < 0) {
        text[0] = 0;
        return;
    }
    STOCK_NAME(text, (unsigned)id);
    if (gl_mix_heart(row)) {
        unsigned n = 0;
        while (n < 125 && text[n]) ++n;
        text[n + 2] = 0;
        while (n) {
            --n;
            text[n + 2] = text[n];
        }
        text[0] = 0x2665;
        text[1] = ' ';
    }
}

unsigned gl_folder_key(unsigned key)
{
    if (key == 0x20000040) return 0x40010000; /* home */
    if (key == 0x20000004) {
        TITLE = 0x8b;
        REFILL();
        fw_msg_post(0x173);
        fw_msg_post(0x18d);
        return 0;
    }
    if (key != 0x40000040 || fw_msg_test(1)) return key;
    unsigned songs = *(volatile u16 *)(SETTINGS + 0x30);
    int id = gl_mix_item(CURSOR[6]);
    if (id < 0 || (unsigned)id >= songs || gl_mix_choose(CURSOR[6]) != id) return 0;
    /* Restore real library coordinates before stock opens the audio file. */
    SETTINGS[0x6f] = 0;
    SETTINGS[0x6d] = 0;
    fw_msg_post(0x113);
    fw_msg_post(0x114);
    CURSOR[0] = songs;
    CURSOR[6] = id;
    CURSOR[11] = CURSOR[12] = 0;
    TITLE = 0x5a;
    return key;
}
#endif
