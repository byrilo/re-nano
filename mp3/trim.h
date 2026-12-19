#ifndef NANO_MP3_TRIM_H
#define NANO_MP3_TRIM_H
#include <stdint.h>

typedef struct {
    uint32_t first, end; /* half-open interval of decoded PCM frames */
} Mp3Range;

static inline uint32_t be32_mp3(const uint8_t *p)
{
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | (p[2] << 8) | p[3];
}

/* p points at the MPEG header after ID3. The decoder must skip the Xing
 * frame itself. Latency depends on the decoder, not just the file. */
static inline int mp3_range(const uint8_t *p, unsigned n, unsigned latency, Mp3Range *out)
{
    if (n < 4 || p[0] != 255 || (p[1] & 0xe7) != 0xe3 ||
        (p[2] & 12) == 12 || !(p[2] >> 4) || (p[2] >> 4) == 15) return 0;
    unsigned version = (p[1] >> 3) & 3, mono = (p[3] >> 6) == 3;
    if (version == 1) return 0;
    unsigned samples = version == 3 ? 1152 : 576;
    unsigned x = 4 + (version == 3 ? (mono ? 17 : 32) : (mono ? 9 : 17));
    if (n < x + 12) return 0;
    uint32_t tag = be32_mp3(p + x), flags = be32_mp3(p + x + 4);
    if ((tag != 0x58696e67 && tag != 0x496e666f) || !(flags & 1) || flags > 15) return 0;
    uint32_t frames = be32_mp3(p + x + 8);
    if (!frames || frames > UINT32_MAX / samples) return 0;
    unsigned off = x + 12 + ((flags & 2) ? 4 : 0) +
                   ((flags & 4) ? 100 : 0) + ((flags & 8) ? 4 : 0);
    if (n < off + 24) return 0;
    uint32_t enc = be32_mp3(p + off);
    if (enc != 0x4c414d45 && enc != 0x4c617663 && enc != 0x4c617666) return 0;
    const uint8_t *q = p + off + 21;
    unsigned delay = (q[0] << 4) | (q[1] >> 4);
    unsigned pad = ((q[1] & 15) << 8) | q[2];
    if (!delay || delay == 4095 || pad == 4095 || pad < latency ||
        frames * samples <= delay + pad) return 0;
    out->first = delay + latency;
    out->end = frames * samples - pad + latency;
    return 1;
}
#endif
