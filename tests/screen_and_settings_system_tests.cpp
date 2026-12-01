#include "doctest/doctest.h"

#include "screen_layout.h"
#include "settings_file.h"
#include "simulation.h"
#include "raymath.h"
#include "test_support.h"
#include "user_settings.h"
#include <cmath>
#include <filesystem>
#include <fstream>
#include <random>
#include <string>
#include <vector>

namespace {

SettingsTable systemTable() {
    SettingsTable table{};
    table[FISH_DENSITY] = {"fish_density", 2.0f, 0.5f, 12.0f, false, "d"};
    table[FISH_CAP] = {"fish_cap", 800.0f, 40.0f, 4000.0f, true, "c"};
    table[SHARK_RATIO] = {"shark_ratio", 200.0f, 20.0f, 3000.0f, false, "r"};
    table[SEPARATION] = {"separation", 2.0f, 0.0f, 8.0f, false, "s"};
    table[COHESION] = {"cohesion", 1.0f, 0.0f, 8.0f, false, "c"};
    table[ALIGNMENT_TIME] = {"alignment_time", 0.5f, 0.1f, 4.0f, false, "a"};
    table[FISH_SIGHT_RANGE] = {"fish_sight_range", 1.0f, 0.2f, 2.5f, false,
                               "f"};
    table[COMFORT_RANGE] = {"comfort_range", 0.4f, 0.1f, 1.5f, false, "c"};
    table[FLEE_STRENGTH] = {"flee_strength", 4.0f, 0.0f, 9.0f, false, "f"};
    table[FLEE_RANGE] = {"flee_range", 3.0f, 0.0f, 8.0f, false, "f"};
    table[CHASE_STRENGTH] = {"chase_strength", 4.0f, 0.0f, 9.0f, false, "c"};
    table[SHARK_SIGHT_RANGE] = {"shark_sight_range", 4.0f, 1.0f, 15.0f, false,
                                "s"};
    return table;
}

const SettingsTable TABLE = systemTable();

constexpr LayoutParams BASE_LAYOUT = {.default_scale = 0.04f,
                                      .fish_density = 1.0f,
                                      .fish_cap = 10,
                                      .shark_ratio = 20};

constexpr MotionParams SYSTEM_FISH_MOTION = {.v_min = 0.4f,
                                             .v_cruise = 0.6f,
                                             .v_max = 1.5f,
                                             .r_max = 6.0f,
                                             .T_v = 0.12f,
                                             .T_r = 0.08f,
                                             .K_phi = 5.0f,
                                             .tau = 0.3f,
                                             .wall_clearance = 0.15f};

constexpr float ASPECT = 16.0f / 10.0f;
constexpr float RELATIVE_TOLERANCE = 1e-3f;

float capPointArea(const LayoutParams &params) {
    return params.fish_cap /
           (params.fish_density * params.default_scale * params.default_scale);
}

ScreenLayout layoutForArea(float area, const LayoutParams &params) {
    float height = std::sqrt(area / ASPECT);
    return screenLayout(ASPECT * height, height, params);
}

LayoutParams layoutFromText(const std::string &text) {
    return applyToLayout(parseSettings(text, TABLE).values, BASE_LAYOUT);
}

} // namespace

TEST_CASE("system: the fish density, fish cap and shark ratio in the settings "
          "text set the counts and world the layout gives") {
    constexpr float DENSITY = 3.0f;
    constexpr int CAP = 1200;
    constexpr int RATIO = 500;
    LayoutParams params = layoutFromText(
        "fish_density = 3\nfish_cap = 1200\nshark_ratio = 500\n");

    ScreenLayout above = layoutForArea(4.0f * capPointArea(params), params);
    CHECK(above.fish_count == CAP);
    CHECK(above.shark_count == (CAP + RATIO - 1) / RATIO);
    CHECK(std::fabs(above.world.width * above.world.height - CAP / DENSITY) /
              (CAP / DENSITY) <
          RELATIVE_TOLERANCE);
    CHECK(above.scale < BASE_LAYOUT.default_scale);

    float below_area = 0.5f * capPointArea(params);
    ScreenLayout below = layoutForArea(below_area, params);
    float world_area =
        below_area * BASE_LAYOUT.default_scale * BASE_LAYOUT.default_scale;
    CHECK(below.scale == BASE_LAYOUT.default_scale);
    CHECK(below.fish_count == std::lround(world_area * DENSITY));
    CHECK(below.shark_count == (below.fish_count + RATIO - 1) / RATIO);
}

TEST_CASE("system: a fish cap above its range in the settings text caps the "
          "layout's fish count at the range's maximum") {
    LayoutParams params = layoutFromText("fish_cap = 999999\n");
    int maximum = (int)TABLE[FISH_CAP].maximum;

    ScreenLayout layout = layoutForArea(4.0f * capPointArea(params), params);

    CHECK(layout.fish_count == maximum);
}

TEST_CASE("system: the shark sight range in the settings text decides which "
          "fish a shark targets") {
    constexpr float NEW_SIGHT_RANGE = 9.0f;
    REQUIRE(NEW_SIGHT_RANGE > TABLE[SHARK_SIGHT_RANGE].default_value);
    REQUIRE(NEW_SIGHT_RANGE <= TABLE[SHARK_SIGHT_RANGE].maximum);
    SettingValues values =
        parseSettings("shark_sight_range = 9\n", TABLE).values;
    ParameterSet base{};
    base.shark_hunting.sight_range = TABLE[SHARK_SIGHT_RANGE].default_value;
    base.shark_steering.sight_range = TABLE[SHARK_SIGHT_RANGE].default_value;
    ParameterSet applied = applyToParameters(values, base);
    CHECK(applied.shark_steering.sight_range ==
          applied.shark_hunting.sight_range);

    constexpr World WORLD = {30.0f, 20.0f};
    constexpr float CELL_SIZE = 1.0f;
    Vector2 nose = {5.0f, 10.0f};
    float between = 0.5f * (TABLE[SHARK_SIGHT_RANGE].default_value +
                            NEW_SIGHT_RANGE);
    Fish fish{};
    fish.kin = kinAt(nose + Vector2{between, 0.0f}, 0.0f, 0.5f);
    std::vector<Fish> shoal = {fish};
    Shark shark{};
    shark.kin = kinAt(nose, 0.0f, 1.0f);
    std::vector<Shark> sharks = {shark};
    Grid grid(WORLD, CELL_SIZE);
    grid.build(shoal);

    CHECK(sharkGetTarget(0, sharks, shoal, grid, base.shark_hunting).index ==
          -1);
    CHECK(sharkGetTarget(0, sharks, shoal, grid, applied.shark_hunting).index ==
          0);
}

TEST_CASE("system: after the window shrinks, keep inside puts every fish and "
          "shark inside the window's world at the startup scale, and the "
          "counts stay") {
    LayoutParams params = BASE_LAYOUT;
    params.fish_density = 2.0f;
    params.fish_cap = 400;
    params.shark_ratio = 150;
    float screen_width = 1600.0f, screen_height = 1000.0f;
    ScreenLayout layout = screenLayout(screen_width, screen_height, params);
    REQUIRE(layout.shark_count > 0);

    constexpr int GRID_SIDE = 20;
    std::vector<Fish> fish;
    std::vector<Shark> sharks;
    for (int i = 0; i < layout.fish_count; ++i) {
        Vector2 pos = {layout.world.width * ((i % GRID_SIDE) + 0.5f) / GRID_SIDE,
                       layout.world.height *
                           (((i / GRID_SIDE) % GRID_SIDE) + 0.5f) / GRID_SIDE};
        Fish f{};
        f.kin = kinAt(pos, 0.3f, 0.5f);
        fish.push_back(f);
    }
    for (int i = 0; i < layout.shark_count; ++i) {
        Shark s{};
        s.kin = kinAt({layout.world.width * (i + 0.5f) / layout.shark_count,
                       layout.world.height * 0.9f},
                      1.0f, 1.0f);
        s.body = seedSharkBody(s.kin, bodyParams(0.1f));
        sharks.push_back(s);
    }

    float window_width = 0.5f * screen_width, window_height = 0.6f * screen_height;
    World window_world = worldForWindow(window_width, window_height, layout.scale);
    CHECK(window_world.width == doctest::Approx(window_width * layout.scale));
    CHECK(window_world.height == doctest::Approx(window_height * layout.scale));

    keepInside(window_world, fish, sharks, SYSTEM_FISH_MOTION, SHARK_PARAMS);

    CHECK((int)fish.size() == layout.fish_count);
    CHECK((int)sharks.size() == layout.shark_count);
    for (const Fish &f : fish) {
        float c = SYSTEM_FISH_MOTION.wall_clearance;
        CHECK(f.kin.pos.x >= c);
        CHECK(f.kin.pos.x <= window_world.width - c);
        CHECK(f.kin.pos.y >= c);
        CHECK(f.kin.pos.y <= window_world.height - c);
    }
    for (const Shark &s : sharks) {
        float c = SHARK_PARAMS.wall_clearance;
        CHECK(s.kin.pos.x >= c);
        CHECK(s.kin.pos.x <= window_world.width - c);
        CHECK(s.kin.pos.y >= c);
        CHECK(s.kin.pos.y <= window_world.height - c);
    }
}

namespace {

struct SystemTemporaryHome {
    std::filesystem::path path;

    SystemTemporaryHome()
        : path(std::filesystem::temp_directory_path() /
               ("fishes_system_test_" +
                std::to_string(std::random_device{}()))) {
        std::filesystem::create_directories(path);
    }
    ~SystemTemporaryHome() {
        std::error_code ignored;
        std::filesystem::remove_all(path, ignored);
    }
};

std::filesystem::path settingsFileUnderHome(const std::filesystem::path &home) {
    return home / "Library" / "Application Support" / "Fishes" /
           "settings.txt";
}

void checkSameLayout(const ScreenLayout &a, const ScreenLayout &b) {
    CHECK(a.scale == b.scale);
    CHECK(a.world.width == b.world.width);
    CHECK(a.world.height == b.world.height);
    CHECK(a.fish_count == b.fish_count);
    CHECK(a.shark_count == b.shark_count);
}

} // namespace

TEST_CASE("system: the saver reads the file the app wrote its warnings into "
          "and gets the app's values, warnings and layouts") {
    const std::string bad_text = "fish_density = 3\n"
                                 "fish_cap = 999999\n"
                                 "shark_ratio = lots\n";
    SystemTemporaryHome home;
    std::filesystem::path path = settingsFileUnderHome(home.path);
    std::filesystem::create_directories(path.parent_path());
    std::ofstream(path) << bad_text;

    ParsedSettings app = readUserSettings(TABLE, home.path);
    ParsedSettings saver = readUserSettingsReadOnly(TABLE, home.path);

    ParsedSettings expected = parseSettings(bad_text, TABLE);
    REQUIRE_FALSE(expected.warnings.empty());
    CHECK(app.values == expected.values);
    CHECK(saver.values == app.values);
    CHECK(saver.warnings == app.warnings);

    LayoutParams app_layout = applyToLayout(app.values, BASE_LAYOUT);
    LayoutParams saver_layout = applyToLayout(saver.values, BASE_LAYOUT);
    float main_height = std::sqrt(4.0f * capPointArea(app_layout) / ASPECT);
    float main_width = ASPECT * main_height;
    ScreenLayout app_screen = screenLayout(main_width, main_height, app_layout);
    checkSameLayout(screenLayout(main_width, main_height, saver_layout),
                    app_screen);
    CHECK(app_screen.fish_count == (int)TABLE[FISH_CAP].maximum);

    ScreenLayout thumbnail =
        thumbnailLayout(main_width, main_height, 143.0f, 80.0f, saver_layout);
    CHECK(thumbnail.fish_count == app_screen.fish_count);
    CHECK(thumbnail.shark_count == app_screen.shark_count);
}

TEST_CASE("system: the saver reads the defaults file the app wrote and gets "
          "the defaults, without warnings") {
    SystemTemporaryHome home;
    readUserSettings(TABLE, home.path);
    REQUIRE(std::filesystem::exists(settingsFileUnderHome(home.path)));

    ParsedSettings saver = readUserSettingsReadOnly(TABLE, home.path);

    CHECK(saver.values == defaultValues(TABLE));
    CHECK(saver.warnings.empty());
}
