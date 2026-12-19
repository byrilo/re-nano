#ifndef NANO_MIX_STATS_H
#define NANO_MIX_STATS_H

/* Statistics live in playback RAM. The refresh overlay invalidates this area. */
#define MIX_COUNTS ((volatile u8 *)GL_TEXT_END)
#define MIX_STATE  (GL_TEXT_END + MAX_SONGS / 2)
_Static_assert(MIX_STATE + 256 <= GL_CANARY, "Daily Mix overlaps playback guard");

static inline void stats_clear_mix(void)
{
    for (u32 i = 0; i < MAX_SONGS / 2; ++i)
        MIX_COUNTS[i] = 0;
    *(volatile u32 *)MIX_STATE = 0;
}

/* Index in All Songs, not an album-relative track number. */
static inline void stats_increment(volatile u8 *counts, u32 id)
{
    u32 shift = (id & 1) * 4;
    u8 value = counts[id >> 1];
    if (((value >> shift) & 15) != 15)
        counts[id >> 1] = value + (1u << shift);
}
#endif
