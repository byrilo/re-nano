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
#define GL_STASH_MAX 32768
#define SESSION (&session)
#define TEMP (&scratch)
#define gl_copy memcpy
#define fw_wdt() ((void)0)
#include "../play/session.h"
static struct session session;
static MixSnapshot files[2], scratch;
static u32 pos[2], entries[8192];
static u16 order[8192];
static void *bytes(int h) { return &files[h]; }
static u32 lengths[2], writes, TICKS, FS_TYPE, busy, fail, db;
#define mix_size(h) lengths[h]
#define mix_free(h) ((h) >= 2)
int gl_chain_busy(void) { return busy; }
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
    assert(!strncmp(name, "DMIXQU", 6));
    unsigned i = name[6] == 'B';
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
    assert(!off && n == sizeof files[0]);
    if (fail == 1) n = 112;
    ++writes;
    memcpy(&files[h], src, n);
    if (lengths[h] < n) lengths[h] = n;
    return fail == 2 ? 0 : n;
}
static void fw_file_close(int h) { assert(h >= 0 && h < 4); }
#include "../play/storage.c"

int main(void)
{
    for (unsigned j = 0; j < 8192; ++j) order[j] = j;
    mix_reset();
    assert(mix_restore(1163));
    assert(session.options.total == 50 && !session.list.count);
    session.options = (MixOptions){65, 20};
    session.list.count = 65;
    for (unsigned i = 0; i < 65; ++i) session.list.ids[i] = 1000-i;
    session.list.pos = 7;
    session.dirty = 1;
    busy = 1;
    mix_save();
    assert(!writes);
    busy = 0;
    mix_save();
    assert(writes == 1 && !session.dirty && mix_valid(files));
    mix_reset();
    assert(mix_restore(1163) && session.list.pos == 7 && session.list.ids[7] == 993);
    assert(session.options.total == 65 && session.options.favorites == 20);
    session.list.pos = 8;
    session.dirty = 1;
    fail = 1;
    mix_save();
    assert(session.dirty);
    mix_reset();
    assert(mix_restore(1163) && session.list.pos == 7);
    fail = 0;
    session.list.pos = 9;
    session.dirty = 1;
    mix_save();
    mix_reset();
    assert(mix_restore(1163) && session.list.pos == 9);
    fail = 2;
    session.list.pos = 10;
    session.dirty = 1;
    mix_save();
    assert(session.dirty);
    fail = 0;
    TICKS += 1100;
    mix_save();
    session.list.pos = 11;
    mix_save();
    mix_reset();
    assert(mix_restore(1163) && session.list.pos == 11);
    files[1].list.ids[0] = 65535;
    mix_reset();
    assert(mix_restore(1163) && session.list.pos == 10);
    ++db;
    mix_reset();
    assert(mix_restore(1163) && !session.list.count && session.options.total == 65);
    FS_TYPE = 3;
    mix_reset();
    assert(mix_restore(1164) && !session.list.count);
    return 0;
}
