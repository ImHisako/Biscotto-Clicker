#pragma once

#include <filesystem>
#include <mutex>
#include <string>
#include <utility>
#include <vector>

namespace biscotto::clicksounds
{
    inline bool enabled = false;
    inline bool use_custom_output = false;
    inline int selected_device_ID = 0;

    inline std::string selected_device = "none";
    inline std::vector<std::string> audio_device_list = {};

    inline std::vector<std::string> sounds_list = {};

    // Each pair contains the mouse-down and mouse-up sound paths.
    using ClickSounds = std::pair<std::filesystem::path, std::filesystem::path>;
    inline std::vector<ClickSounds> selected_clicksounds;
    inline std::mutex selection_mutex;
    ClickSounds pick_click_sounds();

    inline int volume_percent = 50;
    inline bool randomize_volume = false;

    inline int volume_min = 25;
    inline int volume_max = 50;
}
