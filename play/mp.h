#if GL_LOG_FILE == 4 || GL_LOG_FILE == 5
#include "../mp3/stream.h"
#if GL_LOG_FILE == 5
#include "../mp3/join.h"
extern JoinProbe gl_join;
#endif
extern MpStream *mp_current;
extern volatile u32 mp_pos, mp_fetch;
u32 mp_next(u32 h);
void mp_switch(void);
int mp_capture(u32 data);
#define MP_BUSY (mp_fetch != 0)
#define MP_ACTIVE (CODEC_TYPE == 0 && mp_current && mp_pos != ~0u)
#else
#define MP_BUSY 0
#define MP_ACTIVE 0
#endif
