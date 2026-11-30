#pragma once

#include "parameter_set.h"
#include "screen_layout.h"
#include <array>
#include <string>
#include <vector>

enum Setting {
    FISH_DENSITY,
    FISH_CAP,
    SHARK_RATIO,
    SEPARATION,
    COHESION,
    ALIGNMENT_TIME,
    FISH_SIGHT_RANGE,
    COMFORT_RANGE,
    FLEE_STRENGTH,
    FLEE_RANGE,
    CHASE_STRENGTH,
    SHARK_SIGHT_RANGE,
    SETTING_COUNT
};

struct SettingSpec {
    const char *key;
    float default_value;
    float minimum;
    float maximum;
    bool integer;
    const char *meaning_and_unit;
};

using SettingsTable = std::array<SettingSpec, SETTING_COUNT>;
using SettingValues = std::array<float, SETTING_COUNT>;

struct ParsedSettings {
    SettingValues values;
    std::vector<std::string> warnings;
};

SettingValues defaultValues(const SettingsTable &table);

std::string defaultsText(const SettingsTable &table);

ParsedSettings parseSettings(const std::string &text,
                             const SettingsTable &table);

std::string withWarnings(const std::string &text,
                         const std::vector<std::string> &warnings);

LayoutParams applyToLayout(const SettingValues &values, LayoutParams layout);

ParameterSet applyToParameters(const SettingValues &values,
                               ParameterSet params);
