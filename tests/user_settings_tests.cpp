#include "doctest/doctest.h"

#include "config.h"
#include "user_settings.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <sstream>
#include <string>
#include <vector>

namespace {

SettingsTable testTable() {
    SettingsTable table{};
    table[FISH_DENSITY] = {"fish_density", 4.0f, 2.0f, 16.0f, false,
                           "Fish per area [fish/m^2]"};
    table[FISH_CAP] = {"fish_cap", 600.0f, 50.0f, 5000.0f, true,
                       "Largest fish count"};
    table[SHARK_RATIO] = {"shark_ratio", 250.0f, 25.0f, 4000.0f, false,
                          "Fish per shark"};
    table[SEPARATION] = {"separation", 2.5f, 0.0f, 8.0f, false,
                         "Separation strength [m/s^2]"};
    table[COHESION] = {"cohesion", 0.75f, 0.0f, 6.0f, false,
                       "Cohesion strength [1/s^2]"};
    table[ALIGNMENT_TIME] = {"alignment_time", 0.5f, 0.25f, 4.0f, false,
                             "Alignment time [s]"};
    table[FISH_SIGHT_RANGE] = {"fish_sight_range", 1.25f, 0.5f, 2.0f, false,
                               "Fish sight range [m]"};
    table[COMFORT_RANGE] = {"comfort_range", 0.375f, 0.125f, 1.5f, false,
                            "Comfort range [m]"};
    table[FLEE_STRENGTH] = {"flee_strength", 5.0f, 1.0f, 9.0f, false,
                            "Flee strength [m/s^2]"};
    table[FLEE_RANGE] = {"flee_range", 2.0f, 0.5f, 7.0f, false,
                         "Flee range [m]"};
    table[CHASE_STRENGTH] = {"chase_strength", 6.0f, 2.0f, 7.5f, false,
                             "Chase strength [m/s^2]"};
    table[SHARK_SIGHT_RANGE] = {"shark_sight_range", 12.0f, 3.0f, 24.0f, false,
                                "Shark sight range [m]"};
    return table;
}

const SettingsTable TABLE = testTable();

std::vector<std::string> linesOf(const std::string &text) {
    std::vector<std::string> lines;
    std::istringstream stream(text);
    for (std::string line; std::getline(stream, line);)
        lines.push_back(line);
    return lines;
}

bool contains(const std::string &text, const std::string &part) {
    return text.find(part) != std::string::npos;
}

std::string numberText(float value) {
    std::ostringstream stream;
    stream << value;
    return stream.str();
}

} // namespace

TEST_CASE("the defaults text gives every setting at its default under a "
          "comment with its meaning, unit and range") {
    std::vector<std::string> lines = linesOf(defaultsText(TABLE));

    for (const SettingSpec &spec : TABLE) {
        CAPTURE(spec.key);
        std::string assignment =
            std::string(spec.key) + " = " + numberText(spec.default_value);
        auto line = std::find(lines.begin(), lines.end(), assignment);
        REQUIRE(line != lines.end());
        REQUIRE(line != lines.begin());
        const std::string &comment = *(line - 1);
        CHECK(comment.starts_with("#"));
        CHECK(contains(comment, spec.meaning_and_unit));
        CHECK(contains(comment, numberText(spec.minimum)));
        CHECK(contains(comment, numberText(spec.maximum)));
    }
}

TEST_CASE("the defaults text parses to the defaults with no warnings") {
    ParsedSettings parsed = parseSettings(defaultsText(TABLE), TABLE);

    for (int i = 0; i < SETTING_COUNT; ++i) {
        CAPTURE(TABLE[i].key);
        CHECK(parsed.values[i] == TABLE[i].default_value);
    }
    CHECK(parsed.warnings.empty());
}

namespace {

ParsedSettings parse(const std::string &text) {
    return parseSettings(text, TABLE);
}

SettingValues defaultsWith(Setting setting, float value) {
    SettingValues values = defaultValues(TABLE);
    values[setting] = value;
    return values;
}

} // namespace

TEST_CASE("comments, blank lines and whitespace around keys and values are "
          "ignored") {
    ParsedSettings parsed = parse("# a comment\n"
                                  "\n"
                                  "   \t\n"
                                  "  # an indented comment = 3\n"
                                  "\t separation \t=\t 3.5  \r\n"
                                  "cohesion=1.5\n");

    SettingValues expected = defaultsWith(SEPARATION, 3.5f);
    expected[COHESION] = 1.5f;
    CHECK(parsed.values == expected);
    CHECK(parsed.warnings.empty());
}

TEST_CASE("a missing key takes its default with no warning") {
    ParsedSettings parsed = parse("flee_range = 3\n");

    CHECK(parsed.values == defaultsWith(FLEE_RANGE, 3.0f));
    CHECK(parsed.warnings.empty());
}

TEST_CASE("an empty text gives the defaults with no warning") {
    ParsedSettings parsed = parse("");

    CHECK(parsed.values == defaultValues(TABLE));
    CHECK(parsed.warnings.empty());
}

TEST_CASE("an unknown key gives a warning naming it and changes nothing") {
    ParsedSettings parsed = parse("fish_speed = 2\n");

    CHECK(parsed.values == defaultValues(TABLE));
    REQUIRE(parsed.warnings.size() == 1);
    CHECK(contains(parsed.warnings[0], "fish_speed"));
}

TEST_CASE("a line without an equals sign gives a warning and changes nothing") {
    ParsedSettings parsed = parse("separation 3\n");

    CHECK(parsed.values == defaultValues(TABLE));
    REQUIRE(parsed.warnings.size() == 1);
    CHECK(contains(parsed.warnings[0], "separation 3"));
}

TEST_CASE("a value that doesn't parse takes its default and gives a warning "
          "naming the key, the value and the default") {
    for (const char *bad : {"lots", "", "3.5 m", "3,5", "nan", "inf"}) {
        CAPTURE(bad);
        ParsedSettings parsed =
            parse("flee_range = 4\nseparation = " + std::string(bad) + "\n");

        CHECK(parsed.values == defaultsWith(FLEE_RANGE, 4.0f));
        REQUIRE(parsed.warnings.size() == 1);
        const std::string &warning = parsed.warnings[0];
        CHECK(contains(warning, "separation"));
        CHECK(contains(warning, "\"" + std::string(bad) + "\""));
        CHECK(contains(warning, numberText(TABLE[SEPARATION].default_value)));
    }
}

TEST_CASE("a fish cap that isn't an integer takes its default and gives a "
          "warning") {
    for (const char *bad : {"700.5", "700.0", "7e2"}) {
        CAPTURE(bad);
        ParsedSettings parsed = parse("fish_cap = " + std::string(bad) + "\n");

        CHECK(parsed.values == defaultValues(TABLE));
        REQUIRE(parsed.warnings.size() == 1);
        CHECK(contains(parsed.warnings[0], "fish_cap"));
        CHECK(contains(parsed.warnings[0],
                       numberText(TABLE[FISH_CAP].default_value)));
    }
}

TEST_CASE("an integer fish cap is read as given") {
    ParsedSettings parsed = parse("fish_cap = 1234\n");

    CHECK(parsed.values == defaultsWith(FISH_CAP, 1234.0f));
    CHECK(parsed.warnings.empty());
}

TEST_CASE("a value outside its range takes the nearest bound and gives a "
          "warning naming the key, the value and the bound") {
    const SettingSpec &spec = TABLE[CHASE_STRENGTH];
    struct Case {
        float value;
        float bound;
    };
    for (Case c : {Case{spec.minimum - 1.5f, spec.minimum},
                   Case{spec.maximum + 1.5f, spec.maximum}}) {
        CAPTURE(c.value);
        ParsedSettings parsed = parse("chase_strength = " +
                                      numberText(c.value) + "\n");

        CHECK(parsed.values == defaultsWith(CHASE_STRENGTH, c.bound));
        REQUIRE(parsed.warnings.size() == 1);
        const std::string &warning = parsed.warnings[0];
        CHECK(contains(warning, "chase_strength"));
        CHECK(contains(warning, numberText(c.value)));
        CHECK(contains(warning, numberText(c.bound)));
    }
}

TEST_CASE("a fish cap outside its range takes the nearest bound") {
    const SettingSpec &spec = TABLE[FISH_CAP];
    for (float bound : {spec.minimum, spec.maximum}) {
        float outside = bound == spec.minimum ? bound - 1 : bound + 1;
        CAPTURE(outside);
        ParsedSettings parsed = parse("fish_cap = " + numberText(outside));

        CHECK(parsed.values == defaultsWith(FISH_CAP, bound));
        CHECK(parsed.warnings.size() == 1);
    }
}

TEST_CASE("values at the bounds are kept with no warning") {
    const SettingSpec &spec = TABLE[ALIGNMENT_TIME];
    for (float bound : {spec.minimum, spec.maximum}) {
        CAPTURE(bound);
        ParsedSettings parsed =
            parse("alignment_time = " + numberText(bound) + "\n");

        CHECK(parsed.values == defaultsWith(ALIGNMENT_TIME, bound));
        CHECK(parsed.warnings.empty());
    }
}

TEST_CASE("a repeated key uses the last value and gives one warning naming "
          "the key and that value") {
    ParsedSettings parsed = parse("comfort_range = 0.5\n"
                                  "flee_range = 3\n"
                                  "comfort_range = 0.75\n"
                                  "comfort_range = 1.25\n");

    SettingValues expected = defaultsWith(COMFORT_RANGE, 1.25f);
    expected[FLEE_RANGE] = 3.0f;
    CHECK(parsed.values == expected);
    REQUIRE(parsed.warnings.size() == 1);
    CHECK(contains(parsed.warnings[0], "comfort_range"));
    CHECK(contains(parsed.warnings[0], "1.25"));
}

TEST_CASE("a repeated key whose last value doesn't parse takes its default") {
    ParsedSettings parsed = parse("cohesion = 2\ncohesion = much\n");

    CHECK(parsed.values == defaultValues(TABLE));
    CHECK(parsed.warnings.size() == 2);
}

namespace {

SettingValues distinctValues() {
    SettingValues values{};
    for (int i = 0; i < SETTING_COUNT; ++i)
        values[i] = 1.5f + i;
    values[FISH_CAP] = 700.0f;
    values[SHARK_RATIO] = 300.0f;
    return values;
}

template <typename T> bool sameBytes(const T &a, const T &b) {
    return std::memcmp(&a, &b, sizeof(T)) == 0;
}

} // namespace

TEST_CASE("applying settings to the layout changes only the fish density, "
          "fish cap and shark ratio") {
    SettingValues values = distinctValues();
    LayoutParams base = {.default_scale = 0.04f,
                         .fish_density = 1.0f,
                         .fish_cap = 10,
                         .shark_ratio = 20};

    LayoutParams applied = applyToLayout(values, base);

    CHECK(applied.default_scale == base.default_scale);
    CHECK(applied.fish_density == values[FISH_DENSITY]);
    CHECK(applied.fish_cap == 700);
    CHECK(applied.shark_ratio == 300);
}

TEST_CASE("a non-integer shark ratio rounds to the nearest integer") {
    SettingValues values = distinctValues();
    LayoutParams base = {.default_scale = 0.04f,
                         .fish_density = 1.0f,
                         .fish_cap = 10,
                         .shark_ratio = 20};

    values[SHARK_RATIO] = 300.4f;
    CHECK(applyToLayout(values, base).shark_ratio == 300);
    values[SHARK_RATIO] = 300.6f;
    CHECK(applyToLayout(values, base).shark_ratio == 301);
}

TEST_CASE("applying settings changes only the parameters the settings name, "
          "and the shark sight range reaches hunting and steering") {
    SettingValues values = distinctValues();
    ParameterSet base{};

    ParameterSet expected = base;
    expected.fish_steering.w_separation = values[SEPARATION];
    expected.fish_steering.w_coherence = values[COHESION];
    expected.fish_steering.T_align = values[ALIGNMENT_TIME];
    expected.fish_steering.sight_range = values[FISH_SIGHT_RANGE];
    expected.fish_steering.comfort_range = values[COMFORT_RANGE];
    expected.fish_steering.w_flee = values[FLEE_STRENGTH];
    expected.fish_steering.flee_range = values[FLEE_RANGE];
    expected.shark_steering.w_chase = values[CHASE_STRENGTH];
    expected.shark_steering.sight_range = values[SHARK_SIGHT_RANGE];
    expected.shark_hunting.sight_range = values[SHARK_SIGHT_RANGE];

    CHECK(sameBytes(applyToParameters(values, base), expected));
}

TEST_CASE("the config's defaults text parses to the config's defaults with no "
          "warnings") {
    ParsedSettings parsed =
        parseSettings(defaultsText(USER_SETTINGS), USER_SETTINGS);

    CHECK(parsed.values == defaultValues(USER_SETTINGS));
    CHECK(parsed.warnings.empty());
}

TEST_CASE("review: every key in the table is read into its own setting") {
    std::string text;
    SettingValues expected = defaultValues(TABLE);
    for (int i = 0; i < SETTING_COUNT; ++i) {
        const SettingSpec &spec = TABLE[i];
        float inside = spec.integer
                           ? std::round((spec.minimum + spec.maximum) / 2)
                           : (spec.minimum + spec.maximum) / 2;
        expected[i] = inside;
        text += std::string(spec.key) + " = " + numberText(inside) + "\n";
    }

    ParsedSettings parsed = parse(text);

    CHECK(parsed.values == expected);
    CHECK(parsed.warnings.empty());
}

TEST_CASE("review: a repeated key whose last value is valid uses it after an "
          "earlier bad value") {
    ParsedSettings parsed = parse("cohesion = much\ncohesion = 2\n");

    CHECK(parsed.values == defaultsWith(COHESION, 2.0f));
    CHECK(parsed.warnings.size() == 2);
}

TEST_CASE("review: an unknown key with a bad value gives one warning") {
    ParsedSettings parsed = parse("fish_speed = lots\n");

    CHECK(parsed.values == defaultValues(TABLE));
    CHECK(parsed.warnings.size() == 1);
}

TEST_CASE("review: each warning is a single line") {
    ParsedSettings parsed = parse("fish_speed = 2\nseparation = x\n"
                                  "fish_cap = 1e9\nflee_range = 1\n"
                                  "flee_range = 2\nnonsense\n");

    CHECK(parsed.warnings.size() == 5);
    for (const std::string &warning : parsed.warnings) {
        CAPTURE(warning);
        CHECK(!warning.empty());
        CHECK(warning.find('\n') == std::string::npos);
    }
}

TEST_CASE("review: a fish cap integer too large to hold takes the nearest bound "
          "with one warning") {
    const SettingSpec &spec = TABLE[FISH_CAP];
    for (const char *huge : {"99999999999999999999999", "-99999999999999999999999"}) {
        CAPTURE(huge);
        ParsedSettings parsed = parse("fish_cap = " + std::string(huge) + "\n");

        float bound = huge[0] == '-' ? spec.minimum : spec.maximum;
        CHECK(parsed.values == defaultsWith(FISH_CAP, bound));
        CHECK(parsed.warnings.size() == 1);
    }
}

TEST_CASE("writing warnings puts each as a # warning: line at the top, in "
          "order") {
    std::string text = "# a comment\nfish_cap = 50000\n";
    std::vector<std::string> warnings = {"first problem", "second problem"};

    std::vector<std::string> lines = linesOf(withWarnings(text, warnings));

    REQUIRE(lines.size() >= 2);
    CHECK(lines[0] == "# warning: first problem");
    CHECK(lines[1] == "# warning: second problem");
}

TEST_CASE("writing warnings removes the previous warning lines") {
    std::string text = "# warning: old problem\n"
                       "# warning: another old problem\n"
                       "fish_cap = 50000\n";

    std::string written = withWarnings(text, {"new problem"});

    CHECK_FALSE(contains(written, "old problem"));
    CHECK(linesOf(written) ==
          std::vector<std::string>{"# warning: new problem",
                                   "fish_cap = 50000"});
}

TEST_CASE("writing warnings keeps every other line unchanged and in order") {
    std::string others = "# Fishes settings\n"
                         "\n"
                         "  fish_cap = 50000  \n"
                         "separation=3\r\n"
                         "# a note about # warning: in a comment\n"
                         "cohesion = 1";
    std::string text = "# warning: old problem\n" + others;

    std::string written = withWarnings(text, {"new problem"});

    CHECK(written == "# warning: new problem\n" + others);
}

TEST_CASE("writing the same warnings twice gives the same text as once") {
    std::vector<std::string> warnings = {"first problem", "second problem"};
    for (const std::string &text : std::vector<std::string>
         {"", "fish_cap = 50000\n", "# warning: old problem\nfish_cap = 1",
          defaultsText(TABLE)}) {
        CAPTURE(text);
        std::string once = withWarnings(text, warnings);

        CHECK(withWarnings(once, warnings) == once);
    }
}

TEST_CASE("writing no warnings removes the old warning lines") {
    std::string others = "# Fishes settings\nfish_cap = 500\n";
    std::string text = "# warning: old problem\n" + others;

    CHECK(withWarnings(text, {}) == others);
    CHECK(withWarnings(others, {}) == others);
}

TEST_CASE("review: writing warnings removes old warning lines anywhere, "
          "including a last line without a newline") {
    std::string text = "fish_cap = 500\n"
                       "# warning: in the middle\n"
                       "separation = 3\n"
                       "# warning: at the end";

    CHECK(withWarnings(text, {"new problem"}) ==
          "# warning: new problem\nfish_cap = 500\nseparation = 3\n");
}

TEST_CASE("review: settings text with warnings written parses like the "
          "original") {
    std::string text = "fish_cap = 50000\nseparation = abc\nfoo = 1\n";
    ParsedSettings original = parseSettings(text, TABLE);
    REQUIRE_FALSE(original.warnings.empty());

    ParsedSettings rewritten =
        parseSettings(withWarnings(text, original.warnings), TABLE);

    CHECK(rewritten.values == original.values);
    CHECK(rewritten.warnings == original.warnings);
}
