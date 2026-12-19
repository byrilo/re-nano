#ifndef MIX_SNAPSHOT_H
#define MIX_SNAPSHOT_H
#include <stdint.h>
#include <stddef.h>

/* One header sector and eight data sectors. Keep the two slots independent. */
typedef struct {
    uint32_t magic, version, generation, library, songs, check;
    uint8_t reserved[488];
    uint8_t counts[4096];
} MixSnapshot;
_Static_assert(sizeof(MixSnapshot) == 4608, "Unexpected snapshot size");
#define MIX_MAGIC 0x31584d44u

static inline uint32_t mix_checksum(uint32_t state, const void *buf, unsigned size)
{
    const uint8_t *p = buf;
    while (size--) state = (state ^ *p++) * 16777619u;
    return state;
}

static inline uint32_t mix_check(const MixSnapshot *s)
{
    uint32_t h = mix_checksum(2166136261u, s, offsetof(MixSnapshot, check));
    return mix_checksum(h, s->counts, sizeof s->counts);
}

static inline int mix_valid(const MixSnapshot *s)
{
    return s->magic == MIX_MAGIC && s->version == 1 && s->songs &&
           s->songs <= 8192 && s->check == mix_check(s);
}
#endif
