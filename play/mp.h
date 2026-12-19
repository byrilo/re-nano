#if GL_LOG_FILE == 4
#include "../mp3/stream.h"
extern MpStream *mp_current;
extern volatile u32 mp_pos, mp_fetch;
u32 mp_next(u32 h);
void mp_switch(void);
int mp_capture(u32 data);
#define MP_ACTIVE (CODEC_TYPE == 0 && mp_current && mp_pos != ~0u)
#else
#define MP_ACTIVE 0
#endif
