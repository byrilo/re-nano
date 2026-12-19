/* gcc -std=c11 -O2 tests/resume.c -o out/resume */
#include <assert.h>
#define GL_RESUME_POLICY 1
#include "../play/resume.c"

int main(void)
{
    ResumePoint p = {12, 14, 220000, 90001};
    ResumeBoot ok = {1, 1, 1, 1, 0, 1, 1};
    ResumeRecord saved = resume_capture(p, 7, 1, 0, 0);
    for (unsigned mask = 0; mask < 128; ++mask) {
        ResumeBoot boot = {mask & 1, mask >> 1 & 1, mask >> 2 & 1, mask >> 3 & 1,
                           mask >> 4 & 1, mask >> 5 & 1, mask >> 6 & 1};
        ResumeRecord r = saved;
        assert(resume_take(&r, 7, p, boot) == (mask == 111));
        assert(!resume_take(&r, 7, p, ok));
    }
    assert(!resume_capture(p, 7, 0, 0, 0).generation);
    for (unsigned play = 1; play <= 3; ++play)
        assert(!resume_capture(p, 7, 1, play, 0).generation);
    assert(!resume_capture(p, 7, 1, 0, 4).generation);
    ResumeRecord r = saved;
    assert(!resume_take(&r, 8, p, ok));
    r = saved;
    r.check ^= 1;
    assert(!resume_take(&r, 7, p, ok));
    r = saved;
    ++p.track;
    assert(!resume_take(&r, 7, p, ok));
    p.position = p.duration;
    assert(!resume_capture(p, 7, 1, 0, 0).generation);
}
