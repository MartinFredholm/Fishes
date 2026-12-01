#include "settings_file.h"

#include <cstdio>
#include <fstream>
#include <optional>
#include <sstream>

namespace fs = std::filesystem;

namespace {

fs::path settingsPath(const fs::path &home) {
    return home / "Library" / "Application Support" / "Fishes" /
           "settings.txt";
}

void writeDefaults(const fs::path &path, const SettingsTable &table) {
    std::error_code error;
    fs::create_directories(path.parent_path(), error);
    std::ofstream file(path);
    file << defaultsText(table);
    file.close();
    if (error || !file)
        std::printf("Could not write %s, running on the defaults\n",
                    path.c_str());
    else
        std::printf("Wrote the default settings to %s\n", path.c_str());
}

std::optional<std::string> fileText(const fs::path &path) {
    std::ifstream file(path);
    if (!file)
        return std::nullopt;
    std::ostringstream text;
    text << file.rdbuf();
    if (file.bad())
        return std::nullopt;
    return text.str();
}

std::optional<std::string> existingFileText(const fs::path &path) {
    std::optional<std::string> text = fileText(path);
    if (!text)
        std::printf("Could not read %s, running on the defaults\n",
                    path.c_str());
    return text;
}

void writeWarnings(const fs::path &path, const std::string &text,
                   const std::vector<std::string> &warnings) {
    std::string updated = withWarnings(text, warnings);
    if (updated == text)
        return;
    std::ofstream file(path);
    file << updated;
    file.close();
    if (!file)
        std::printf("Could not write the warnings to %s\n", path.c_str());
}

} // namespace

ParsedSettings readUserSettings(const SettingsTable &table,
                                const fs::path &home) {
    ParsedSettings defaults = {defaultValues(table), {}};
    fs::path path = settingsPath(home);

    std::error_code error;
    if (!fs::exists(path, error)) {
        if (!error)
            writeDefaults(path, table);
        return defaults;
    }
    std::optional<std::string> text = existingFileText(path);
    if (!text)
        return defaults;
    ParsedSettings parsed = parseSettings(*text, table);
    writeWarnings(path, *text, parsed.warnings);
    return parsed;
}

ParsedSettings readUserSettingsReadOnly(const SettingsTable &table,
                                        const fs::path &home) {
    fs::path path = settingsPath(home);
    std::error_code error;
    std::optional<std::string> text;
    if (fs::exists(path, error))
        text = existingFileText(path);
    if (!text)
        return {defaultValues(table), {}};
    return parseSettings(*text, table);
}
