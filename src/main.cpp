#include "app_window.h"
#include "config.h"
#include "drawing.h"
#include "frame.h"
#include "raylib.h"
#include "screen_layout.h"
#include <algorithm>
#include <cstdio>

int main() {
    openFullscreenWindow("Fishes", STARTUP_WINDOW_WIDTH, STARTUP_WINDOW_HEIGHT);
    ScreenSize screen = mainMonitorSize();
    ScreenLayout layout = screenLayout(screen.width, screen.height, LAYOUT);
    std::printf("Screen %.0f x %.0f pt: scale %.4f m/pt, %d fish, %d sharks\n",
                screen.width, screen.height, layout.scale, layout.fish_count,
                layout.shark_count);

    if (!waitForFullscreen(FULLSCREEN_TIMEOUT)) {
        CloseWindow();
        return 0;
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
    CursorHider cursor = {GetTime()};

    while (!WindowShouldClose()) {
        updateCursor(cursor, CURSOR_HIDE_DELAY);
        float dt = std::min(GetFrameTime(), MAX_DT);
        stepFrame(state, DEFAULT_PARAMETERS, world, view, seabed, dt);
    }
    unloadSeabed(seabed);
    CloseWindow();
    return 0;
}
