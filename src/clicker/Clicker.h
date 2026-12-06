#pragma once

#include "clicker/ClickerSettings.h"

#include <Windows.h>
#include <array>
#include <atomic>
#include <chrono>
#include <deque>
#include <memory>
#include <mutex>
#include <thread>

class Clicker
{
public:
    struct Settings
    {
        HWND target = nullptr;
        bool native_input = false;
        int activation_mode = 0;
        int hotkey = 0;
        int min_cps = 10;
        int max_cps = 15;
        biscotto::clicker::TimingMode timing_mode = biscotto::clicker::randomizations;
        bool prefer_higher_cps = false;
        bool allow_visible_cursor = false;
        bool require_visible_cursor = false;
        bool lock_on_right_button = false;
        bool restrict_slots = false;
        std::array<bool, 9> allowed_slots{};
        biscotto::jitter::Settings jitter;
    };

    explicit Clicker(int mouse_button);
    ~Clicker();

    void StartThread();
    void StopThread();
    bool IsThreadAlive() const;
    void UpdateSettings(const Settings& settings);

private:
    struct ClickTimes
    {
        std::chrono::steady_clock::time_point press;
        std::chrono::steady_clock::time_point release;
    };

    void Run();
    bool CanClick(const Settings& settings) const;
    bool SendButton(const Settings& settings, bool down) const;
    void WaitUntil(std::chrono::steady_clock::time_point deadline, HANDLE timer);

    const int mouse_button_;
    Settings settings_;
    std::deque<ClickTimes> recent_clicks_;
    std::mutex mutex_;
    const HANDLE stop_event_;
    std::atomic_bool running_{false};
    std::thread thread_;
};

inline auto p_clicker = std::make_unique<Clicker>(VK_LBUTTON);
inline auto p_rightClicker = std::make_unique<Clicker>(VK_RBUTTON);

namespace biscotto::clicker
{
    void publish_settings();
}
