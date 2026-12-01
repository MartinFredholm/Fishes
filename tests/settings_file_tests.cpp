#include "doctest/doctest.h"

#include "settings_file.h"
#include "user_settings.h"
#include <filesystem>
#include <fstream>
#include <random>
#include <sstream>
#include <string>

namespace fs = std::filesystem;

namespace {

SettingsTable testTable() {
    SettingsTable table{};
    table[FISH_DENSITY] = {"fish_density", 3.0f, 1.0f, 12.0f, false,
                           "Fish per area [fish/m^2]"};
    table[FISH_CAP] = {"fish_cap", 700.0f, 40.0f, 6000.0f, true,
                       "Largest fish count"};
    table[SHARK_RATIO] = {"shark_ratio", 300.0f, 20.0f, 3000.0f, false,
                          "Fish per shark"};
    table[SEPARATION] = {"separation", 2.0f, 0.0f, 7.0f, false,
                         "Separation strength [m/s^2]"};
    table[COHESION] = {"cohesion", 0.5f, 0.0f, 5.0f, false,
                       "Cohesion strength [1/s^2]"};
    table[ALIGNMENT_TIME] = {"alignment_time", 0.75f, 0.25f, 3.0f, false,
                             "Alignment time [s]"};
    table[FISH_SIGHT_RANGE] = {"fish_sight_range", 1.5f, 0.5f, 2.5f, false,
                               "Fish sight range [m]"};
    table[COMFORT_RANGE] = {"comfort_range", 0.25f, 0.125f, 1.0f, false,
                            "Comfort range [m]"};
    table[FLEE_STRENGTH] = {"flee_strength", 4.0f, 1.0f, 8.0f, false,
                            "Flee strength [m/s^2]"};
    table[FLEE_RANGE] = {"flee_range", 2.5f, 0.5f, 6.0f, false,
                         "Flee range [m]"};
    table[CHASE_STRENGTH] = {"chase_strength", 5.0f, 2.0f, 8.0f, false,
                             "Chase strength [m/s^2]"};
    table[SHARK_SIGHT_RANGE] = {"shark_sight_range", 10.0f, 3.0f, 20.0f,
                                false, "Shark sight range [m]"};
    return table;
}

const SettingsTable TABLE = testTable();

const std::string BAD_VALUES_TEXT = "fish_cap = many\n"
                                    "flee_strength = 100\n"
                                    "cohesion = 1.5\n";

struct TemporaryHome {
    fs::path path;

    TemporaryHome()
        : path(fs::temp_directory_path() /
               ("fishes_settings_test_" +
                std::to_string(std::random_device{}()))) {
        fs::create_directories(path);
    }
    ~TemporaryHome() {
        std::error_code ignored;
        fs::remove_all(path, ignored);
    }
};

fs::path settingsFileUnder(const fs::path &home) {
    return home / "Library" / "Application Support" / "Fishes" /
           "settings.txt";
}

void writeFile(const fs::path &path, const std::string &text) {
    fs::create_directories(path.parent_path());
    std::ofstream(path) << text;
}

std::string fileText(const fs::path &path) {
    std::ifstream file(path);
    std::ostringstream text;
    text << file.rdbuf();
    return text.str();
}

} // namespace

TEST_CASE("the app's reading writes the defaults under the given home when "
          "the file is missing") {
    TemporaryHome home;

    ParsedSettings parsed = readUserSettings(TABLE, home.path);

    CHECK(parsed.values == defaultValues(TABLE));
    CHECK(parsed.warnings.empty());
    fs::path path = settingsFileUnder(home.path);
    REQUIRE(fs::exists(path));
    CHECK(fileText(path) == defaultsText(TABLE));
}

TEST_CASE("the app's reading returns the warnings and writes them into the "
          "file") {
    TemporaryHome home;
    fs::path path = settingsFileUnder(home.path);
    writeFile(path, BAD_VALUES_TEXT);

    ParsedSettings parsed = readUserSettings(TABLE, home.path);

    ParsedSettings expected = parseSettings(BAD_VALUES_TEXT, TABLE);
    REQUIRE_FALSE(expected.warnings.empty());
    CHECK(parsed.values == expected.values);
    CHECK(parsed.warnings == expected.warnings);
    CHECK(fileText(path) == withWarnings(BAD_VALUES_TEXT, expected.warnings));
}

TEST_CASE("the read-only reading reads the file under the given home") {
    TemporaryHome home;
    const SettingSpec &cap = TABLE[FISH_CAP];
    float valid_cap = cap.minimum + 1.0f;
    REQUIRE(valid_cap != cap.default_value);
    writeFile(settingsFileUnder(home.path),
              std::string(cap.key) + " = " +
                  std::to_string((int)valid_cap) + "\n");

    ParsedSettings parsed = readUserSettingsReadOnly(TABLE, home.path);

    CHECK(parsed.values[FISH_CAP] == valid_cap);
    CHECK(parsed.warnings.empty());
}

TEST_CASE("the read-only reading of a missing file returns the defaults and "
          "creates nothing") {
    TemporaryHome home;

    ParsedSettings parsed = readUserSettingsReadOnly(TABLE, home.path);

    CHECK(parsed.values == defaultValues(TABLE));
    CHECK(parsed.warnings.empty());
    CHECK(fs::is_empty(home.path));
}

TEST_CASE("the read-only reading of bad values returns the warnings and "
          "leaves the file unchanged") {
    TemporaryHome home;
    fs::path path = settingsFileUnder(home.path);
    writeFile(path, BAD_VALUES_TEXT);
    fs::file_time_type an_hour_ago =
        fs::last_write_time(path) - std::chrono::hours(1);
    fs::last_write_time(path, an_hour_ago);

    ParsedSettings parsed = readUserSettingsReadOnly(TABLE, home.path);

    ParsedSettings expected = parseSettings(BAD_VALUES_TEXT, TABLE);
    REQUIRE_FALSE(expected.warnings.empty());
    CHECK(parsed.values == expected.values);
    CHECK(parsed.warnings == expected.warnings);
    CHECK(fileText(path) == BAD_VALUES_TEXT);
    CHECK(fs::last_write_time(path) == an_hour_ago);
}
