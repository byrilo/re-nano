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
/* Playback thread only. Count once after 30 seconds actually playing,
 * or half a short track. Service ticks are 10 ms, independent of seeking. */
static u16 stats_entry, stats_ticks;
static u32 stats_last;

static inline void stats_poll(void)
{
    u32 tick = TICKS, delta = tick - stats_last;
    stats_last = tick;
    u16 entry = FI16(2);
    if (FI16(0xf2) != 1 || !entry || entry > MAX_SONGS) {
        stats_entry = 0;
        return;
    }
    if (stats_entry != entry) {
        stats_entry = entry;
        stats_ticks = 0;
        return;
    }
    if (!delta || delta > 100 || stats_ticks == 65535 ||
        PLAY_STATE || DEC_STATE)
        return;
    volatile u32 *track = TRACK;
    if (!track || !track[0]) return;
    stats_ticks += delta;
    if (stats_ticks >= 3000 || stats_ticks * 20u >= track[0]) {
        stats_increment(MIX_COUNTS, entry - 1);
        stats_ticks = 65535;
    }
}
#endif
