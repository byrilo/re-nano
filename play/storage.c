#if GL_DAILY_MIX
#ifndef MIX_HOST
#include "fw.h"
#include "gl.h"
#include "stats.h"
/* FiiO 3.0.0: path/name/mode open, distinct from the by-index audio open. */
#define mix_open FW(0x0305c1c2, int, const char *, const char *, const char *)
#define mix_read FW(FREAD_ADDR, u32, void *, u32, u32)
#define mix_size(h) (((struct file *)(FILES + FILE_SIZE * (h)))->size)
#define mix_free(h) (!((struct file *)(FILES + FILE_SIZE * (h)))->open)
#endif
#include "../mix/snapshot.h"
int gl_chain_busy(void);

#define TEMP ((MixSnapshot *)GL_STASH)
_Static_assert(sizeof(MixSnapshot) <= GL_STASH_MAX, "snapshot exceeds audio scratch");

static const char *filename(unsigned i)
{
    if (FS_TYPE == 3) return i ? "DMIXSTB.DAT" : "DMIXSTA.DAT";
    return i ? "DMIXSTB DAT" : "DMIXSTA DAT";
}

/* Missing, owned but damaged, valid, or unavailable/foreign. Never delete
 * a file or open an unrecognised format in write mode. */
enum { MISSING, DAMAGED, VALID, BLOCKED };

static int read_slot(unsigned i)
{
    int h = mix_open("\\", filename(i), "R");
    if (h < 0) return MISSING;
    if (h >= NFILES) return BLOCKED;
    unsigned size = mix_size(h);
    int status = BLOCKED;
    if (size <= sizeof *TEMP && size >= 8 && mix_read(TEMP, size, h) == size &&
        TEMP->magic == MIX_MAGIC && (TEMP->version == 1 || TEMP->version == 2))
        status = size == (TEMP->version == 1 ? 4608 : sizeof *TEMP) && mix_valid(TEMP) ? VALID : DAMAGED;
    fw_file_close(h);
    return status;
}

static int write_slot(unsigned i, int existing)
{
    const char *name = filename(i);
    int h = existing ? mix_open("\\", name, "W") : fw_file_create("\\", name);
    if ((unsigned)h >= NFILES) return 0;
    fw_wdt();
    unsigned n = fw_file_write(TEMP, 0, sizeof *TEMP, h);
    fw_file_close(h);
    return n == sizeof *TEMP;
}

/* Read the same All Songs permutation as mod40, followed by the title,
 * artist and album columns written by the Nanite library scanner. */
static int library_id(unsigned songs, u32 *out)
{
    static const u32 columns[] = {0x52000, SEC_HASHES + 64, SEC_HASHES + 128, SEC_HASHES + 192};
    u32 h = 2166136261u;
    for (unsigned i = 0; i < 4; ++i) {
        u32 n = songs * (i ? 4 : 2);
        u32 addr = (DB_BASE + columns[i]) * 512u;
        while (n) {
            unsigned k = n > 4096 ? 4096 : n;
            fw_wdt();
            if (fw_read(DEV_DB, addr, k, TEMP)) return 0;
            h = mix_checksum(h, TEMP, k);
            addr += k;
            n -= k;
        }
    }
    *out = h;
    return 1;
}

static struct {
    u32 generation, library, songs, retry;
    unsigned ready, dirty, last, have, retrying, pending;
    u32 saved_check, pending_check;
} disk;

#include "identity.h"

static int idle(void)
{
    if (gl_chain_busy()) return 0;
    for (int h = 0; h < NFILES; ++h)
        if (mix_free(h)) return 1;
    return 0;
}

int mix_restore(unsigned songs)
{
    if (!songs || songs > MAX_SONGS) return 0;
    if (disk.ready && songs == disk.songs) return 1;
    if (!idle() || (disk.retrying && (int32_t)(TICKS - disk.retry) < 0)) return 0;
    /* A failed rebuild must never expose the temporary permutation as counts.
     * Avoid retrying a failed SD read on every pass of the audio service. */
    disk.ready = 0;
    disk.retry = TICKS + 1000;
    disk.retrying = 1;
    if (!library_id(songs, &disk.library)) return 0;
    disk.have = disk.dirty = disk.generation = disk.last = 0;
    disk.songs = songs;
    disk.pending = 0;
    unsigned prior = 0, version = 0;
    u32 prior_id = 0;
    for (unsigned i = 0; i < 2; ++i) {
        if (read_slot(i) != VALID) continue;
        if (disk.have && (int32_t)(TEMP->generation - disk.generation) <= 0) continue;
        disk.have = 1;
        disk.generation = TEMP->generation;
        disk.saved_check = TEMP->check;
        disk.last = i;
        prior = TEMP->songs;
        prior_id = TEMP->library;
        version = TEMP->version;
    }
    if (!ensure_map(prior, prior_id, version)) return 0;
    if (prior == songs && prior_id == disk.library) {
        if (read_slot(disk.last) != VALID || TEMP->check != disk.saved_check) return 0;
        if (TEMP->version == 1) {
            const u8 *old = (const u8 *)TEMP->counts;
            for (unsigned j = 0; j < songs; ++j)
                MIX_COUNTS[j] = (old[j / 2] >> (4 * (j & 1))) & 15;
            disk.dirty = 1;
        } else gl_copy(MIX_COUNTS, TEMP->counts, sizeof TEMP->counts);
    }
    disk.retrying = 0;
    disk.ready = 1;
    return 1;
}

void mix_changed(void) { disk.dirty = 1; }

void mix_save(void)
{
    if (!disk.dirty || !disk.ready || (disk.retrying && (int32_t)(TICKS - disk.retry) < 0)
        || !idle()) return;
    disk.retry = TICKS + 1000;
    disk.retrying = 1;
    unsigned i = disk.have ? disk.last ^ 1 : 0;
    int status = read_slot(i);
    if (!disk.have && status == BLOCKED) status = read_slot(++i);
    /* The write may have succeeded even if its verification read failed. */
    if (status == VALID && disk.pending && TEMP->generation == disk.generation + 1 &&
        TEMP->check == disk.pending_check) {
        disk.saved_check = TEMP->check;
        disk.last = i;
        disk.have = 1;
        disk.pending = 0;
        disk.generation++;
        disk.retrying = 0;
        return;
    }
    if (status == BLOCKED || (status == VALID && (!disk.have ||
        (int32_t)(TEMP->generation - disk.generation) > 0))) return;
    if (disk.have && (read_slot(disk.last) != VALID ||
        TEMP->generation != disk.generation || TEMP->check != disk.saved_check)) return;
    for (unsigned j = 0; j < sizeof TEMP->reserved; ++j) TEMP->reserved[j] = 0;
    TEMP->magic = MIX_MAGIC;
    TEMP->version = 2;
    TEMP->generation = disk.generation + 1;
    TEMP->songs = disk.songs;
    TEMP->library = disk.library;
    gl_copy(TEMP->counts, MIX_COUNTS, sizeof TEMP->counts);
    u32 expected = TEMP->check = mix_check(TEMP);
    disk.pending = 1;
    disk.pending_check = expected;
    if (!write_slot(i, status != MISSING)) return;
    if (read_slot(i) != VALID || TEMP->check != expected) return;
    disk.generation++;
    disk.last = i;
    disk.have = 1;
    disk.saved_check = expected;
    disk.dirty = disk.retrying = disk.pending = 0;
}
#endif
