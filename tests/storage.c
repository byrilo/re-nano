/* Compile with gcc -Isrc tests/storage.c. Only the filesystem is mocked. */
#include <assert.h>
#include <string.h>
#include "fw.h"
#include "../mix/snapshot.h"
#undef FS_TYPE
#undef DB_BASE
#undef fw_file_create
#undef fw_file_write
#undef fw_file_close
#undef fw_read
#undef fw_wdt
#define MIX_HOST 1
#define GL_DAILY_MIX 1
#define DB_BASE 0
#define GL_STASH scratch
#define MAP_BUF mapbuf
#define GL_STASH_MAX sizeof scratch
#define MIX_COUNTS counts
#define gl_copy memcpy
#define fw_wdt() ((void)0)
static MixSnapshot files[2];
static u32 scratch[8192], mapbuf[1024], maps[2][8320], pos[4], entries[8192];
static u16 order[8192];
static void *bytes(int h) { return h < 2 ? (void *)&files[h] : (void *)maps[h-2]; }
static u32 lengths[4], writes, TICKS, FS_TYPE, busy, fail, db;
static u16 counts[8192];
#define mix_size(h) lengths[h]
#define mix_free(h) ((h) >= 2)
int gl_chain_busy(void) { return busy; }
static void stats_clear_counts(void) { memset(counts, 0, sizeof counts); }
static int fw_read(unsigned dev, unsigned addr, unsigned n, void *b)
{
    assert(dev == DEV_DB);
    unsigned start = 0x52000 * 512u;
    if (addr >= start && addr < start + sizeof order) {
        memcpy(b, (u8 *)order + addr - start, n);
    } else {
        unsigned offset = (addr - SEC_HASHES * 512u) % 32768;
        for (unsigned j = 0; j < n/4; ++j)
            ((u32 *)b)[j] = entries[offset/4+j] + db;
    }
    return 0;
}
static unsigned slot(const char *dir, const char *name)
{
    assert(!strcmp(dir, "\\"));
    assert(strlen(name) == 11 && name[7] == (FS_TYPE == 3 ? '.' : ' '));
    unsigned i = (name[4] == 'I' ? 2 : 0) + (name[6] == 'B');
    pos[i] = 0;
    return i;
}
static int mix_open(const char *dir, const char *name, const char *mode)
{
    int i = slot(dir, name);
    assert(*mode == 'R' || *mode == 'W');
    return lengths[i] ? i : -1;
}
static int fw_file_create(const char *dir, const char *name)
{
    int i = slot(dir, name);
    assert(!lengths[i]);
    return i;
}
static unsigned mix_read(void *dest, unsigned n, int h)
{
    if (pos[h]+n > lengths[h]) return 0;
    memcpy(dest, (u8 *)bytes(h)+pos[h], n);
    pos[h] += n;
    return n;
}
static unsigned fw_file_write(const void *src, unsigned off, unsigned n, int h)
{
    if (h >= 2) {
        assert(off+n <= sizeof maps[0]);
        memcpy((u8 *)bytes(h)+off, src, n);
        lengths[h] = off+n;
        return n;
    }
    assert(!off && n == sizeof files[0]);
    if (fail == 1) n = 512;
    ++writes;
    memcpy(&files[h], src, n);
    if (lengths[h] < n) lengths[h] = n;
    return fail == 2 ? 0 : n;
}
static void fw_file_close(int h) { assert(h >= 0 && h < 4); }
#include "../play/storage.c"

static void reboot(void)
{
    memset(&disk, 0, sizeof disk);
    memset(counts, 0, sizeof counts);
    memset(&scratch, 0, sizeof scratch);
    TICKS = 0;
    assert(mix_restore(8192));
}
static void restart(unsigned n)
{
    memset(&disk, 0, sizeof disk);
    memset(counts, 0, sizeof counts);
    memset(scratch, 0, sizeof scratch);
    assert(mix_restore(n));
}

static void migration(void)
{
    memset(lengths, 0, sizeof lengths);
    db = 0;
    for (unsigned i = 0; i < MAX_SONGS; ++i) order[i] = i, entries[i] = i;
    /* Load a legacy 4-bit snapshot, then save in the new format. */
    memset(&files[0], 0, sizeof files[0]);
    files[0].magic = MIX_MAGIC;
    files[0].version = 1;
    files[0].songs = 3;
    u32 library;
    assert(library_id(3, &library));
    files[0].library = library;
    files[0].counts[0] = 0x7f3;
    files[0].check = mix_check(files);
    lengths[0] = 4608;
    restart(3);
    assert(counts[0] == 3 && counts[1] == 15 && counts[2] == 7);
    mix_save();
    restart(3);
    counts[1] = 64000;
    mix_changed();
    mix_save();
    /* Scan order C,D,A,B. Display order D,B,C,A. */
    entries[0] = 2; entries[1] = 3; entries[2] = 0; entries[3] = 1;
    order[0] = 1; order[1] = 3; order[2] = 0; order[3] = 2;
    restart(4);
    assert(!counts[0] && counts[1] == 64000 && counts[2] == 7 && counts[3] == 3);
    mix_save();
    restart(4);
    assert(!counts[0] && counts[1] == 64000 && counts[2] == 7 && counts[3] == 3);
    /* Corrupt the only current map. Never commit partial counts. */
    unsigned idx = maps[0][2] == 4 ? 0 : 1;
    maps[idx][128] ^= 1;
    assert(!mix_restore(5));
    assert(!disk.ready);
    unsigned before = writes;
    mix_save();
    assert(writes == before);
    maps[idx][128] ^= 1;
    assert(!mix_restore(5));
    TICKS += 1001;
    assert(mix_restore(5));
    assert(counts[1] == 64000 && counts[3] == 3);
    /* Add a duplicate of B. Do not copy one counter into both slots. */
    entries[4] = 1;
    restart(5);
    assert(counts[1] == 64000 && !counts[4]);
    mix_save();
    restart(5);
    assert(counts[1] == 64000 && !counts[4]);
    /* Change the order without changing the library size. */
    order[0] = 0; order[2] = 1;
    restart(5);
    assert(counts[0] == 7 && counts[1] == 64000 && !counts[2]);
    mix_save();
    /* 8192 entries, crossing all read and write block boundaries. */
    for (unsigned i = 0; i < MAX_SONGS; ++i) order[i] = i, entries[i] = i;
    restart(MAX_SONGS - 1);
    for (unsigned i = 0; i < MAX_SONGS - 1; ++i) counts[i] = i + 101;
    mix_changed();
    mix_save();
    for (unsigned i = 0; i < MAX_SONGS; ++i) order[i] = MAX_SONGS - 1 - i;
    restart(MAX_SONGS);
    assert(counts[0] == 0);
    for (unsigned i = 1; i < MAX_SONGS; ++i) assert(counts[i] == MAX_SONGS - i + 100);
    mix_save();
    restart(MAX_SONGS);
    assert(!counts[0] && counts[8191] == 101);
}

int main(void)
{
    for (FS_TYPE = 2; FS_TYPE <= 3; ++FS_TYPE) {
        migration();
        memset(lengths, 0, sizeof lengths);
        for (unsigned i = 0; i < MAX_SONGS; ++i) order[i] = i, entries[i] = i;
        writes = 0;
        reboot();
        mix_save();
        assert(!writes);
        counts[0] = 1;
        counts[4095] = 0x80;
        mix_changed();
        busy = 1;
        mix_save();
        assert(!writes);
        busy = 0;
        mix_save();
        assert(writes == 1 && mix_valid(&files[0]));
        reboot();
        assert(counts[0] == 1 && counts[4095] == 0x80);
        counts[0] = 2;
        mix_changed();
        mix_save();
        reboot();
        assert(counts[0] == 2);
        fail = 1;
        counts[0] = 3;
        mix_changed();
        mix_save();
        assert(disk.dirty);
        fail = 0;
        reboot();
        assert(counts[0] == 2);
        counts[0] = 4;
        mix_changed();
        mix_save();
        reboot();
        assert(counts[0] == 4);
        files[disk.last].counts[0] ^= 1;
        reboot();
        assert(counts[0] == 2);
        fail = 2;
        counts[0] = 5;
        mix_changed();
        mix_save();
        assert(disk.dirty);
        fail = 0;
        TICKS += 1001;
        mix_save();
        counts[0] = 6;
        mix_save();
        reboot();
        assert(counts[0] == 6);
        db += MAX_SONGS;
        reboot();
        assert(!counts[0] && !counts[4095]);
        lengths[0] = lengths[1] = 20;
        files[0].magic = files[1].magic = 0;
        reboot();
        unsigned before = writes;
        mix_changed();
        mix_save();
        assert(writes == before);
    }
}
