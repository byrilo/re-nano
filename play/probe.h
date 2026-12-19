#ifndef MP3_PROBE_H
#define MP3_PROBE_H
/* GAPLOG=2 or 3. Above the Favorites flags, inside the inactive mod40 sort area. */
#define PROBE_BASE 0x0309b400u
#define PROBE_FRAMES 1152u
#define PROBE_DATA ((volatile u16 *)PROBE_BASE)
_Static_assert(PROBE_BASE + 3 * PROBE_FRAMES * 2 <= 0x0309d148, "probe overflow");
extern volatile u32 probe_mask;

/* Test fixtures 01.MP3 and 02.MP3. The second block contains the first
 * full waveform after priming. Block 460 is the last one of file 01. */
static inline int probe_slot(u32 bytes, u32 pos)
{
    if (bytes == 289739 && pos == 460 * PROBE_FRAMES) return 1;
    if (pos != PROBE_FRAMES) return -1;
    if (bytes == 289739) return 0;
    if (bytes == 601955) return 2;
    return -1;
}

/* mod73 0x01002e4c and 0x01002ec4: two stereo buffers, offset in
 * halfwords. Accept only aligned, complete blocks inside B's audio RAM. */
static inline u32 tail_address(u32 base, u32 offset)
{
    if (offset > 0x8000 || base < 0x010242b4 || base >= 0x01048460 || (base & 1))
        return 0;
    u32 p = base + offset * 2;
    if (p <= 0x010429a0 - 4608 || (p >= 0x01043c48 && p <= 0x01048460 - 4608))
        return p;
    return 0;
}

static inline void probe_copy(volatile u16 *dst, const volatile u16 *pcm)
{
    for (unsigned i = 0; i < PROBE_FRAMES; ++i) dst[i] = pcm[2*i];
}
#endif
