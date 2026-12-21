#if GL_DAILY_MIX
#include "fw.h"
#include "gl.h"
#include "session.h"
#ifndef MIX_BROWSER_TEST
#include "favorites.h"
#endif

unsigned gl_mix_count(void);
int gl_mix_item(unsigned row);
unsigned gl_mix_heart(unsigned row);
int gl_mix_choose(unsigned row);
int gl_mix_open(unsigned songs, unsigned request);

#ifndef MIX_BROWSER_TEST
#define TITLE (*(volatile u16 *)0x0300e7f4)
#define CURSOR ((volatile u16 *)0x0300ea58)
#define STOCK_NAME FW(0x0307b290, void, u16 *, u32)
#define REFILL FW(0x0307b2ae, void, void)
#endif

/* Mod23 keeps the visible row in [6] and the highlighted screen line in
 * [11]. Its level-zero All Songs index has the same order as the mix IDs. */
enum { NEW_MIX, MIX_SETTINGS, FIRST_SONG };
enum { TRACKS, FAVORITES, RANDOM, APPLY, RESTORE, OPTIONS_COUNT };
static unsigned in_options, editing, restore_status;
static MixOptions draft;

unsigned gl_folder_count(unsigned songs, unsigned request, unsigned caller)
{
    /* Only the window constructor (BL at 0307b2e8) resets the cursor.
     * Browsing past a screen edge uses the same refill routine. */
    unsigned entering = caller == 0x0307b2ed;
    if (entering) in_options = editing = 0;
    if (in_options) return OPTIONS_COUNT;
    if (gl_mix_open(songs, request) < 0) return 0;
    if (entering || request == 0x8b) mix_save();
    TITLE = 0x87;
    unsigned n = gl_mix_count() + FIRST_SONG;
    if (entering || request == 0x8b || CURSOR[6] >= n) {
        unsigned pos = entering && SESSION->active ? SESSION->list.pos : 0;
        CURSOR[6] = FIRST_SONG + (pos < n - FIRST_SONG ? pos : 0);
        CURSOR[11] = CURSOR[12] = CURSOR[6] == FIRST_SONG;
    }
    return n;
}

static u16 *label(u16 *text, const char *s)
{
    while (*s) *text++ = (u8)*s++;
    *text = 0;
    return text;
}

static void option_name(u16 *text, unsigned row)
{
    if (row == RESTORE) {
        const char *names[] = {"Restore Favs", "Confirm?", "Restored", "Not restored"};
        label(text, names[restore_status]);
        return;
    }
    if (row >= APPLY) { label(text, "Save & Mix"); return; }
    unsigned value = row == TRACKS ? draft.total :
                     row == FAVORITES ? draft.favorites : draft.total - draft.favorites;
    text = label(text, row == TRACKS ? "Tracks " : row == FAVORITES ? "Fav " : "Random ");
    unsigned selected = editing && CURSOR[6] == row;
    if (selected) *text++ = '<';
    if (value >= 100) *text++ = '1';
    if (value >= 10) *text++ = '0' + value / 10 % 10;
    *text++ = '0' + value % 10;
    if (selected) *text++ = '>';
    *text = 0;
}

void gl_folder_name(u16 *text, unsigned row)
{
    if (in_options) { option_name(text, row); return; }
    if (row < FIRST_SONG) {
        /* Only two lines fit. Expand the header when moving up. */
        label(text, row == NEW_MIX ? "New Mix" :
                    CURSOR[6] == FIRST_SONG ? "New / Settings" : "Mix Settings");
        return;
    }
    row -= FIRST_SONG;
    int id = gl_mix_item(row);
    if (id < 0) {
        text[0] = 0;
        return;
    }
    STOCK_NAME(text, (unsigned)id);
    if (gl_mix_heart(row)) {
        unsigned n = 0;
        while (n < 125 && text[n]) ++n;
        text[n + 2] = 0;
        while (n) {
            --n;
            text[n + 2] = text[n];
        }
        text[0] = 0x2665;
        text[1] = ' ';
    }
}

static unsigned repaint(unsigned row, int rebuild)
{
    CURSOR[6] = row;
    CURSOR[11] = CURSOR[12] = !in_options && row && row <= FIRST_SONG;
    if (rebuild) TITLE = 0x8b;
    REFILL();
    fw_msg_post(0x173);
    fw_msg_post(0x18d);
    return 0;
}

static void adjust(unsigned row, int delta)
{
    if (row == TRACKS) {
        int n = draft.total + delta;
        draft.total = n < 1 ? 1 : n > MIX_SIZE ? MIX_SIZE : n;
    } else {
        int f = draft.favorites + (row == RANDOM ? -delta : delta);
        draft.favorites = f < 0 ? 0 : f;
    }
    if (draft.favorites > draft.total) draft.favorites = draft.total;
}

unsigned gl_folder_key(unsigned key)
{
    if (!key || fw_msg_test(1)) return key;
    unsigned row = CURSOR[6];
    if (in_options) {
        if (row != RESTORE || key != 0x40000040) restore_status = 0;
        if (key == 0x20000040 || key == 0x40001000) {
            editing = in_options = 0;
            return repaint(FIRST_SONG, 0);
        }
        if (key == 0x40000040) {
            if (row == RESTORE) {
                if (restore_status == 1) {
                    unsigned n = *(volatile u16 *)(SETTINGS + 0x30);
                    restore_status = favorites_restore(n) ? 2 : 3;
                } else restore_status = 1;
                return repaint(RESTORE, 0);
            }
            if (row == APPLY) {
                SESSION->options = draft;
                editing = in_options = 0;
                return repaint(FIRST_SONG, 1);
            }
            editing = !editing;
            return repaint(row, 0);
        }
        if (!editing) return key;
        unsigned btn = key & 0x0fffffff;
        if (btn == 4 || btn == 8) {
            /* Count short clicks once, ignoring the initial key-down. */
            unsigned event = key >> 28;
            if (event != 4 && event != 3) return 0;
            int step = event == 3 ? 5 : 1;
            adjust(row, btn == 4 ? step : -step);
            return repaint(row, 0);
        }
        return 0;
    }
    if (key == 0x40000008 && row == FIRST_SONG) return repaint(MIX_SETTINGS, 0);
    if (key == 0x40000004 && row == MIX_SETTINGS) return repaint(FIRST_SONG, 0);
    if (key == 0x20000040) return 0x40010000;
    if (key == 0x20000004) return repaint(FIRST_SONG, 1);
    if (key != 0x40000040) return key;
    if (row == NEW_MIX) return repaint(FIRST_SONG, 1);
    if (row == MIX_SETTINGS) {
        draft = SESSION->options;
        restore_status = 0;
        in_options = 1;
        editing = 0;
        return repaint(0, 0);
    }
    row -= FIRST_SONG;
    unsigned songs = *(volatile u16 *)(SETTINGS + 0x30);
    int id = gl_mix_item(row);
    if (id < 0 || (unsigned)id >= songs || gl_mix_choose(row) != id) return 0;
    /* Restore real library coordinates before stock opens the audio file. */
    SETTINGS[0x6f] = 0;
    SETTINGS[0x6d] = 0;
    fw_msg_post(0x113);
    fw_msg_post(0x114);
    CURSOR[0] = songs;
    CURSOR[6] = id;
    CURSOR[11] = CURSOR[12] = 0;
    /* Mod24 uses the real row for the file and forwards TITLE separately
     * to Now Playing. Keep the virtual folder on both open paths. */
    TITLE = 0x87;
    mix_save();
    return key;
}
#endif
