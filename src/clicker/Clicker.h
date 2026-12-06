#pragma once

#include <Windows.h>
#include <array>
#include <atomic>
#include <chrono>
#include <condition_variable>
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
        bool extra_randomizations = false;
        bool prefer_higher_cps = false;
        bool allow_visible_cursor = false;
        bool require_visible_cursor = false;
        bool lock_on_right_button = false;
        bool restrict_slots = false;
        std::array<bool, 9> allowed_slots{};
        bool jitter = false;
    };

    explicit Clicker(int mouse_button);
    ~Clicker();

    void StartThread();
    void StopThread();
    bool IsThreadAlive() const;
    void UpdateSettings(const Settings& settings);

private:
    void Run();
    bool CanClick(const Settings& settings) const;
    bool SendButton(const Settings& settings, bool down) const;
    bool WaitUntil(std::chrono::steady_clock::time_point deadline);

    const int mouse_button_;
    Settings settings_;
    std::mutex mutex_;
    std::condition_variable cv_;
    std::atomic_bool running_{false};
    std::thread thread_;
};

inline auto p_clicker = std::make_unique<Clicker>(VK_LBUTTON);
inline auto p_rightClicker = std::make_unique<Clicker>(VK_RBUTTON);

namespace biscotto::clicker
{
    void publish_settings();
}
