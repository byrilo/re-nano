#if GL_DAILY_MIX
#ifndef MIX_HOST
#include "fw.h"
#include "gl.h"
#include "session.h"
/* FiiO 3.0.0: path/name/mode open, distinct from the by-index audio open. */
#define mix_open FW(0x0305c1c2, int, const char *, const char *, const char *)
#define mix_read FW(FREAD_ADDR, u32, void *, u32, u32)
#define mix_size(h) (((struct file *)(FILES + FILE_SIZE * (h)))->size)
#define mix_free(h) (!((struct file *)(FILES + FILE_SIZE * (h)))->open)
#endif
#include "../mix/snapshot.h"
int gl_chain_busy(void);

#ifndef TEMP
#define TEMP ((MixSnapshot *)(GL_TEXT_END + 512))
_Static_assert(GL_TEXT_END + 1024 <= GL_CANARY, "snapshot outside queue area");
#endif
_Static_assert(sizeof(MixSnapshot) <= GL_STASH_MAX, "snapshot exceeds audio scratch");

static const char *filename(unsigned i)
{
    if (FS_TYPE == 3) return i ? "DMIXQUB.DAT" : "DMIXQUA.DAT";
    return i ? "DMIXQUB DAT" : "DMIXQUA DAT";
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
        TEMP->magic == MIX_MAGIC)
        status = size == sizeof *TEMP && mix_valid(TEMP) ? VALID : DAMAGED;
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
            unsigned k = n > 512 ? 512 : n;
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

static int idle(void)
{
    if (gl_chain_busy()) return 0;
    for (int h = 0; h < NFILES; ++h)
        if (mix_free(h)) return 1;
    return 0;
}

void mix_reset(void)
{
    struct session *s = SESSION;
    s->ready = s->active = s->have = s->dirty = s->songs = 0;
    s->list.count = 0;
    s->generation = s->retry = s->pending_check = 0;
    s->options = (MixOptions){MIX_DEFAULT, MIX_DEFAULT / 2};
}

int mix_restore(unsigned songs)
{
    struct session *s = SESSION;
    if (!songs || songs > MAX_SONGS) return 0;
    if (s->ready && songs == s->songs) return 1;
    if (s->songs && songs != s->songs) mix_reset();
    if (!idle() || !library_id(songs, &s->library)) return 0;
    s->have = 0;
    s->songs = songs;
    for (unsigned i = 0; i < 2; ++i) {
        if (read_slot(i) != VALID) continue;
        if (s->have && (int32_t)(TEMP->generation - s->generation) <= 0) continue;
        s->have = 1;
        s->generation = TEMP->generation;
        s->last = i;
        if (s->dirty) continue; /* don't replace a selection made while busy */
        s->options = TEMP->options;
        s->list.count = 0;
        if (TEMP->songs == songs && TEMP->library == s->library)
            gl_copy(&s->list, &TEMP->list, sizeof s->list);
    }
    s->ready = 1;
    return 1;
}

void mix_save(void)
{
    struct session *s = SESSION;
    if (!s->dirty || !s->list.count || !idle() ||
        (s->retry && (int32_t)(TICKS - s->retry) < 0)) return;
    s->retry = TICKS + 1000;
    if (!s->ready && !mix_restore(s->songs)) return;
    unsigned i = s->have ? s->last ^ 1 : 0;
    int status = read_slot(i);
    if (!s->have && status == BLOCKED) status = read_slot(++i);
    /* A failed verify can follow a successful write. Accept only the
     * exact pending sector and retry any newer selection on the next pass. */
    if (status == VALID && s->pending_check && TEMP->generation == s->generation + 1 &&
        TEMP->check == s->pending_check && TEMP->library == s->library) {
        s->generation++;
        s->last = i;
        s->have = 1;
        s->pending_check = s->retry = 0;
        return;
    }
    if (status == BLOCKED || (status == VALID && (!s->have ||
        (int32_t)(TEMP->generation - s->generation) > 0))) return;
    if (s->have && (read_slot(s->last) != VALID || TEMP->generation != s->generation))
        return;
    for (unsigned j = 0; j < sizeof *TEMP; ++j) ((u8 *)TEMP)[j] = 0;
    TEMP->magic = MIX_MAGIC;
    TEMP->generation = s->generation + 1;
    TEMP->songs = s->songs;
    TEMP->library = s->library;
    TEMP->options = s->options;
    gl_copy(&TEMP->list, &s->list, sizeof s->list);
    u32 check = TEMP->check = mix_check(TEMP);
    s->pending_check = check;
    if (!mix_valid(TEMP) || !write_slot(i, status != MISSING)) return;
    if (read_slot(i) != VALID || TEMP->check != check) return;
    s->generation++;
    s->last = i;
    s->have = 1;
    s->dirty = s->retry = s->pending_check = 0;
}
#endif
