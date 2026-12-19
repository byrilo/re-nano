/* gcc -std=c11 -O2 -Isrc tests/queue.c -o out/queue */
#include <assert.h>
#include <string.h>
#include "fw.h"

#define GL_DAILY_MIX 1
#define GL_H
#define NANO_MIX_STATS_H
static u16 counts[2048], info[128];
static u32 track[8], *current = track, ticks;
static struct session session;
#define MIX_STATE (&session)
#define MIX_COUNTS counts
#define MIX_SUBTICK 123u
#define TICKS ticks
#define FI ((volatile u8 *)info)
#define FI16(off) info[(off) / 2]
#define TRACK current

static void fw_advance(volatile u8 *fi, int direction)
{
    assert(fi == FI);
    int index = FI16(2) - 1 + direction;
    FI16(2) = 1 + (index + info[0]) % info[0];
}

int mix_restore(unsigned songs) { return songs != 0; }
#include "../play/queue.c"

int main(void)
{
    assert(gl_mix_open(0, 0x87) < 0);
    assert(gl_mix_open(MAX_SONGS + 1, 0x87) < 0);
    info[0] = MAX_SONGS;
    FI16(0xf2) = 1;
    memset(counts, 0xff, 12);
    ((u8 *)counts)[12] = 15;
    info[1] = gl_mix_open(MAX_SONGS, 0x87) + 1;
    Mix saved = session.list;
    unsigned hits = 0;
    for (unsigned i = 0; i < 50; i++) {
        assert(gl_mix_active() && info[1] == saved.ids[i] + 1);
        hits += info[1] <= 25;
        gl_mix_advance(FI, 1);
    }
    assert(hits == 25 && session.list.pos == 0);
    gl_mix_advance(FI, -1);
    assert(info[1] == saved.ids[49] + 1);
    gl_mix_advance(FI, 0);
    assert(gl_mix_open(MAX_SONGS, 0x87) == saved.ids[49]);
    ticks++;
    info[1] = gl_mix_open(MAX_SONGS, 0x8b) + 1;
    assert(memcmp(saved.ids, session.list.ids, sizeof saved.ids));
    track[7] = 1;
    u16 old = info[1];
    gl_mix_advance(FI, 1);
    assert(!session.active && info[1] == old % info[0] + 1);
}
