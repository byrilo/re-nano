#ifndef NANO_MP3_PCM_H
#define NANO_MP3_PCM_H
#include "trim.h"

/* Return the number of frames kept in a decoded block. Works for a delay
 * spanning several blocks. The caller advances by the original block length. */
static inline unsigned mp3_window(Mp3Range r, uint32_t pos, unsigned frames, unsigned *skip)
{
    *skip = 0;
    if (pos >= r.end) return 0;
    if (frames > r.end - pos) frames = r.end - pos;
    if (pos < r.first) {
        *skip = r.first - pos;
        if (*skip >= frames) {
            *skip = frames;
            return 0;
        }
    }
    return frames - *skip;
}
#endif
