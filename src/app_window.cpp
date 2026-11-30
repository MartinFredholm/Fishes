#include "app_window.h"

#include "raylib.h"

#ifdef __APPLE__
#include "native_fullscreen.h"
#endif

constexpr int MAIN_MONITOR = 0;

ScreenSize mainMonitorSize() {
    return {(float)GetMonitorWidth(MAIN_MONITOR),
            (float)GetMonitorHeight(MAIN_MONITOR)};
}

void openFullscreenWindow(const char *title, int startup_width,
                          int startup_height) {
    SetConfigFlags(FLAG_WINDOW_HIGHDPI | FLAG_MSAA_4X_HINT |
                   FLAG_WINDOW_RESIZABLE);
    InitWindow(startup_width, startup_height, title);
    Vector2 monitor = GetMonitorPosition(MAIN_MONITOR);
    ScreenSize screen = mainMonitorSize();
    SetWindowPosition((int)monitor.x + ((int)screen.width - startup_width) / 2,
                      (int)monitor.y +
                          ((int)screen.height - startup_height) / 2);
    SetTargetFPS(GetMonitorRefreshRate(MAIN_MONITOR));
#ifdef __APPLE__
    requestNativeFullscreen(GetWindowHandle());
#endif
}

static bool hasReachedFullscreen() {
#ifdef __APPLE__
    return hasEnteredNativeFullscreen();
#else
    return true;
#endif
}

static void renewFullscreenRequestIfCancelled() {
#ifdef __APPLE__
    requestNativeFullscreen(GetWindowHandle());
#endif
}

bool waitForFullscreen(float timeout) {
    double start = GetTime();
    while (!WindowShouldClose()) {
        if (hasReachedFullscreen() || GetTime() - start > timeout)
            return true;
        renewFullscreenRequestIfCancelled();
        BeginDrawing();
        ClearBackground(BLACK);
        EndDrawing();
    }
    return false;
}

void updateCursor(CursorHider &hider, float hide_delay) {
    double now = GetTime();
    Vector2 delta = GetMouseDelta();
    if (delta.x != 0.0f || delta.y != 0.0f)
        hider.last_move_time = now;
    bool still = now - hider.last_move_time > hide_delay;
    if (still && !IsCursorHidden())
        HideCursor();
    else if (!still && IsCursorHidden())
        ShowCursor();
}
