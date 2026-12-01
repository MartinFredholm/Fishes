#include "app_window.h"
#include "config.h"
#include "drawing.h"
#include "frame.h"
#include "raylib.h"
#include "screen_layout.h"
#include "settings_file.h"
#include "user_settings.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

static std::vector<std::string>
warningOverlayLines(const std::vector<std::string> &warnings) {
    if (warnings.empty())
        return {};
    std::vector<std::string> lines = {
        "Settings warnings (also written to settings.txt):"};
    lines.insert(lines.end(), warnings.begin(), warnings.end());
    return lines;
}

static ParsedSettings readSettingsFromHome(const SettingsTable &table) {
    const char *home = std::getenv("HOME");
    if (!home)
        return {defaultValues(table), {}};
    return readUserSettings(table, home);
}

int main() {
    ParsedSettings settings = readSettingsFromHome(USER_SETTINGS);
    LayoutParams layout_params = applyToLayout(settings.values, LAYOUT);
    ParameterSet params =
        applyToParameters(settings.values, DEFAULT_PARAMETERS);

    openFullscreenWindow("Fishes", STARTUP_WINDOW_WIDTH, STARTUP_WINDOW_HEIGHT);
    SetWindowMinSize(MIN_WINDOW_WIDTH, MIN_WINDOW_HEIGHT);
    ScreenSize screen = mainMonitorSize();
    ScreenLayout layout =
        screenLayout(screen.width, screen.height, layout_params);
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
                        params, SPAWN_MARGIN, GRID_CELL_SIZE);
    CursorHider cursor = {GetTime()};
    std::vector<std::string> overlay_lines =
        warningOverlayLines(settings.warnings);
    double overlay_start = GetTime();

    while (!WindowShouldClose()) {
        updateCursor(cursor, CURSOR_HIDE_DELAY);
        if (IsWindowResized()) {
            view.window_width = GetScreenWidth();
            view.window_height = GetScreenHeight();
            world = worldForWindow((float)view.window_width,
                                   (float)view.window_height, layout.scale);
            resizeWorld(state, world, params, GRID_CELL_SIZE);
            unloadSeabed(seabed);
            seabed = loadSeabed(SEABED, view);
        }
        if (!overlay_lines.empty() &&
            GetTime() - overlay_start > WARNING_DISPLAY_TIME)
            overlay_lines.clear();
        float dt = std::min(GetFrameTime(), MAX_DT);
        stepFrame(state, params, world, view, seabed, overlay_lines, dt);
    }
    unloadSeabed(seabed);
    CloseWindow();
    return 0;
}
