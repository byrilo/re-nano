#if GL_DAILY_MIX
#ifndef RESUME_HOST
#include "fw.h"
#include "gl.h"
#include "session.h"
int gl_chain_busy(void);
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
             (rec.magic == 0x3152414e || rec.magic == 0x3252414e) && rec.checksum == check();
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
/* Write once when playback starts or the ordinal changes. During power
 * down the decoder may already be stopped and the card unavailable. */
static u32 last_id, last_duration, retry_at, pause_at;
static unsigned paused, known;
void gl_resume_service(void)
{
    u32 now = TICKS;
    unsigned id = FI16(2);
    u32 pos = TRACK ? TRACK[1] : 0, duration = TRACK ? TRACK[0] : 0;
    if (SETTINGS[0x241] & 2u) {
        /* Clear an armed ticket once, even if the decoder has stopped. */
        paused = 0;
        id = duration = 0;
    } else if (PLAY_STATE == 3) {
        if (!paused) { paused = 1; pause_at = now; }
        /* PowerOffDetec also pauses audio. Peek, never consume its events.
         * The decoder may pause before the power manager posts them. */
        if (now - pause_at < 300 || fw_msg_test(0x1b) || fw_msg_test(0x1d)) return;
        id = duration = 0;
    } else {
        paused = 0;
        if (PLAY_STATE || DEC_STATE || !id || id >= 65535 || !pos || pos >= duration) return;
    }
    if (known && id == last_id && duration == last_duration) return;
    if ((retry_at && (int32_t)(now - retry_at) < 0) || gl_chain_busy()) return;
    retry_at = now + 500;
    int exists = read_ticket();
    if (exists < 0) return;
    if (id || (exists && rec.ordinal)) {
        for (unsigned i = 0; i < sizeof rec; ++i) ((u8 *)&rec)[i] = 0;
        rec.magic = 0x3252414e;
        rec.ordinal = id;
        /* Leave a reason in the unused tail for diagnosing a failed restart. */
        rec.padding[0] = id ? 1 : 2;
        rec.position = id ? pos : 0;
        rec.duration = duration;
        rec.mix = id && SESSION->active && FI16(0xf2) == 1;
        if (!store(exists)) return;
    }
    known = 1;
    last_id = id;
    last_duration = duration;
    retry_at = 0;
}
int gl_resume_boot(void)
{
    if (read_ticket() != 1 || !rec.ordinal) return 0;
    unsigned id = rec.ordinal, mix = rec.mix;
    u32 saved = *(volatile u32 *)(SETTINGS + 0x68);
    int match = !(SETTINGS[0x241] & 2u) && !SETTINGS[0x42] && SETTINGS[0x6c] == 1 &&
        id < 65535 && id == *(volatile u16 *)(SETTINGS + 0x66) &&
        saved && saved < rec.duration &&
        (rec.magic == 0x3252414e || (saved > rec.position ? saved - rec.position : rec.position - saved) <= 3000);
    rec.padding[0] = match ? 3 : 4;
    rec.padding[1] = id;
    rec.padding[2] = *(volatile u16 *)(SETTINGS + 0x66);
    rec.padding[3] = saved;
    rec.padding[4] = SETTINGS[0x42] | ((u32)SETTINGS[0x6c] << 8);
    rec.ordinal = 0;
    if (!store(1) || read_ticket() != 1 || rec.ordinal || !match) return 0;
    if (mix && mix_restore(*(volatile u16 *)(SETTINGS + 0x30))) {
        Mix *m = &SESSION->list;
        SESSION->active = m->pos < m->count && m->ids[m->pos] + 1u == id;
    }
    return 1;
}
#endif
