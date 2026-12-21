#include <string.h>
#include <assert.h>
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
#define MIX_HOST 1
#define GL_DAILY_MIX 1
#define MAX_SONGS 8192
#define NFILES 8
#define DB_BASE 0
#define DEV_DB 1
#define FS_TYPE 3
#define GL_STASH_MAX 32768
static u32 scratch[8192], source[1024], loaded[1024], card[2][1024], nbytes[2];
static u32 TICKS, calls, busy, saves;
static u16 FAV_COUNT;
static u8 SETTINGS[64], FAV_SOURCE = 2;
static struct { u32 songs, library, ready; } session = {3, 123, 1};
static u8 shared_flags[3];
#define MIX_FLAGS shared_flags
#define SESSION (&session)
#define GL_STASH ((uintptr_t)scratch)
#define STOCK ((Native *)loaded)
#define fav_size(h) nbytes[h]
#define fw_wdt() ((void)0)
#define fav_lock(i) ((void)0)
#define fav_unlock(i) ((void)0)
#define fw_file_close(i) ((void)0)
int gl_chain_busy(void) { return busy; }
static int mix_restore(unsigned n) { return n == session.songs; }
static void native_save(void) { ++saves; memcpy(source, loaded, 4096); }
static void native_reload(void) { memcpy(loaded, source, 4096); }
static void read_native(unsigned i, void *p, unsigned n)
{
    assert(i == 2 && n == 4096);
    memcpy(p, source, n);
}
static int fav_open(const char *dir, const char *name, const char *mode)
{
    (void)dir; (void)mode;
    int slot = name[6] == 'B';
    return nbytes[slot] ? slot : -1;
}
static int fw_file_create(const char *dir, const char *name)
{
    (void)dir;
    return name[6] == 'B';
}
static unsigned fav_read(void *p, unsigned n, int h) { memcpy(p, card[h], n); return n; }
static unsigned fw_file_write(const void *p, unsigned off, unsigned n, int h)
{
    assert(!off);
    memcpy(card[h], p, n);
    return nbytes[h] = n;
}
static u32 pairs[3][2] = {{1, 16}, {2, 8}, {1, 8}};
static int fw_read(unsigned dev, unsigned addr, unsigned n, void *p)
{
    assert(dev == 1);
    ++calls;
    if (n == 2*MAX_SONGS) {
        for (unsigned i=0; i<MAX_SONGS; ++i) ((u16 *)p)[i] = MAX_SONGS-1-i;
        return 0;
    }
    if (session.songs == MAX_SONGS) {
        unsigned id = addr / 2048;
        assert(n == 8 && id < MAX_SONGS);
        ((u32 *)p)[0] = id / 32;
        ((u32 *)p)[1] = 1 + id % 32;
        return 0;
    }
    if (addr == 0x52000 * 512u) {
        u16 order[] = {2, 0, 1};
        assert(n == sizeof order);
        memcpy(p, order, n);
    } else {
        assert(!(addr % 2048) && n == 8 && addr / 2048 < 3);
        memcpy(p, pairs[addr / 2048], 8);
    }
    return 0;
}
#include "../play/favorites.c"

int main(void)
{
    u8 *flags = shared_flags;
    SETTINGS[0x30] = 3;
    Native *src = (Native *)source;
    src->magic = 0x55aa55aa;
    src->count = FAV_COUNT = 1;
    src->item[0] = (Pair){1, 8};

    busy = 1;
    assert(!favorites_load(3, flags) && !calls);
    busy = 0;
    assert(favorites_load(3, flags) && flags[0] && !flags[1] && !flags[2]);
    unsigned n = calls;
    assert(favorites_load(3, flags) && calls == n);
    favorites_reset();
    assert(favorites_load(3, flags) && calls > n);
    n = calls;
    session.ready = 0;
    assert(favorites_load(3, flags) && calls > n);
    session.ready = 1;
    n = calls;
    assert(favorites_load(3, flags) && calls > n);
    n = calls;
    session.library++;
    assert(favorites_load(3, flags) && calls > n);
    session.library--;
    n = calls;
    assert(favorites_load(3, flags) && calls > n);
    busy = 1;
    assert(!favorites_load(3, flags));
    busy = 0;
    n = calls;
    assert(favorites_load(3, flags) && calls > n);
    favorites_service();
    assert(nbytes[0] == 4096 && !nbytes[1]);
    src->item[1] = (Pair){1, 16};
    src->count = FAV_COUNT = 2;
    TICKS = 1000;
    favorites_service();
    assert(nbytes[1] == 4096);
    assert(!favorites_restore(3) && !saves);
    src->count = FAV_COUNT = 0;
    TICKS += 1000;
    favorites_service();
    assert(!saves && favorites_load(3, flags) && !flags[0] && !flags[1] && !flags[2]);
    session.library++;
    assert(!favorites_restore(3) && !saves);
    session.library--;
    pairs[0][0]++;
    assert(!favorites_restore(3) && !saves);
    pairs[0][0]--;
    assert(favorites_restore(3) && saves == 1 && src->count == 2);
    src->count = FAV_COUNT = 0;
    card[1][22] ^= 1;
    assert(favorites_restore(3) && saves == 2 && src->count == 1);
    src->count = FAV_COUNT = 0;
    card[0][22] ^= 1;
    assert(!favorites_restore(3) && saves == 2);

    /* Full card, reversed display order, 500 favorites sharing buckets. */
    static u8 all[MAX_SONGS];
    session.songs = MAX_SONGS;
    src->count = FAV_COUNT = 500;
    for (unsigned i=0; i<500; ++i) {
        unsigned id = i*16;
        src->item[i] = (Pair){id/32, 1 + id%32};
    }
    assert(favorites_load(MAX_SONGS,all));
    for (unsigned i=0; i<MAX_SONGS; ++i) {
        unsigned id = MAX_SONGS-1-i;
        assert(all[i] == (id < 8000 && id%16 == 0));
    }
}
