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
        TEMP->magic == MIX_MAGIC && TEMP->version == 1)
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
#endif
