#ifndef MIX_SNAPSHOT_H
#define MIX_SNAPSHOT_H
#include <stdint.h>
#include <stddef.h>

/* One header sector and 32 data sectors. Keep the two slots independent. */
typedef struct {
    uint32_t magic, version, generation, library, songs, check;
    uint8_t reserved[488];
    uint16_t counts[8192];
} MixSnapshot;
_Static_assert(sizeof(MixSnapshot) == 16896, "Unexpected snapshot size");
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
    return mix_checksum(h, s->counts, s->version == 1 ? 4096 : sizeof s->counts);
}

static inline int mix_valid(const MixSnapshot *s)
{
    return s->magic == MIX_MAGIC && (s->version == 1 || s->version == 2) && s->songs &&
           s->songs <= 8192 && s->check == mix_check(s);
}
#endif
