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
    /* One-based links leave zero as the end of a bucket. */
    u16 head[512], next[500];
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

static unsigned bucket(Pair p)
{
    return ((p.dir * 2654435761u) ^ (p.index * 2246822519u)) >> 23;
}

static int match(unsigned songs, volatile u8 *flags)
{
    if (fw_read(DEV_DB, (DB_BASE + 0x52000) * 512u, songs * 2, W->order)) return 0;
    if (LIVE->count) {
        for (unsigned i = 0; i < 512; ++i) W->head[i] = 0;
        for (unsigned j = 0; j < LIVE->count; ++j) {
            unsigned h = bucket(LIVE->item[j]);
            W->next[j] = W->head[h];
            W->head[h] = j + 1;
        }
    }
    for (unsigned i = 0; i < songs; ++i) {
        if (W->order[i] >= songs) return 0;
        flags[i] = 0;
        if (!LIVE->count) continue;
        if (!(i & 31)) fw_wdt();
        if (fw_read(DEV_DB, DB_BASE * 512u + W->order[i] * 2048u, 8, &W->key)) return 0;
        for (unsigned link = W->head[bucket(W->key)]; link; link = W->next[link-1]) {
            /* Each link must point to an earlier entry. */
            if (link > 500 || W->next[link-1] >= link) return 0;
            const Pair *p = &LIVE->item[link-1];
            if (p->dir == W->key.dir && p->index == W->key.index && p->index) {
                flags[i] = 1;
                break;
            }
        }
    }
    return 1;
}

static struct {
    u32 library, stamp, songs;
} cache;

void favorites_reset(void)
{
    cache.songs = 0;
}

static u32 stamp(void)
{
    return mix_checksum(SESSION->library ^ FAV_SOURCE, LIVE->item, LIVE->count * 8);
}

int favorites_load(unsigned songs, volatile u8 *flags)
{
    if (!flags || !songs || songs > MAX_SONGS || !read_live()) {
        favorites_reset();
        return 0;
    }
    int shared = flags == MIX_FLAGS && SESSION->ready && SESSION->songs == songs;
    u32 key = stamp();
    if (shared && cache.songs == songs && cache.library == SESSION->library &&
        cache.stamp == key) return 1;
    favorites_reset();
    if (!match(songs, flags)) return 0;
    if (shared) {
        cache.library = SESSION->library;
        cache.stamp = key;
        cache.songs = songs;
    }
    return 1;
}

/* Copy only populated keys, never private settings or stale records. */
typedef struct {
    u32 magic, generation, library, songs, source, count;
    Pair item[500];
    u8 reserved[68];
    u32 check;
} Backup;
#define B ((Backup *)(GL_STASH + sizeof(Work)))
_Static_assert(sizeof(Backup) == 4096 && sizeof(Work) + sizeof(Backup) <= GL_STASH_MAX,
               "favorites backup memory");
#define FILE_MAGIC 0x31564146u

static const char *name(unsigned slot)
{
    if (FS_TYPE == 3) return slot ? "DMIXFVB.DAT" : "DMIXFVA.DAT";
    return slot ? "DMIXFVB DAT" : "DMIXFVA DAT";
}

static u32 checksum(void)
{
    return mix_checksum(2166136261u, B, offsetof(Backup, check));
}

enum { MISSING, VALID, BLOCKED };
static int read_backup(unsigned slot)
{
    int h = fav_open("\\", name(slot), "R");
    if (h < 0) return MISSING;
    if (h >= NFILES) return BLOCKED;
    int valid = fav_size(h) == sizeof *B && fav_read(B, sizeof *B, h) == sizeof *B &&
        B->magic == FILE_MAGIC && B->count && B->count <= 500 && B->check == checksum();
    fw_file_close(h);
    return valid ? VALID : BLOCKED;
}

static int latest(int status[2])
{
    status[0] = read_backup(0);
    u32 a = status[0] == VALID ? B->generation : 0;
    status[1] = read_backup(1);
    if (status[1] == VALID && (status[0] != VALID || (int32_t)(B->generation - a) > 0))
        return 1;
    /* A missing second file never touched the first buffer. */
    if (status[0] == VALID && status[1] == MISSING) return 0;
    if (status[0] == VALID) return read_backup(0) == VALID ? 0 : -2;
    return -1;
}

static int save(void)
{
    int status[2];
    int last = latest(status);
    if (last == -2) return 0;
    unsigned slot = last < 0 ? status[0] == BLOCKED : (last ^ 1);
    if (last >= 0 && B->library == SESSION->library && B->songs == SESSION->songs &&
        B->source == FAV_SOURCE && B->count == LIVE->count) {
        unsigned i = 0;
        while (i < B->count && B->item[i].dir == LIVE->item[i].dir &&
               B->item[i].index == LIVE->item[i].index) ++i;
        if (i == B->count) return 1;
    }
    if (status[slot] == BLOCKED) return 0;
    u32 next = last < 0 ? 1 : B->generation + 1;
    for (unsigned i = 0; i < sizeof *B; ++i) ((u8 *)B)[i] = 0;
    B->magic = FILE_MAGIC;
    B->generation = next;
    B->library = SESSION->library;
    B->songs = SESSION->songs;
    B->source = FAV_SOURCE;
    B->count = LIVE->count;
    for (unsigned i = 0; i < B->count; ++i) B->item[i] = LIVE->item[i];
    u32 expected = B->check = checksum();
    int h = status[slot] == VALID ? fav_open("\\", name(slot), "W") :
                                   fw_file_create("\\", name(slot));
    if ((unsigned)h >= NFILES) return 0;
    fw_wdt();
    unsigned n = fw_file_write(B, 0, sizeof *B, h);
    fw_file_close(h);
    return n == sizeof *B && read_backup(slot) == VALID && B->check == expected;
}

/* Poll only in the service thread. Never infer a restore request from a
 * valid empty list: the listener may have removed the last song. */
void favorites_service(void)
{
    static u32 due, previous;
    static unsigned seen;
    if (!FAV_COUNT || gl_chain_busy() || (int32_t)(TICKS - due) < 0) return;
    due = TICKS + 500;
    if (!mix_restore(*(volatile u16 *)(SETTINGS + 0x30)) || !read_live() || !LIVE->count) {
        favorites_reset();
        return;
    }
    u32 key = stamp();
    if (seen && key == previous) return;
    if (save()) {
        seen = 1;
        previous = key;
    }
}

#ifndef MIX_HOST
#define STOCK ((volatile Native *)0x03075674)
#define native_save FW(0x0307070e, void, void)
#define native_reload FW(0x03070736, void, void)
#endif

/* Explicit menu command only. Require an empty list in storage AND RAM.
 * Never write raw sectors. Use the same save and reload as stock Add. */
int favorites_restore(unsigned songs)
{
    if (FAV_COUNT || gl_chain_busy() || !mix_restore(songs)) return 0;
    int status[2];
    if (latest(status) < 0 || B->library != SESSION->library || B->songs != songs ||
        B->source != FAV_SOURCE || B->count > songs) return 0;
    /* Require every favorite to match a distinct live database record. */
    u8 *found = (u8 *)W->order;
    for (unsigned j = 0; j < B->count; ++j) {
        if (!B->item[j].index) return 0;
        found[j] = 0;
        for (unsigned k = 0; k < j; ++k)
            if (B->item[k].index == B->item[j].index && B->item[k].dir == B->item[j].dir)
                return 0;
    }
    unsigned left = B->count;
    for (unsigned i = 0; i < songs && left; ++i) {
        if (!(i & 31)) fw_wdt();
        if (fw_read(DEV_DB, DB_BASE * 512u + i * 2048u, 8, &W->key)) return 0;
        for (unsigned j = 0; j < B->count; ++j)
            if (!found[j] && B->item[j].index == W->key.index &&
                B->item[j].dir == W->key.dir) {
                found[j] = 1;
                --left;
                break;
            }
    }
    if (left || !read_live() || LIVE->count || FAV_COUNT || B->source != FAV_SOURCE ||
        *(volatile u16 *)(SETTINGS + 0x30) != songs || B->check != checksum()) return 0;
    for (unsigned i = 0; i < 500; ++i)
        STOCK->item[i] = i < B->count ? B->item[i] : (Pair){0, 0};
    for (unsigned i = 0; i < sizeof LIVE->tail; ++i) STOCK->tail[i] = LIVE->tail[i];
    STOCK->magic = LIVE->magic;
    STOCK->count = B->count;
    FAV_COUNT = B->count;
    favorites_reset();
    native_save();
    native_reload();
    if (!read_live() || LIVE->count != B->count) return 0;
    for (unsigned i = 0; i < B->count; ++i)
        if (LIVE->item[i].dir != B->item[i].dir || LIVE->item[i].index != B->item[i].index)
            return 0;
    return 1;
}
#endif
