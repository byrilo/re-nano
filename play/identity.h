/* Called only while the codec stash is idle. Build the map before loading
 * counts: their 16 KiB doubles as the All Songs -> record permutation. */
#define IDS ((u32 *)GL_STASH)
#ifndef MAP_BUF
#define MAP_BUF ((u32 *)GL_TEXT_END)
#endif
_Static_assert(MAX_SONGS * 4 <= GL_STASH_MAX, "map exceeds audio scratch");
#define MAP_MAGIC 0x3250414du
#define MAP_BYTES (512 + 4 * MAX_SONGS)

static int build_ids(unsigned n)
{
    volatile u16 *order = MIX_COUNTS;
    if (fw_read(DEV_DB, (DB_BASE + 0x52000) * 512u, n * 2, (void *)order)) return 0;
    for (unsigned i = 0; i < MAX_SONGS; ++i) IDS[i] = i < n ? 2166136261u : 0;
    for (unsigned f = 1; f <= 3; ++f) {
        u32 base = (DB_BASE + SEC_HASHES + 64 * f) * 512u;
        for (unsigned i = 0; i < n; i += 512) {
            unsigned k = n - i > 512 ? 512 : n - i;
            fw_wdt();
            if (fw_read(DEV_DB, base + i * 4, k * 4, MAP_BUF)) return 0;
            for (unsigned j = 0; j < k; ++j)
                IDS[i+j] = mix_checksum(IDS[i+j], MAP_BUF+j, 4);
        }
    }
    /* Apply the permutation by cycles, rejecting malformed indices. */
    for (unsigned i = 0; i < n; ++i) {
        if (order[i] == 0xffff) continue;
        unsigned j = i;
        u32 start = IDS[i];
        do {
            unsigned next = order[j];
            if (next >= n) return 0;
            order[j] = 0xffff;
            IDS[j] = next == i ? start : IDS[next];
            j = next;
        } while (j != i);
    }
    return 1;
}

static const char *map_name(unsigned i)
{
    if (FS_TYPE == 3) return i ? "DMIXIDB.DAT" : "DMIXIDA.DAT";
    return i ? "DMIXIDB DAT" : "DMIXIDA DAT";
}

/* One header sector and a fixed-size vector of song identities. */
static int map_header(unsigned slot)
{
    int h = mix_open("\\", map_name(slot), "R");
    if (h < 0) return MISSING;
    if (h >= NFILES) return BLOCKED;
    unsigned len = mix_size(h);
    int status = BLOCKED;
    if (len >= 512 && mix_read(MAP_BUF, 512, h) == 512 && MAP_BUF[0] == MAP_MAGIC)
        status = len == MAP_BYTES ? VALID : DAMAGED;
    fw_file_close(h);
    return status;
}

static int map_write(unsigned slot, unsigned n, u32 library)
{
    int status = map_header(slot);
    if (status == BLOCKED) return 0;
    const char *name = map_name(slot);
    int h = status == MISSING ? fw_file_create("\\", name) : mix_open("\\", name, "W");
    if ((unsigned)h >= NFILES) return 0;
    for (unsigned i = 0; i < 128; ++i) MAP_BUF[i] = 0;
    MAP_BUF[0] = MAP_MAGIC;
    MAP_BUF[1] = library;
    MAP_BUF[2] = n;
    MAP_BUF[3] = mix_checksum(2166136261u, IDS, n * 4);
    int ok = fw_file_write(MAP_BUF, 0, 512, h) == 512;
    for (unsigned i = 0; ok && i < MAX_SONGS; i += 1024) {
        fw_wdt();
        ok = fw_file_write(IDS+i, 512+i*4, 4096, h) == 4096;
    }
    fw_file_close(h);
    return ok;
}
