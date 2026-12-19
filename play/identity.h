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
    for (unsigned i = 0; i < n; ++i) if (order[i] >= n) return 0;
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

/* Stream the previous map and counters side by side. A new copy of a song
 * must not inherit the same counter twice. Match identical tags in order. */
static int map_read(unsigned slot, unsigned n, u32 library, int restore)
{
    int h = mix_open("\\", map_name(slot), "R");
    if ((unsigned)h >= NFILES) return 0;
    int data = -1, ok = 0;
    u32 hash = 2166136261u;
    if (mix_size(h) != MAP_BYTES || mix_read(MAP_BUF, 512, h) != 512 ||
        MAP_BUF[0] != MAP_MAGIC || MAP_BUF[1] != library || MAP_BUF[2] != n) goto done;
    u32 expected = MAP_BUF[3];
    u16 *old = (u16 *)(MAP_BUF + 256);
    u8 *used = (u8 *)(MAP_BUF + 512);
    if (restore) {
        data = mix_open("\\", filename(disk.last), "R");
        if ((unsigned)data >= NFILES || mix_read(MAP_BUF, 512, data) != 512 ||
            MAP_BUF[5] != disk.saved_check) goto done;
        for (unsigned j = 0; j < MAX_SONGS / 8; ++j) used[j] = 0;
    }
    /* All Songs is sorted. After an insertion the next match will usually
     * be adjacent, even when the underlying scan order changed entirely. */
    unsigned cursor = 0;
    for (unsigned i = 0; i < n; i += 256) {
        unsigned k = n - i > 256 ? 256 : n - i;
        fw_wdt();
        if (mix_read(MAP_BUF, 1024, h) != 1024) goto done;
        hash = mix_checksum(hash, MAP_BUF, k * 4);
        if (!restore) continue;
        if (mix_read(old, 512, data) != 512) goto done;
        for (unsigned j = 0; j < k; ++j) {
            if (!old[j]) continue;
            unsigned p = cursor;
            for (unsigned tries = 0; tries < disk.songs; ++tries) {
                if (p == disk.songs) p = 0;
                unsigned bit = 1u << (p & 7);
                if (IDS[p] == MAP_BUF[j] && !(used[p >> 3] & bit)) {
                    MIX_COUNTS[p] = old[j];
                    used[p >> 3] |= bit;
                    cursor = p + 1;
                    break;
                }
                ++p;
            }
        }
    }
    ok = hash == expected;
done:
    if ((unsigned)data < NFILES) fw_file_close(data);
    fw_file_close(h);
    return ok;
}

static int ensure_map(unsigned prior, u32 prior_id, unsigned version)
{
    if (!build_ids(disk.songs)) return 0;
    stats_clear_counts();
    int current = -1, previous = -1;
    for (unsigned i = 0; i < 2; ++i) {
        if (map_header(i) != VALID) continue;
        if (MAP_BUF[1] == prior_id && MAP_BUF[2] == prior) previous = i;
        if (MAP_BUF[1] == disk.library && MAP_BUF[2] == disk.songs &&
            MAP_BUF[3] == mix_checksum(2166136261u, IDS, disk.songs * 4) &&
            map_read(i, disk.songs, disk.library, 0)) current = i;
    }
    int changed = prior && (prior_id != disk.library || prior != disk.songs);
    if (changed && version == 2) {
        if (previous < 0 || !map_read(previous, prior, prior_id, 1)) {
            stats_clear_counts();
            return 0;
        }
    }
    if (current < 0) {
        unsigned slot = previous == 0 ? 1 : 0;
        if (previous < 0 && map_header(slot) == BLOCKED) slot = 1;
        if (!map_write(slot, disk.songs, disk.library) ||
            !map_read(slot, disk.songs, disk.library, 0)) return 0;
    }
    if (changed) disk.dirty = 1;
    return 1;
}
