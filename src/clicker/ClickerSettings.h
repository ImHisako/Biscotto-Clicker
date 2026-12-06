#pragma once

#include <atomic>
#include <string>
#include <vector>

namespace biscotto
{
    namespace clicker {
        enum TimingMode
        {
            randomizations = 0,
            extra_randomizations = 1,
            no_randomizations = 2,
        };
        inline constexpr const char* randomization_options[]{
            "Randomizations", "Extra Randomizations", "No Randomizations",
        };
        inline constexpr bool default_allow_visible_cursor = true;

        namespace r {
            inline bool right_enabled = false;
            inline bool right_inventory = default_allow_visible_cursor;
            inline bool right_only_inventory = false;
            inline int right_mincps = 10;
            inline int right_maxcps = 15;
            inline int right_keycode = 0;
            inline std::string right_key = "none";
            inline int right_selected_enable_option = 0;
            inline int randomization_mode = randomizations;
            constexpr const char* right_enable_options[] = { "Toggle to Enable", "Hold to Click", "Toggle to Click" };
        }

        inline bool one_slider              = false;
        inline bool higher_cps              = false;
        inline bool enabled                 = false;
        inline std::atomic_bool cursor_visible{false};
        inline bool blatant_mode            = false;
        inline bool inventory               = default_allow_visible_cursor;
        inline bool slot_whitelist          = false;
        inline bool rmb_lock                = false;
        inline bool use_recorded_delays     = false;

        inline int cps                      = 10;
        inline int mincps                   = 10;
        inline int maxcps                   = 15;
        inline int keycode                  = 0;

        inline std::string key = "none";
        inline bool whitelisted_slots[9];
        inline std::atomic_int curr_slot{0};
        inline int selected_enable_option = 0;
        inline int randomization_mode = randomizations;
        constexpr const char* enable_options[] = { "Toggle to Enable", "Hold to Click", "Toggle to Click" };
    }

    namespace double_clicker
    {
        inline bool enabled = false;
        inline int delay = 50;
        inline int chance = 75;
        inline int min_interval = 4;
        inline int max_interval = 7;

        inline std::string key = "none";
        inline int keycode = 0;
    }

    namespace jitter
    {
        struct Settings
        {
            int intensity_x = 0;
            int intensity_y = 0;
            int chance = 0;
        };

        inline bool enabled = false;
        inline int intensity_X = 3;
        inline int intensity_Y = 3;
        inline int chance = 80;
    }

    namespace clickrecorder
    {
        enum class recordStatus
        {
            AWAITING_FOR_CLICK,
            RECORDING,
            NOT_RECORDING,
            SKIPPING_NEXT_CLICK
        };

        inline bool enabled = false;
        inline bool custom_extension = false;
        inline bool auto_unbind = false;
        inline bool skip_on_delay = false;
        inline bool inventory = false;
        inline bool playback_enabled = false;
        inline bool randomize_start_point = false;

        inline std::atomic<recordStatus> record_status{recordStatus::NOT_RECORDING};
    
        inline double skip_delay = 1.0; // in seconds

        inline std::atomic_int total_clicks{0};
        inline std::atomic<double> average_cps{0.0};
        inline float fulltime = 0.f;

        inline float multiplier = 1.0f;

        inline int keycode = 0;
        inline std::string key = "none";
    
        inline int keycode_playback = 0;
        inline std::string key_playback = "none";

        inline std::atomic_int click_start_point{0};

        inline std::vector<float> click_delays = {};
    }
}
