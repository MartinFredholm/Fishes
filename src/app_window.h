#pragma once

struct ScreenSize {
    float width;  // [pt]
    float height; // [pt]
};

struct CursorHider {
    double last_move_time; // [s]
};

ScreenSize mainMonitorSize();

void openFullscreenWindow(const char *title, int startup_width,
                          int startup_height);

bool waitForFullscreen(float timeout);

void updateCursor(CursorHider &hider, float hide_delay);
