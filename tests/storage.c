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
#define GL_STASH (&scratch)
#define GL_STASH_MAX sizeof scratch
#define MIX_COUNTS counts
#define gl_copy memcpy
#define fw_wdt() ((void)0)
static MixSnapshot files[2], scratch;
static u32 lengths[2], writes, TICKS, FS_TYPE, busy, fail, db;
static u16 counts[8192];
#define mix_size(h) lengths[h]
#define mix_free(h) ((h) >= 2)
int gl_chain_busy(void) { return busy; }
static void stats_clear_mix(void) { memset(counts, 0, sizeof counts); }
static int fw_read(unsigned dev, unsigned addr, unsigned n, void *b)
{
    assert(dev == DEV_DB && n <= 4096);
    memset(b, db + (addr >> 9), n);
    return 0;
}
static unsigned slot(const char *dir, const char *name)
{
    assert(!strcmp(dir, "\\"));
    assert(strlen(name) == 11 && name[7] == (FS_TYPE == 3 ? '.' : ' '));
    return name[6] == 'B';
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
    assert(n == lengths[h]);
    memcpy(dest, &files[h], n);
    return n;
}
static unsigned fw_file_write(const void *src, unsigned off, unsigned n, int h)
{
    assert(!off && n == sizeof scratch);
    if (fail == 1) n = 512;
    ++writes;
    memcpy(&files[h], src, n);
    if (lengths[h] < n) lengths[h] = n;
    return fail == 2 ? 0 : n;
}
static void fw_file_close(int h) { assert(h == 0 || h == 1); }
#include "../play/storage.c"

static void reboot(void)
{
    memset(&disk, 0, sizeof disk);
    memset(counts, 0, sizeof counts);
    memset(&scratch, 0, sizeof scratch);
    TICKS = 0;
    assert(mix_restore(8192));
}
int main(void)
{
    for (FS_TYPE = 2; FS_TYPE <= 3; ++FS_TYPE) {
        lengths[0] = lengths[1] = writes = 0;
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
        ++db;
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
