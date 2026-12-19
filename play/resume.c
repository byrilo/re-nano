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
typedef struct {
    unsigned enabled, normal_boot, usb_absent, headphones_connected;
    unsigned user_input, paused, record_erased;
} ResumeBoot;

/* Call once after stock restores the paused track and position. All positive
 * confirmations must be explicit, including durable invalidation of the saved
 * record. Never wait for headphones or USB removal to start music later. */
int resume_take(ResumeRecord *record, uint32_t generation, ResumePoint restored,
                ResumeBoot b)
{
    ResumeRecord r = *record;
    *record = (ResumeRecord){0};
    return b.enabled == 1 && b.normal_boot == 1 && b.usb_absent == 1 &&
           b.headphones_connected == 1 && !b.user_input && b.paused == 1 &&
           b.record_erased == 1 && generation && generation == r.generation &&
           r.check == resume_check(r) && resume_valid(r.point) &&
           r.point.card == restored.card && r.point.track == restored.track &&
           r.point.duration == restored.duration && r.point.position == restored.position;
}
#endif
