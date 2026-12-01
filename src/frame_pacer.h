#pragma once

struct FramePacer {
    double period;          // [s]
    double next_frame_time; // [s]
};

FramePacer startPacing(double frame_rate /* [Hz] */, double now /* [s] */);

bool takeFrameIfDue(FramePacer &pacer, double now /* [s] */);
