#if GL_DAILY_MIX
#ifndef MIX_HOST
#include "favorites.h"
#include "gl.h"
#include "session.h"
#define FAV_COUNT (*(volatile u16 *)(SETTINGS + 0x38))
#define FAV_SOURCE (SETTINGS[14])
#define read_native FW(0x0307150a, void, u32, void *, u32)
#define fav_lock FW(0x0306b844, void, u32)
#define fav_unlock FW(0x0306b890, void, u32)
#define fav_open FW(0x0305c1c2, int, const char *, const char *, const char *)
#define fav_read FW(FREAD_ADDR, u32, void *, u32, u32)
#define fav_size(h) (((struct file *)(FILES + FILE_SIZE * (h)))->size)
#endif
#include "../mix/snapshot.h"
int gl_chain_busy(void);

/* Stock 3.0.0: mod00 0x03070736 loads block 2/3. 0x0306a144 compares
 * directory and one-based index. 0x030707e8 reads both at song offset 0.
 * The generic browser's 0x50000 sort table is bypassed for Favorites. */
typedef struct { u32 dir, index; } Pair;
typedef struct {
    Pair item[500];
    u32 count, magic;
    u8 tail[88];
} Native;
typedef struct {
    Native native;
    u16 order[MAX_SONGS];
    Pair key;
} Work;
_Static_assert(sizeof(Native) == 4096 && sizeof(Work) <= GL_STASH_MAX, "favorites memory");
#define W ((Work *)GL_STASH)
#define LIVE (&W->native)

static int read_live(void)
{
    if (gl_chain_busy()) return 0;
    LIVE->magic = 0;
    fav_lock(30);
    read_native(FAV_SOURCE == 2 ? 2 : 3, LIVE, 4096);
    fav_unlock(30);
    return LIVE->magic == 0x55aa55aa && LIVE->count <= 500 && LIVE->count == FAV_COUNT;
}

static int match(unsigned songs, volatile u8 *flags)
{
    if (fw_read(DEV_DB, (DB_BASE + 0x52000) * 512u, songs * 2, W->order)) return 0;
    for (unsigned i = 0; i < songs; ++i) {
        if (W->order[i] >= songs) return 0;
        flags[i] = 0;
        if (!LIVE->count) continue;
        if (!(i & 31)) fw_wdt();
        if (fw_read(DEV_DB, DB_BASE * 512u + W->order[i] * 2048u, 8, &W->key)) return 0;
        for (unsigned j = 0; j < LIVE->count; ++j) {
            const Pair *p = LIVE->item + j;
            if (p->dir == W->key.dir && p->index == W->key.index && p->index) {
                flags[i] = 1;
                break;
            }
        }
    }
    return 1;
}

int favorites_load(unsigned songs, volatile u8 *flags)
{
    return flags && songs && songs <= MAX_SONGS && read_live() && match(songs, flags);
}
#endif
