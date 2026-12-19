/* Host model for the playback thread. No firmware or FAT access. */
#include <assert.h>
#include <stdint.h>
typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;
#define MAX_SONGS 8192
static u16 counters[MAX_SONGS];
#define MIX_COUNTS counters
static u32 ram[1024 + 64];
#define GL_TEXT_END ((uintptr_t)ram)
#define GL_CANARY (GL_TEXT_END + sizeof ram)
static u32 TICKS, PLAY_STATE, DEC_STATE, duration;
#define TRACK (&duration)
static u16 entry_id, list_id;
#define FI16(offset) ((offset) == 2 ? entry_id : list_id)
void mix_changed(void) {}
#include "../play/stats.h"

static void seconds(unsigned n)
{
    while (n--) {
        TICKS += 100;
        stats_poll();
    }
}

int main(void)
{
    ram[1024] = 123;
    ram[1024] = 0x10000 | 1163;
    counters[0] = 7;
    stats_clear_counts();
    assert(ram[1024] == (0x10000 | 1163) && counters[0] == 0);
    stats_clear_mix();
    assert(!ram[1024]);
    assert(!ram[1024]);
    duration = 180000;
    list_id = entry_id = 1;
    TICKS = UINT32_MAX - 1000;
    stats_poll();
    seconds(29);
    PLAY_STATE = 3;
    seconds(90);
    assert(!counters[0]);
    PLAY_STATE = 0;
    seconds(120);
    assert(counters[0] == 1);
    duration = 10000;
    entry_id = 2;
    seconds(5);
    assert(counters[0] == 1);
    seconds(1);
    assert(counters[0] == 1 && counters[1] == 1);
    list_id = 4;
    entry_id = 3;
    seconds(90);
    assert(counters[0] == 1 && counters[1] == 1);
    list_id = 1;
    entry_id = 8192;
    seconds(7);
    assert(MIX_COUNTS[8191] == 1);
    entry_id = 8193;
    seconds(7);
    assert(!ram[1024]);
    for (unsigned i = 0; i < 32; ++i) stats_increment(MIX_COUNTS, 0);
    assert(MIX_COUNTS[0] == 33);
    counters[0] = 65534;
    stats_increment(counters, 0);
    stats_increment(counters, 0);
    assert(counters[0] == 65535);
}
