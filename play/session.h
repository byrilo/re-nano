#ifndef DAILY_SESSION_H
#define DAILY_SESSION_H
#include "../mix/mix.h"
struct session {
    u16 songs, active;
    MixOptions options;
    Mix list;
    u32 library, generation;
    u8 ready, dirty, last, have;
    u32 retry, pending_check;
};
#ifndef MIX_HOST
#define SESSION ((struct session *)GL_TEXT_END)
#define MIX_FLAGS ((volatile u8 *)(GL_LOG + GL_LOG_SIZE))
_Static_assert(GL_TEXT_END + sizeof(struct session) <= GL_TEXT_END + 512, "session overlaps guard");
_Static_assert(GL_LOG + GL_LOG_SIZE + MAX_SONGS <= 0x0309d148, "favorites outside sort buffer");
#endif
void mix_reset(void);
int mix_restore(unsigned songs);
void mix_save(void);
#endif
