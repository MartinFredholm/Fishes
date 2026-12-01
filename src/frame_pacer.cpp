#include "frame_pacer.h"

FramePacer startPacing(double frame_rate, double now) {
    return {1.0 / frame_rate, now};
}

bool takeFrameIfDue(FramePacer &pacer, double now) {
    if (now < pacer.next_frame_time)
        return false;
    // Deadlines advance by whole periods, so the 1 ms timer's rounding
    // doesn't lower the rate. A pacer that has fallen behind restarts from
    // now instead of drawing a burst to catch up.
    pacer.next_frame_time += pacer.period;
    if (pacer.next_frame_time <= now)
        pacer.next_frame_time = now + pacer.period;
    return true;
}
