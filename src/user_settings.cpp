#include "user_settings.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <optional>
#include <sstream>
#include <string_view>

namespace {

constexpr std::string_view WARNING_MARKER = "# warning:";

std::string numberText(float value) {
    constexpr int SHORTEST_PRECISION = 6;
    constexpr int ROUND_TRIP_PRECISION = 9;
    char buffer[32];
    for (int precision = SHORTEST_PRECISION;; ++precision) {
        std::snprintf(buffer, sizeof buffer, "%.*g", precision, value);
        if (precision == ROUND_TRIP_PRECISION ||
            std::strtof(buffer, nullptr) == value)
            return buffer;
    }
}

std::string_view trimmed(std::string_view text) {
    constexpr std::string_view WHITESPACE = " \t\r";
    size_t first = text.find_first_not_of(WHITESPACE);
    if (first == std::string_view::npos)
        return {};
    size_t last = text.find_last_not_of(WHITESPACE);
    return text.substr(first, last - first + 1);
}

std::optional<int> settingIndex(std::string_view key,
                                const SettingsTable &table) {
    for (int i = 0; i < SETTING_COUNT; ++i)
        if (key == table[i].key)
            return i;
    return std::nullopt;
}

std::optional<float> parsedValue(const std::string &text, bool integer) {
    const char *begin = text.c_str();
    char *end = nullptr;
    float parsed = integer ? (float)std::strtol(begin, &end, 10)
                           : std::strtof(begin, &end);
    if (text.empty() || end != begin + text.size() || !std::isfinite(parsed))
        return std::nullopt;
    return parsed;
}

float correctedValue(const std::string &value_text, const SettingSpec &spec,
                     std::vector<std::string> &warnings) {
    std::string key = spec.key;
    std::optional<float> value = parsedValue(value_text, spec.integer);
    if (!value) {
        warnings.push_back(key + ": \"" + value_text + "\" is not " +
                           (spec.integer ? "an integer" : "a number") +
                           ", using the default " +
                           numberText(spec.default_value));
        return spec.default_value;
    }
    float bounded = std::clamp(*value, spec.minimum, spec.maximum);
    if (bounded != *value)
        warnings.push_back(key + ": " + value_text + " is " +
                           (bounded == spec.minimum ? "below the minimum"
                                                    : "above the maximum") +
                           ", using " + numberText(bounded));
    return bounded;
}

} // namespace

SettingValues defaultValues(const SettingsTable &table) {
    SettingValues values;
    for (int i = 0; i < SETTING_COUNT; ++i)
        values[i] = table[i].default_value;
    return values;
}

std::string defaultsText(const SettingsTable &table) {
    std::string text =
        "# Fishes settings, read at startup. Changes take effect at the next "
        "start.\n"
        "# Lines starting with # are comments. A setting that is left out "
        "takes its default.\n";
    for (const SettingSpec &spec : table) {
        text += "\n# " + std::string(spec.meaning_and_unit) + ", " +
                numberText(spec.minimum) + " to " + numberText(spec.maximum) +
                ".\n";
        text += std::string(spec.key) + " = " +
                numberText(spec.default_value) + "\n";
    }
    return text;
}

ParsedSettings parseSettings(const std::string &text,
                             const SettingsTable &table) {
    ParsedSettings parsed = {defaultValues(table), {}};
    std::array<int, SETTING_COUNT> times_set{};
    std::istringstream stream(text);
    for (std::string raw_line; std::getline(stream, raw_line);) {
        std::string_view line = trimmed(raw_line);
        if (line.empty() || line.starts_with('#'))
            continue;
        size_t equals = line.find('=');
        if (equals == std::string_view::npos) {
            parsed.warnings.push_back("\"" + std::string(line) +
                                      "\" is not key = value, ignored it");
            continue;
        }
        std::string key(trimmed(line.substr(0, equals)));
        std::optional<int> index = settingIndex(key, table);
        if (!index) {
            parsed.warnings.push_back(key + ": unknown key, ignored it");
            continue;
        }
        parsed.values[*index] =
            correctedValue(std::string(trimmed(line.substr(equals + 1))),
                           table[*index], parsed.warnings);
        ++times_set[*index];
    }
    for (int i = 0; i < SETTING_COUNT; ++i)
        if (times_set[i] > 1)
            parsed.warnings.push_back(
                std::string(table[i].key) + ": set " +
                std::to_string(times_set[i]) + " times, using the last value " +
                numberText(parsed.values[i]));
    return parsed;
}

std::string withWarnings(const std::string &text,
                         const std::vector<std::string> &warnings) {
    std::string result;
    for (const std::string &warning : warnings)
        result += std::string(WARNING_MARKER) + " " + warning + "\n";
    for (size_t start = 0; start < text.size();) {
        size_t end = std::min(text.find('\n', start), text.size() - 1) + 1;
        std::string_view line(text.data() + start, end - start);
        if (!line.starts_with(WARNING_MARKER))
            result += line;
        start = end;
    }
    return result;
}

LayoutParams applyToLayout(const SettingValues &values, LayoutParams layout) {
    layout.fish_density = values[FISH_DENSITY];
    layout.fish_cap = (int)std::lround(values[FISH_CAP]);
    layout.shark_ratio = (int)std::lround(values[SHARK_RATIO]);
    return layout;
}

ParameterSet applyToParameters(const SettingValues &values,
                               ParameterSet params) {
    FishSteeringParams &fish = params.fish_steering;
    fish.w_separation = values[SEPARATION];
    fish.w_coherence = values[COHESION];
    fish.T_align = values[ALIGNMENT_TIME];
    fish.sight_range = values[FISH_SIGHT_RANGE];
    fish.comfort_range = values[COMFORT_RANGE];
    fish.w_flee = values[FLEE_STRENGTH];
    fish.flee_range = values[FLEE_RANGE];
    params.shark_steering.w_chase = values[CHASE_STRENGTH];
    params.shark_steering.sight_range = values[SHARK_SIGHT_RANGE];
    params.shark_hunting.sight_range = values[SHARK_SIGHT_RANGE];
    return params;
}
