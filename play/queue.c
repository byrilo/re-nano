#if GL_DAILY_MIX
#include "fw.h"
#include "gl.h"
#include "session.h"
#ifndef MIX_HOST
#include "favorites.h"
#endif
#include "../mix/mix.c"

#ifndef MIX_SUBTICK
#define MIX_SUBTICK (*(volatile u32 *)0xe000e018)
#endif

/* Browser rows and All Songs IDs are both zero based. */
unsigned gl_mix_count(void)
{
    struct session *s = SESSION;
    return s->songs && s->songs <= MAX_SONGS && s->list.count <= MIX_SIZE &&
           s->list.count <= s->songs ? s->list.count : 0;
}

unsigned gl_mix_pos(void)
{
    unsigned pos = SESSION->list.pos;
    return pos < gl_mix_count() ? pos : 0;
}

int gl_mix_item(unsigned row)
{
    struct session *s = SESSION;
    return row < gl_mix_count() && s->list.ids[row] < s->songs ? s->list.ids[row] : -1;
}

unsigned gl_mix_heart(unsigned row)
{
    return gl_mix_item(row) >= 0 && SESSION->list.heart[row] == 1;
}

int gl_mix_choose(unsigned row)
{
    int id = gl_mix_item(row);
    if (id >= 0) {
        SESSION->list.pos = row;
        SESSION->active = 1;
        SESSION->dirty = 1;
    }
    return id;
}

/* Visiting the folder leaves the playback cursor unchanged. */
int gl_mix_open(unsigned songs, unsigned title)
{
    struct session *s = SESSION;
    if (!songs || songs > MAX_SONGS)
        return -1;

    /* A busy index must not prevent the browser from listing songs. */
    int ready = mix_restore(songs);
    (void)ready;
    if (!s->options.total || s->options.total > MIX_SIZE)
        s->options = (MixOptions){MIX_DEFAULT, MIX_DEFAULT / 2};
    Mix *m = &s->list;
    if (title == 0x8b || songs != s->songs || !m->count ||
        m->count > MIX_SIZE || m->count > songs || m->pos >= m->count) {
        s->active = 0;
        u32 seed = TICKS ^ MIX_SUBTICK;
        int loaded = favorites_load(songs, MIX_FLAGS);
        mix_build(m, loaded ? MIX_FLAGS : 0, songs, seed, s->options);
        s->dirty = 1;
        s->songs = songs;
    }
    if (m->ids[m->pos] >= songs)
        return -1;
#if GL_LOG_FILE
    gl_log(EV_MIX, ready ? 1 : 2, songs, (title << 16) | (m->ids[m->pos] + 1));
#endif
    return m->ids[m->pos];
}

/* Only re-route All Songs with repeat-all and the exact expected cursor.
 * A mode change or a user choosing a different track cancels the route. */
int gl_mix_active(void)
{
    struct session *s = SESSION;
    Mix *m = &s->list;
    if (!s->active || !TRACK || TRACK[7] != 0 || FI16(0xf2) != 1 ||
        FI16(0xc) || FI16(0) != s->songs || m->count > MIX_SIZE ||
        m->pos >= m->count || FI16(2) != m->ids[m->pos] + 1)
        return 0;
    return 1;
}

/* Mode 0 at 0x030825de calls the shared advance site at 0x0308238a.
 * 0x0306057e increments the one-based cursor before loading the target.
 * Set its predecessor, avoiding a linear walk through thousands of songs. */
void gl_mix_advance(volatile u8 *fi, int direction)
{
    struct session *s = SESSION;
    if (!direction) return;
    if (fi != FI || !gl_mix_active() || (direction != 1 && direction != -1)) {
#if GL_LOG_FILE
        if (s->active) gl_log(EV_MIX, 3, FI16(2), (FI16(0xf2) << 16) | (TRACK ? TRACK[7] : 255));
#endif
        s->active = 0;
        fw_advance(fi, direction);
        return;
    }
    Mix *m = &s->list;
    int pos = m->pos + direction;
    if (pos < 0) pos = m->count - 1;
    if (pos >= m->count) pos = 0;
    u16 target = m->ids[pos];
    if (target >= s->songs) {
#if GL_LOG_FILE
        if (s->active) gl_log(EV_MIX, 3, FI16(2), (FI16(0xf2) << 16) | (TRACK ? TRACK[7] : 255));
#endif
        s->active = 0;
        fw_advance(fi, direction);
        return;
    }
    FI16(2) = target ? target : s->songs;
    fw_advance(fi, 1);
#if GL_LOG_FILE
    gl_log(EV_MIX, 4, target + 1, FI16(2));
#endif
    if (FI16(2) == target + 1) {
        m->pos = pos;
        s->dirty = 1;
    } else
        s->active = 0;
}
#endif
