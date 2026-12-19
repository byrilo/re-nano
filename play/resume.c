#if GL_DAILY_MIX
#ifndef RESUME_HOST
#include "fw.h"
#include "gl.h"
#include "session.h"
#define resume_open FW(0x0305c1c2, int, const char *, const char *, const char *)
#define resume_read FW(FREAD_ADDR, u32, void *, u32, u32)
#define resume_size(h) (((struct file *)(FILES + FILE_SIZE * (h)))->size)
#endif
#include "../mix/snapshot.h"

/* One-use permission to follow the stock Now Playing boot path. The
 * firmware owns the actual bookmark and seeks to the next whole second. */
static struct ticket {
    u32 magic, ordinal, position, duration, mix, checksum, padding[122];
} rec;
static const char *path(void)
{
    return FS_TYPE == 3 ? "NANOAUTO.DAT" : "NANOAUTODAT";
}
static u32 check(void)
{
    return mix_checksum(2166136261u, &rec, 5 * sizeof(u32));
}
static int read_ticket(void)
{
    int h = resume_open("\\", path(), "R");
    if (h < 0) return 0;
    if (h >= NFILES) return -1;
    int ok = resume_size(h) == sizeof rec && resume_read(&rec, sizeof rec, h) == sizeof rec &&
             rec.magic == 0x3152414e && rec.checksum == check();
    fw_file_close(h);
    return ok ? 1 : -1;
}
static int store(int exists)
{
    int h = exists ? resume_open("\\", path(), "W") : fw_file_create("\\", path());
    if ((unsigned)h >= NFILES) return 0;
    rec.checksum = check();
    unsigned n = fw_file_write(&rec, 0, sizeof rec, h);
    fw_file_close(h);
    return n == sizeof rec;
}
void gl_resume_shutdown(void)
{
    unsigned id = FI16(2);
    u32 pos = TRACK ? TRACK[1] : 0, duration = TRACK ? TRACK[0] : 0;
    int playing = !PLAY_STATE && !DEC_STATE && id && id < 65535 && pos && pos < duration;
    int exists = read_ticket();
    if (exists < 0 || (!playing && (!exists || !rec.ordinal))) return;
    for (unsigned i = 0; i < sizeof rec; ++i) ((u8 *)&rec)[i] = 0;
    rec.magic = 0x3152414e;
    if (playing) {
        rec.ordinal = id;
        rec.position = pos;
        rec.duration = duration;
        rec.mix = SESSION->active && FI16(0xf2) == 1;
    }
    store(exists);
}
int gl_resume_boot(void)
{
    if (read_ticket() != 1 || !rec.ordinal) return 0;
    unsigned id = rec.ordinal, mix = rec.mix;
    u32 saved = *(volatile u32 *)(SETTINGS + 0x68);
    int match = !SETTINGS[0x42] && SETTINGS[0x6c] == 1 &&
        id < 65535 && id == *(volatile u16 *)(SETTINGS + 0x66) &&
        saved && saved < rec.duration &&
        (saved > rec.position ? saved - rec.position : rec.position - saved) <= 3000;
    rec.ordinal = 0;
    if (!store(1) || read_ticket() != 1 || rec.ordinal || !match) return 0;
    if (mix && mix_restore(*(volatile u16 *)(SETTINGS + 0x30))) {
        Mix *m = &SESSION->list;
        SESSION->active = m->pos < m->count && m->ids[m->pos] + 1u == id;
    }
    return 1;
}
#endif
