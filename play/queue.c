#if GL_DAILY_MIX
#include "fw.h"
#include "gl.h"
#include "stats.h"
#include "../mix/mix.c"

struct session {
    u16 songs, active;
    Mix list;
};
_Static_assert(sizeof(struct session) <= 256, "Daily Mix state too large");
#define SESSION ((struct session *)MIX_STATE)

/* The media browser passes its All Songs count and title before simulating Select. */
int gl_mix_open(unsigned songs, unsigned title)
{
    struct session *s = SESSION;
    s->active = 0;
    if (!songs || songs > MAX_SONGS)
        return -1;

    Mix *m = &s->list;
    if (title == 0x8b || songs != s->songs || !m->count ||
        m->count > MIX_SIZE || m->pos >= m->count) {
        u32 seed = TICKS ^ *(volatile u32 *)0xe000e018;
        mix_build(m, (const uint16_t *)MIX_COUNTS, songs, seed);
        s->songs = songs;
    }
    if (m->ids[m->pos] >= songs)
        return -1;
    s->active = 1;
    return m->ids[m->pos];
}
#endif
