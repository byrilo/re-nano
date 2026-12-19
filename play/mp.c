#if GL_LOG_FILE == 4 || GL_LOG_FILE == 5
#include "fw.h"
#include "gl.h"
#include "mp.h"
#define read_file FW(FREAD_ADDR, u32, void *, u32, u32)
static MpStream streams[2];
MpStream *mp_current;
volatile u32 mp_pos, mp_fetch;

static int prepare(MpStream *s, u32 h)
{
    struct file *f = (struct file *)(FILES + h * FILE_SIZE);
    u32 saved = f->pos;
    s->size = f->size;
    s->handle = h;
    s->offset = 0;
    u8 *p = s->header;
    int ok = 0;
    if (fw_fseek(0, 0, h)) return 0;
    if (read_file(p, sizeof s->header, h) != sizeof s->header) goto done;
    if (p[0] == 'I' && p[1] == 'D' && p[2] == '3') {
        if (be32_mp3(p + 6) & 0x80808080) goto done;
        s->offset = 10 + (p[6]<<21) + (p[7]<<14) + (p[8]<<7) + p[9];
        if (s->offset >= s->size || fw_fseek(s->offset, 0, h) ||
            read_file(p, sizeof s->header, h) != sizeof s->header) goto done;
    }
    ok = mp_patch(s);
done:
    return !fw_fseek(saved, 0, h) && ok;
}

u32 gl_mp_prepare(u32 h, u32 (*size_fn)(u32))
{
    u32 size = size_fn(h);
    mp_current = 0;
    mp_pos = mp_fetch = 0;
    if (h < NFILES && gl_enabled() && !FI32(0x44) && prepare(streams, h)) {
        mp_current = streams;
        gl_log(EV_SAMPLES, 10, streams->pcm.first, streams->pcm.end);
        return size + 626;
    }
    return size;
}

static MpStream *other(void)
{
    return mp_current == streams ? streams + 1 : streams;
}

u32 mp_next(u32 h)
{
    MpStream *s = other();
    return prepare(s, h) ? s->size + 626 : 0;
}

void mp_switch(void)
{
    mp_current = other();
    mp_pos = 1152; /* open consumes the information frame */
    mp_fetch = 0;
}

u32 gl_mp_read(u8 *dst, u32 n, u32 h)
{
    MpStream *s = mp_current;
    if (!s || h != s->handle) return read_file(dst, n, h);
    u32 pos = ((struct file *)(FILES + h * FILE_SIZE))->pos;
    u32 got = pos >= s->size ? 0 : read_file(dst, n, h);
    if (got > n) return got;
    return mp_overlay(s, dst, pos, got, n);
}

u32 gl_mp_position(struct file *f)
{
    MpStream *s = mp_current;
    return f->pos + (s && f == (struct file *)(FILES + s->handle * FILE_SIZE) &&
                     f->pos == s->size ? s->extra : 0);
}
#endif
