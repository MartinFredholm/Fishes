#pragma once

#include "user_settings.h"
#include <filesystem>

ParsedSettings readUserSettings(const SettingsTable &table,
                                const std::filesystem::path &home);

ParsedSettings readUserSettingsReadOnly(const SettingsTable &table,
                                        const std::filesystem::path &home);
