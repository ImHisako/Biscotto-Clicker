#include "pch.h"
#include "clicker/Clicker.h"

#include "app/AppState.h"
#include "audio/SoundPlayer.h"
#include "audio/SoundSettings.h"
#include "clicker/ClickerSettings.h"
#include "clicker/Jitter.h"
#include "common/Helpers.h"
#include "input/MouseHook.h"

#include <algorithm>

namespace
{
using namespace std::chrono;
using biscotto::input::mouse_button_is_down;

struct ClickTiming
{
    microseconds period;
    microseconds hold;
};

ClickTiming choose_timing(const Clicker::Settings& settings)
{
    const auto minimum = static_cast<float>(std::max(1, settings.min_cps));
    const auto maximum = static_cast<float>(std::max(settings.max_cps, settings.min_cps));
    float cps = biscotto::random_float(minimum, std::max(minimum, maximum));
    if (settings.prefer_higher_cps)
        cps = std::max(cps, biscotto::random_float(minimum, std::max(minimum, maximum)));

    const int period = static_cast<int>(1000000.0f / cps);
    const float hold_fraction = settings.extra_randomizations ? biscotto::random_float(0.35f, 0.65f) : 0.5f;
    return {microseconds(period), microseconds(static_cast<int>(period * hold_fraction))};
}

bool hotkey_is_down(int virtual_key)
{
    if (virtual_key == VK_LBUTTON || virtual_key == VK_RBUTTON)
        return mouse_button_is_down(virtual_key);
    return virtual_key != 0 && (GetAsyncKeyState(virtual_key) & 0x8000);
}
}

Clicker::Clicker(int mouse_button) : mouse_button_(mouse_button)
{
}

Clicker::~Clicker()
{
    StopThread();
}

void Clicker::StartThread()
{
    if (thread_.joinable())
        return;
    running_ = true;
    thread_ = std::thread(&Clicker::Run, this);
}

void Clicker::StopThread()
{
    {
        std::lock_guard lock(mutex_);
        running_ = false;
    }
    cv_.notify_one();
    if (thread_.joinable())
        thread_.join();
}

bool Clicker::IsThreadAlive() const
{
    return running_;
}

void Clicker::UpdateSettings(const Settings& settings)
{
    std::lock_guard lock(mutex_);
    settings_ = settings;
}

bool Clicker::CanClick(const Settings& settings) const
{
    using namespace biscotto::clicker;
    if (!running_ || !settings.target || GetForegroundWindow() != settings.target)
        return false;
    const bool cursor_is_visible = cursor_visible;
    if ((cursor_is_visible && !settings.allow_visible_cursor) ||
        (!cursor_is_visible && settings.require_visible_cursor) ||
        (settings.lock_on_right_button && mouse_button_is_down(VK_RBUTTON)))
        return false;
    if (settings.restrict_slots && !settings.allowed_slots[curr_slot.load()])
        return false;

    switch (settings.activation_mode)
    {
    case 0:
        return mouse_button_is_down(mouse_button_);
    case 1:
        return hotkey_is_down(settings.hotkey);
    case 2:
        return true;
    }
    return false;
}

bool Clicker::SendButton(const Settings& settings, bool down) const
{
    const bool left = mouse_button_ == VK_LBUTTON;
    if (settings.native_input)
    {
        INPUT event{};
        event.type = INPUT_MOUSE;
        event.mi.dwFlags = left ? (down ? MOUSEEVENTF_LEFTDOWN : MOUSEEVENTF_LEFTUP)
                                : (down ? MOUSEEVENTF_RIGHTDOWN : MOUSEEVENTF_RIGHTUP);
        return SendInput(1, &event, sizeof(event)) == 1;
    }

    POINT position{};
    if (!GetCursorPos(&position) || !ScreenToClient(settings.target, &position))
        return false;
    const UINT message = left ? (down ? WM_LBUTTONDOWN : WM_LBUTTONUP)
                              : (down ? WM_RBUTTONDOWN : WM_RBUTTONUP);
    WPARAM keys = down ? (left ? MK_LBUTTON : MK_RBUTTON) : 0;
    if (mouse_button_is_down(left ? VK_RBUTTON : VK_LBUTTON))
        keys |= left ? MK_RBUTTON : MK_LBUTTON;
    if (hotkey_is_down(VK_SHIFT))
        keys |= MK_SHIFT;
    if (hotkey_is_down(VK_CONTROL))
        keys |= MK_CONTROL;
    return PostMessageW(settings.target, message, keys, MAKELPARAM(position.x, position.y)) != FALSE;
}

bool Clicker::WaitUntil(steady_clock::time_point deadline)
{
    std::unique_lock lock(mutex_);
    return !cv_.wait_until(lock, deadline, [this] { return !running_; });
}

void Clicker::Run()
{
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_ABOVE_NORMAL);
    HWND last_target = nullptr;
    bool physical_press_in_progress = false;
    while (running_)
    {
        Settings settings;
        {
            std::lock_guard lock(mutex_);
            settings = settings_;
        }

        if (!CanClick(settings))
        {
            physical_press_in_progress = false;
            WaitUntil(steady_clock::now() + milliseconds(8));
            continue;
        }

        const auto timing = choose_timing(settings);
        if (settings.activation_mode == 0 &&
            (!physical_press_in_progress || last_target != settings.target))
        {
            // The physical press already generated a click.
            physical_press_in_progress = true;
            last_target = settings.target;
            WaitUntil(steady_clock::now() + timing.period);
            continue;
        }
        physical_press_in_progress = settings.activation_mode == 0;

        const auto started = steady_clock::now();
        if (!SendButton(settings, true))
        {
            WaitUntil(started + timing.period);
            continue;
        }

        const auto sounds = biscotto::clicksounds::pick_click_sounds();
        if (!sounds.first.empty())
            p_SoundPlayer->TriggerSoundPlay(sounds.first);
        if (settings.jitter)
            p_Jitter->DoJitter();

        WaitUntil(started + timing.hold);
        SendButton(settings, false);
        if (!sounds.second.empty())
            p_SoundPlayer->TriggerSoundPlay(sounds.second);
        WaitUntil(started + timing.period);
    }
}

void biscotto::clicker::publish_settings()
{
    Clicker::Settings left;
    left.target = clicking_window;
    left.native_input = misc::use_mouse_event || misc::target_uses_native_input;
    left.activation_mode = selected_enable_option;
    left.hotkey = keycode;
    left.min_cps = one_slider ? std::max(5, cps - 1) : mincps;
    left.max_cps = one_slider ? std::min(20, cps + 1) : maxcps;
    left.extra_randomizations = randomization_mode == extra_randomizations;
    left.prefer_higher_cps = higher_cps;
    left.allow_visible_cursor = inventory;
    left.lock_on_right_button = rmb_lock;
    left.restrict_slots = options_found && slot_whitelist;
    std::copy(std::begin(whitelisted_slots), std::end(whitelisted_slots), left.allowed_slots.begin());
    left.jitter = jitter::enabled;
    p_clicker->UpdateSettings(left);

    Clicker::Settings right;
    right.target = left.target;
    right.native_input = left.native_input;
    right.activation_mode = r::right_selected_enable_option;
    right.hotkey = r::right_keycode;
    right.min_cps = r::right_mincps;
    right.max_cps = r::right_maxcps;
    right.extra_randomizations = r::randomization_mode == extra_randomizations;
    right.allow_visible_cursor = r::right_inventory || r::right_only_inventory;
    right.require_visible_cursor = r::right_only_inventory;
    right.jitter = left.jitter;
    p_rightClicker->UpdateSettings(right);
}
