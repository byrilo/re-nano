#ifndef NANO_MIX_H
#define NANO_MIX_H
#include <stdint.h>

enum { MIX_HALF = 25, MIX_SIZE = 50 };
typedef struct {
    uint16_t ids[MIX_SIZE];
    uint8_t count, pos;
    uint8_t heart[MIX_SIZE]; /* selected by rank, travels with its song */
} Mix;

/* One dense ID per song in a single library snapshot. */
static inline void mix_played(uint16_t *plays, uint16_t id)
{
    if (plays[id] != UINT16_MAX)
        ++plays[id];
}

void mix_build(Mix *m, const uint16_t *plays, uint16_t n, uint32_t seed);
#endif
