/* Policy for normal shutdown and the first boot after it. No hardware hooks
 * until cable, jack, boot reason and the restored seek position are verified.
 * mod00 0x0306500c prints "system powerdown!" but may already be stopped.
 * mod27 0x0307cfc0 tests 0x0300417a for auto-pause, not a resume command.
 */
#if GL_RESUME_POLICY
#include <stdint.h>

typedef struct {
    uint32_t card, track, duration, position; /* time in ms */
} ResumePoint;

typedef struct {
    ResumePoint point;
    uint32_t generation, check;
} ResumeRecord;

static uint32_t resume_check(ResumeRecord r)
{
    uint32_t h = 0x52534d31;
    const uint32_t fields[] = { r.point.card, r.point.track, r.point.duration,
                                r.point.position, r.generation };
    for (unsigned i = 0; i < sizeof fields / sizeof fields[0]; ++i)
        h = (h ^ fields[i]) * 16777619u;
    return h;
}

static int resume_valid(ResumePoint p)
{
    return p.card && p.track && p.position && p.position < p.duration;
}

/* Snapshot before the shutdown routine pauses the decoder. Always replace
 * the old record, even on pause. Generation must match this shutdown only. */
ResumeRecord resume_capture(ResumePoint p, uint32_t generation, int enabled,
                            unsigned play_state, unsigned decoder_state)
{
    ResumeRecord r = {0};
    if (enabled && generation && !play_state && !decoder_state && resume_valid(p)) {
        r.point = p;
        r.generation = generation;
        r.check = resume_check(r);
    }
    return r;
}
#endif
