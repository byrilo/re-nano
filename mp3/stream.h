#ifndef NANO_MP_STREAM_H
#define NANO_MP_STREAM_H
#include "trim.h"

typedef struct {
    uint32_t size, offset, extra, handle;
    Mp3Range pcm;
    uint8_t header[192];
} MpStream;

static inline void mp_store(uint8_t *p, uint32_t value, unsigned n)
{
    while (n) {
        p[--n] = value;
        value >>= 8;
    }
}

/* MPEG-1 stereo, 44.1 kHz. Keep the Xing frame and compensate for
 * the one frame withheld by the Nano at EOF. */
static inline int mp_patch(MpStream *s)
{
    uint8_t *p = s->header;
    if (p[1] != 0xfb || (p[2] & 12) || p[3] >= 192 ||
        be32_mp3(p + 40) != 15 || s->size > 0x7ffff000 ||
        s->offset > s->size || be32_mp3(p + 48) != s->size - s->offset ||
        !mp3_range(p, sizeof s->header, 529, &s->pcm)) return 0;
    uint32_t frames = be32_mp3(p + 44), pad = be32_mp3(p + 176) & 4095;
    if (frames < 12 || frames > 3700000 || pad + 1152 >= 4095 ||
        s->pcm.first >= 1152 || pad >= 1681) return 0;
    mp_store(p + 44, frames + 1, 4);
    mp_store(p + 48, s->size - s->offset + 626, 4);
    mp_store(p + 177, be32_mp3(p + 176) + 1152, 3);
    s->pcm.first += 1152;
    s->pcm.end += 1152;
    s->extra = 0;
    return 1;
}

static inline unsigned mp_overlay(MpStream *s, uint8_t *dst, unsigned pos,
                                  unsigned got, unsigned capacity)
{
    if (pos < s->size) s->extra = 0;
    unsigned i = pos < s->offset ? s->offset - pos : 0;
    for (; i < got && pos + i - s->offset < sizeof s->header; ++i)
        dst[i] = s->header[pos + i - s->offset];
    if (pos + got == s->size) {
        static const uint8_t sync[] = {255, 251, 176};
        while (got < capacity && s->extra < 626) {
            dst[got++] = s->extra < 3 ? sync[s->extra] : 0;
            ++s->extra;
        }
    }
    return got;
}
#endif
