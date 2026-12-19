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
static u32 settings[100];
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
#include "../play/resume.c"
int main(void)
{
    SETTINGS[0x6c]=1;
    SETTINGS[0x66]=test_id;
    settings[0x68/4]=32050;
    assert(!gl_resume_boot());
    gl_resume_shutdown();
    assert(size==512 && gl_resume_boot() && !gl_resume_boot());
    PLAY_STATE=3;
    gl_resume_shutdown();
    assert(!gl_resume_boot());
    PLAY_STATE=0;
    gl_resume_shutdown();
    SETTINGS[0x66]++;
    assert(!gl_resume_boot());
    SETTINGS[0x66]--;
    gl_resume_shutdown();
    settings[0x68/4]=1234;
    assert(!gl_resume_boot());
    settings[0x68/4]=32050;
    gl_resume_shutdown();
    fail=1;
    assert(!gl_resume_boot());
    fail=0;
    disk[0]^=1;
    assert(!gl_resume_boot());
    gl_resume_shutdown();
    assert(!gl_resume_boot());
}

