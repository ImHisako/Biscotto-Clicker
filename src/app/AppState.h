#pragma once

#include <Windows.h>
#include <atomic>
#include <filesystem>
#include <string>
#include <vector>

namespace biscotto
{
    namespace misc
    {
        inline bool use_mouse_event = false;

        inline bool beep_on_toggle = false;
        inline bool window_hidden = false;
        inline bool compatibility_mode = false;
        inline std::string hide_key = "none";
        inline int keycode = 0;

        constexpr const char* window_options[]{ "Active Window", "Minecraft", "Custom Window" };
        inline int selected_click_window = 1;
        inline std::wstring custom_window_title;
        inline DWORD pid = 0;
        inline std::filesystem::path exe_path;
    }

    inline std::atomic<HWND> clicking_window{nullptr};
    inline bool is_running = false;
    inline bool options_found = false;
    inline std::vector<int> hotbar_virtual_keycodes;
}
