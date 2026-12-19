#ifndef MIX_SNAPSHOT_H
#define MIX_SNAPSHOT_H
#include <stdint.h>
#include <stddef.h>
#include "mix.h"

static inline uint32_t mix_checksum(uint32_t state, const void *buf, unsigned size)
{
    const uint8_t *p = buf;
    while (size--) state = (state ^ *p++) * 16777619u;
    return state;
}

typedef struct {
    uint32_t magic, generation, library, songs;
    MixOptions options;
    Mix list;
    uint8_t reserved[188];
    uint32_t check;
} MixSnapshot;
_Static_assert(sizeof(MixSnapshot) == 512, "one sector per queue snapshot");
#define MIX_MAGIC 0x33584d44u
static inline uint32_t mix_check(const MixSnapshot *s)
{
    return mix_checksum(2166136261u, s, offsetof(MixSnapshot, check));
}
static inline int mix_valid(const MixSnapshot *s)
{
    const Mix *m = &s->list;
    if (s->magic != MIX_MAGIC || s->check != mix_check(s) || !s->songs || s->songs > 8192 ||
        !s->options.total || s->options.total > MIX_SIZE || s->options.favorites > s->options.total ||
        m->count > MIX_SIZE || m->count > s->songs || m->pos >= m->count) return 0;
    for (unsigned i = 0; i < m->count; ++i) {
        if (m->ids[i] >= s->songs || m->heart[i] > 1) return 0;
        for (unsigned j = 0; j < i; ++j) if (m->ids[i] == m->ids[j]) return 0;
    }
    return 1;
}
#endif
