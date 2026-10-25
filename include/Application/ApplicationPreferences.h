#pragma once

#include <filesystem>
#include <optional>
#include <string>

namespace Application
{
struct ApplicationPreferences
{
    std::optional<std::filesystem::path> ffmpegExecutable;
    auto operator<=>(const ApplicationPreferences&) const = default;
};

class ApplicationPreferencesStore
{
public:
    [[nodiscard]] static bool Load(const std::filesystem::path& path,
        ApplicationPreferences& result, std::string& diagnostic);
    [[nodiscard]] static bool Save(const std::filesystem::path& path,
        const ApplicationPreferences& value, std::string& diagnostic);
};
}
