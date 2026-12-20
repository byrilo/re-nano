#include <assert.h>
#include <string.h>
#include "fw.h"
#include "../mix/mix.h"
#undef FS_TYPE
#undef fw_file_create
#undef fw_file_write
#undef fw_file_close
#define RESUME_HOST 1
#define GL_DAILY_MIX 1
static u32 FS_TYPE, TRACK[2]={90000,32000}, PLAY_STATE, DEC_STATE, size, fail;
static u16 test_id=12;
static u8 disk[512];
static u32 settings[160];
#define SETTINGS ((u8 *)settings)
#define FI16(x) ((x)==2?test_id:1)
static struct {int active; Mix list;} session;
#define SESSION (&session)
#define mix_restore(n) 1
#define resume_open(d,p,m) (size?0:-1)
#define resume_size(h) size
#define resume_read(b,n,h) (memcpy(b,disk,n),n)
#define fw_file_create(d,p) 0
#define fw_file_close(h) ((void)0)
#define fw_file_write(b,o,n,h) (fail?0:(memcpy(disk,b,n),size=n))
static u32 TICKS, busy, power_event;
#define fw_msg_test(n) (power_event == (n))
#define gl_chain_busy() busy
#include "../play/resume.c"
static void start(void)
{
    known = paused = retry_at = PLAY_STATE = 0;
    gl_resume_service();
}
int main(void)
{
    SETTINGS[0x6c]=1;
    SETTINGS[0x66]=test_id;
    settings[0x68/4]=80000;
    assert(!gl_resume_boot());
    for (unsigned flags=0; flags<4; ++flags) {
        SETTINGS[0x241]=0;
        start();
        SETTINGS[0x241]=flags;
        assert(gl_resume_boot()==!(flags & 2));
        start();
        assert(gl_resume_boot()==!(flags & 2));
    }
    SETTINGS[0x241]=0;
    start();
    SETTINGS[0x241]=2;
    gl_resume_service();
    SETTINGS[0x241]=0;
    assert(!gl_resume_boot());
    size=0;
    busy=1;
    start();
    assert(!size);
    busy=0;
    gl_resume_service();
    assert(size==512 && gl_resume_boot() && !gl_resume_boot());
    start();
    PLAY_STATE=3;
    gl_resume_service();
    TICKS+=110;
    gl_resume_service();
    assert(gl_resume_boot()); /* shutdown during a short automatic pause */
    for (power_event=0x1b; power_event<=0x1d; power_event+=2) {
        start();
        PLAY_STATE=3;
        gl_resume_service();
        TICKS+=400;
        gl_resume_service();
        assert(gl_resume_boot());
    }
    power_event=0;
    start();
    PLAY_STATE=3;
    gl_resume_service();
    TICKS+=300;
    gl_resume_service();
    assert(!gl_resume_boot() && rec.padding[0]==2);
    start();
    SETTINGS[0x66]++;
    assert(!gl_resume_boot());
    SETTINGS[0x66]--;
    start();
    settings[0x68/4]=99000;
    assert(!gl_resume_boot());
    settings[0x68/4]=32050;
    start();
    fail=1;
    assert(!gl_resume_boot());
    fail=0;
    disk[0]^=1;
    assert(!gl_resume_boot());
    start();
    assert(!gl_resume_boot());
}
