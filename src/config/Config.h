#pragma once

#include <filesystem>
#include <vector>

namespace biscotto::config
{
    bool load_profile(const std::filesystem::path& path);
    bool save_profile(const std::filesystem::path& path);
    std::vector<std::filesystem::path> list_profiles(const std::filesystem::path& directory);
    std::filesystem::path profile_path(const std::filesystem::path& directory,
                                       const std::filesystem::path& name);
}
