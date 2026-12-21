/* gcc -std=c11 -O2 -Isrc tests/queue.c -o out/queue */
#include <assert.h>
#include <string.h>
#include "fw.h"

#define GL_DAILY_MIX 1
#define GL_H
#define MIX_HOST 1
static u8 flags[MAX_SONGS];
static u16 info[128];
static u32 track[8], *current = track, ticks;
static struct session session;
#define SESSION (&session)
#define MIX_FLAGS flags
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

static int available = 1;
void mix_save(void) {}
int favorites_load(unsigned n, volatile u8 *out) { assert(n && out == flags); return available; }
int mix_restore(unsigned songs) { return available && songs != 0; }
#include "../play/queue.c"
#define MIX_BROWSER_TEST
static u16 title, cursor[16];
static u8 settings[256];
#define CURSOR cursor
#define TITLE title
#define SETTINGS settings
static void fixture_name(u16 *text, unsigned id)
{
    text[0] = id + 1;
    for (unsigned i = 1; i < 127; ++i) text[i] = 'x';
    text[127] = 0;
}
#define STOCK_NAME fixture_name
static unsigned restores;
static int favorites_restore(unsigned n) { ++restores; return n == 1000; }
static void refill(void);
#define REFILL refill
static int fw_msg_test(unsigned id) { (void)id; return 0; }
static void fw_msg_post(unsigned id) { (void)id; }
#include "../play/folder.c"

static void refill(void)
{
    cursor[0] = gl_folder_count(1000, title, 0);
}

static void folder_test(void)
{
    *(u16 *)(settings + 0x30) = 1000;
    settings[0x6f] = 1;
    title = 0x87;
    for (unsigned i = 0; i < 25; ++i) flags[i] = 1;
    cursor[0] = gl_folder_count(1000, title, 0x0307b2ed);
    assert(cursor[6] == 2 && cursor[0] == 52 && !session.active && settings[0x6f] == 1);
    Mix old = session.list;
    for (unsigned i = 0; i < 50; ++i) {
        u16 text[129] = {0};
        text[128] = 123;
        gl_folder_name(text, i+2);
        unsigned heart = old.ids[i] < 25;
        assert((text[0] == 0x2665) == heart);
        assert(text[heart * 2] == old.ids[i] + 1);
        assert(!text[127] && text[128] == 123);
    }
    assert(cursor[11] == 1 && cursor[12] == 1);
    assert(!gl_folder_key(0x40000008) && cursor[6] == 1 && cursor[11] == 1);
    assert(!gl_folder_key(0x40000004) && cursor[6] == 2 && cursor[11] == 1);
    cursor[6] = 34;
    assert(gl_folder_key(0x20000040) == 0x40010000 && !session.active);
    ++ticks;
    assert(!gl_folder_key(0x20000004));
    assert(cursor[6] == 2 && title == 0x87 && memcmp(old.ids, session.list.ids, sizeof old.ids));
    cursor[6] = 1;
    assert(!gl_folder_key(0x40000040) && in_options && cursor[0] == 5);
    cursor[6] = RESTORE;
    gl_folder_key(0x40000040);
    assert(!restores);
    gl_folder_key(0x40000040);
    assert(restores == 1 && restore_status == 2);
    cursor[6] = TRACKS;
    assert(!gl_folder_key(0x40000040) && editing);
    gl_folder_key(0x40000004);
    assert(draft.total == 51);
    MixOptions saved = draft;
    draft.total = 14;
    gl_folder_key(0x10000004);
    gl_folder_key(0x40000004);
    assert(draft.total == 15);
    gl_folder_key(0x10000008);
    gl_folder_key(0x40000008);
    assert(draft.total == 14);
    draft = saved;
    gl_folder_key(0x40000040);
    cursor[6] = RANDOM;
    gl_folder_key(0x40000040);
    gl_folder_key(0x40000004);
    assert(draft.favorites == 24);
    gl_folder_key(0x40000040);
    cursor[6] = APPLY;
    gl_folder_key(0x40000040);
    assert(!in_options && cursor[0] == 53 && cursor[6] == 2);
    assert(session.options.total == 51 && session.options.favorites == 24);
    cursor[6] = 24;
    assert(gl_folder_key(0x40000040) == 0x40000040);
    assert(cursor[6] == session.list.ids[22] && session.active && cursor[0] == 1000);
    assert(!settings[0x6f] && title == 0x87);
    memset(&session, 0, sizeof session);
    memset(flags, 0, sizeof flags);
}

static unsigned open_and_select(unsigned songs, unsigned title)
{
    int id = gl_mix_open(songs, title);
    assert(id >= 0 && !session.active && !gl_mix_pos());
    assert(gl_mix_item(0) == id && gl_mix_choose(0) == id);
    return id + 1;
}

/* A readable, empty history is the normal first launch. */
static void first_launch(void)
{
    assert(available);
    for (unsigned seed = 0; seed < 1000; ++seed) {
        memset(&session, 0, sizeof session);
        ticks = seed;
        FI16(0) = 1000;
        FI16(0xf2) = 1;
        FI16(2) = open_and_select(1000, 0x87);
        assert(gl_mix_count() == 50);
        unsigned char seen[1001] = {0};
        unsigned first = FI16(2), rises = 0;
        for (unsigned j = 0; j < 50; ++j) {
            assert(!gl_mix_heart(j));
            unsigned id = FI16(2);
            assert(gl_mix_active() && id && id <= 1000 && !seen[id]);
            seen[id] = 1;
            gl_mix_advance(FI, 1);
            if (j < 49 && FI16(2) > id) ++rises;
        }
        assert(rises && rises < 49 && FI16(2) == first);
    }
    memset(&session, 0, sizeof session);
    ticks = 0;
}

static void fifteen_tracks(void)
{
    for (unsigned seed = 0; seed < 100; ++seed) {
        for (unsigned i = 0; i < 15; ++i) {
            memset(&session, 0, sizeof session);
            ticks = seed;
            title = 0x87;
            session.options = (MixOptions){15, 0};
            *(u16 *)(settings+0x30) = 1000;
            cursor[0] = gl_folder_count(1000, title, 0x0307b2ed);
            assert(cursor[0] == 17);
            cursor[6] = i+2;
            assert(gl_folder_key(0x40000040) == 0x40000040);
            assert(title == 0x87 && cursor[0] == 1000);
            info[0] = cursor[0];
            info[1] = cursor[6]+1;
            FI16(0xf2) = 1;
            for (unsigned k = 0; k < 30; ++k) {
                track[7] = k % 10;
                assert(gl_mix_active() && info[1] == session.list.ids[(i+k)%15]+1);
                gl_mix_advance(FI, 1);
            }
            gl_mix_advance(FI, -16);
            assert(info[1] == session.list.ids[(i+14)%15]+1);
            assert(gl_folder_count(1000, title, 0x0307b2ed) == 17);
            assert(cursor[6] == 2+(i+14)%15);
            gl_mix_advance(FI, 16);
            assert(info[1] == session.list.ids[i]+1);
        }
    }
    memset(&session, 0, sizeof session);
    track[7] = ticks = 0;
}

int main(void)
{
    fifteen_tracks();
    folder_test();
    first_launch();
    assert(gl_mix_open(0, 0x87) < 0);
    assert(gl_mix_open(MAX_SONGS + 1, 0x87) < 0);
    info[0] = MAX_SONGS;
    FI16(0xf2) = 1;
    for (unsigned j = 0; j < 25; ++j) flags[j] = 1;
    info[1] = open_and_select(MAX_SONGS, 0x87);
    Mix saved = session.list;
    for (unsigned j = 0; j < gl_mix_count(); ++j) {
        assert(gl_mix_item(j) == saved.ids[j]);
        assert(gl_mix_heart(j) == (saved.ids[j] < 25));
    }
    assert(gl_mix_item(50) == -1 && !gl_mix_heart(50));
    info[1] = gl_mix_choose(19) + 1;
    assert(info[1] == saved.ids[19] + 1 && gl_mix_active());
    assert(gl_mix_open(MAX_SONGS, 0x87) == saved.ids[19]);
    assert(gl_mix_choose(~0u) == -1 && gl_mix_active() && gl_mix_pos() == 19);
    gl_mix_advance(FI, 1);
    assert(gl_mix_pos() == 20 && info[1] == saved.ids[20] + 1);
    info[1] = gl_mix_choose(0) + 1;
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
    info[1] = open_and_select(MAX_SONGS, 0x8b);
    assert(memcmp(saved.ids, session.list.ids, sizeof saved.ids));
    available = 0;
    ticks++;
    info[1] = open_and_select(MAX_SONGS, 0x8b);
    assert(session.list.count == 50);
    saved = session.list;
    hits = 0;
    for (unsigned i = 0; i < 50; ++i) {
        assert(gl_mix_active() && info[1] == saved.ids[i] + 1);
        for (unsigned j = 0; j < i; ++j) assert(saved.ids[j] != saved.ids[i]);
        hits += info[1] <= 25;
        gl_mix_advance(FI, 1);
    }
    assert(hits < 25 && flags[0] == 1);
    assert(gl_mix_open(MAX_SONGS, 0x87) == saved.ids[0]);
    track[7] = 1;
    u16 old = info[1];
    gl_mix_advance(FI, 1);
    assert(session.active && info[1] == session.list.ids[1]+1);
    info[1] = old;
    gl_mix_advance(FI, 1);
    assert(!session.active && info[1] == old % info[0] + 1);
}
