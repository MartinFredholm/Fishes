#include "app_window.h"
#include "config.h"
#include "drawing.h"
#include "frame.h"
#include "raylib.h"
#include "screen_layout.h"
#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

constexpr int WARM_UP_FRAMES = 20;
constexpr int TIMED_FRAMES = 700;

int main() {
    openFullscreenWindow("Fishes frame probe", STARTUP_WINDOW_WIDTH,
                         STARTUP_WINDOW_HEIGHT);
    SetTargetFPS(0);
    ScreenSize screen = mainMonitorSize();
    ScreenLayout layout = screenLayout(
        screen.width, screen.height,
        layoutReachingFishCap(screen.width, screen.height, LAYOUT));

    if (!waitForFullscreen(FULLSCREEN_TIMEOUT)) {
        CloseWindow();
        return 1;
    }

    ViewParams view = {.window_width = GetScreenWidth(),
                       .window_height = GetScreenHeight(),
                       .meters_per_pixel = layout.scale};
    World world = worldForWindow((float)view.window_width,
                                 (float)view.window_height, layout.scale);
    Seabed seabed = loadSeabed(SEABED, view);
    SimulationState state =
        spawnSimulation(world, layout.fish_count, layout.shark_count,
                        DEFAULT_PARAMETERS, SPAWN_MARGIN, GRID_CELL_SIZE);
    const std::vector<std::string> no_overlay;

    double timing_start = 0.0;
    int frame = 0;
    for (; frame < WARM_UP_FRAMES + TIMED_FRAMES && !WindowShouldClose();
         ++frame) {
        if (frame == WARM_UP_FRAMES)
            timing_start = GetTime();
        float dt = std::min(GetFrameTime(), MAX_DT);
        stepFrame(state, DEFAULT_PARAMETERS, world, view, seabed, no_overlay,
                  dt);
    }
    double timing_end = GetTime();
    unloadSeabed(seabed);
    CloseWindow();

    if (frame < WARM_UP_FRAMES + TIMED_FRAMES) {
        std::fprintf(stderr, "Window closed before %d frames were timed\n",
                     TIMED_FRAMES);
        return 1;
    }
    double mean_frame_time = (timing_end - timing_start) / TIMED_FRAMES; // [s]
    std::printf("%zu fish, %zu sharks, mean frame time %.2f ms over %d "
                "frames\n",
                state.fish.size(), state.sharks.size(),
                1000.0 * mean_frame_time, TIMED_FRAMES);
    return 0;
}
