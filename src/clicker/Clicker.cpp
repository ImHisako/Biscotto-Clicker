#include "pch.h"
#include "clicker/Clicker.h"

#include "app/AppState.h"
#include "audio/SoundPlayer.h"
#include "audio/SoundSettings.h"
#include "clicker/Jitter.h"
#include "common/Helpers.h"
#include "input/MouseHook.h"

#include <algorithm>
#include <numeric>

namespace
{
using namespace std::chrono;
using biscotto::input::mouse_button_is_down;

// Leave one millisecond for counters that include both ends of a one-second window.
constexpr auto cps_window = seconds(1) + milliseconds(1);

struct ClickTiming
{
    microseconds period;
    microseconds hold;
};

struct CpsRange
{
    int minimum = 0;
    int maximum = 0;
    biscotto::clicker::TimingMode mode = biscotto::clicker::randomizations;
    bool prefer_higher = false;

    bool operator==(const CpsRange&) const = default;
};

class ClickPacing
{
public:
    ClickTiming Next(const Clicker::Settings& settings, steady_clock::time_point now)
    {
        using namespace biscotto::clicker;
        const int maximum = std::max(1, settings.max_cps);
        const CpsRange range{std::clamp(settings.min_cps, 1, maximum), maximum, settings.timing_mode,
                             settings.prefer_higher_cps};
        if (range != active_range_ || now >= next_sample_)
        {
            double cps = std::midpoint(double(range.minimum), double(range.maximum));
            if (range.mode != no_randomizations)
            {
                cps = biscotto::random_int(range.minimum, range.maximum);
                if (range.prefer_higher)
                    cps = std::max(cps, double(biscotto::random_int(range.minimum, range.maximum)));
            }

            active_range_ = range;
            period_ = ceil<microseconds>(duration<double>(1.0 / cps));
            // Keep each sampled rate long enough to show up on a CPS meter.
            next_sample_ = now + seconds(1);
        }

        const auto hold = settings.timing_mode == extra_randomizations
            ? duration_cast<microseconds>(period_ * biscotto::random_float(0.35f, 0.65f))
            : period_ / 2;
        return {period_, hold};
    }

    void Reset()
    {
        next_sample_ = steady_clock::time_point::min();
    }

private:
    CpsRange active_range_;
    steady_clock::time_point next_sample_ = steady_clock::time_point::min();
    microseconds period_{};
};

bool hotkey_is_down(int virtual_key)
{
    if (virtual_key == VK_LBUTTON || virtual_key == VK_RBUTTON)
        return mouse_button_is_down(virtual_key);
    return virtual_key != 0 && (GetAsyncKeyState(virtual_key) & 0x8000);
}
}

Clicker::Clicker(int mouse_button)
    : mouse_button_(mouse_button), stop_event_(CreateEventW(nullptr, TRUE, FALSE, nullptr))
{
}

Clicker::~Clicker()
{
    StopThread();
    if (stop_event_)
        CloseHandle(stop_event_);
}

void Clicker::StartThread()
{
    if (thread_.joinable())
        return;
    if (stop_event_)
        ResetEvent(stop_event_);
    running_ = true;
    thread_ = std::thread(&Clicker::Run, this);
}

void Clicker::StopThread()
{
    running_ = false;
    if (stop_event_)
        SetEvent(stop_event_);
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

void Clicker::WaitUntil(steady_clock::time_point deadline, HANDLE timer)
{
    const auto remaining = deadline - steady_clock::now();
    if (!running_ || remaining <= steady_clock::duration::zero())
        return;

    if (!stop_event_)
    {
        std::this_thread::sleep_until(deadline);
        return;
    }

    if (timer)
    {
        using timer_ticks = duration<LONGLONG, std::ratio<1, 10'000'000>>;
        LARGE_INTEGER due{};
        due.QuadPart = -ceil<timer_ticks>(remaining).count();
        if (SetWaitableTimer(timer, &due, 0, nullptr, nullptr, FALSE))
        {
            const HANDLE handles[] = {stop_event_, timer};
            const DWORD result = WaitForMultipleObjects(2, handles, FALSE, INFINITE);
            if (result != WAIT_FAILED)
                return;
        }
    }

    WaitForSingleObject(stop_event_, static_cast<DWORD>(ceil<milliseconds>(remaining).count()));
}

void Clicker::Run()
{
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_ABOVE_NORMAL);
    const std::unique_ptr<void, decltype(&CloseHandle)> timer(
        CreateWaitableTimerExW(nullptr, nullptr, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION,
                               TIMER_MODIFY_STATE | SYNCHRONIZE),
        CloseHandle);
    ClickPacing pacing;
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
            pacing.Reset();
            WaitUntil(steady_clock::now() + milliseconds(8), nullptr);
            continue;
        }

        const auto now = steady_clock::now();
        while (!recent_clicks_.empty() && recent_clicks_.front().release + cps_window <= now)
            recent_clicks_.pop_front();

        const auto timing = pacing.Next(settings, now);
        if (settings.activation_mode == 0 &&
            (!physical_press_in_progress || last_target != settings.target))
        {
            // The physical press already generated a click.
            recent_clicks_.push_back({now, now});
            physical_press_in_progress = true;
            last_target = settings.target;
            WaitUntil(now + timing.period, timer.get());
            continue;
        }
        physical_press_in_progress = settings.activation_mode == 0;

        const auto maximum = static_cast<size_t>(std::max(1, settings.max_cps));
        auto earliest_release = steady_clock::time_point::min();
        if (recent_clicks_.size() >= maximum)
        {
            const auto& previous = recent_clicks_[recent_clicks_.size() - maximum];
            // A variable hold can bunch releases even when presses are evenly spaced.
            earliest_release = previous.release + cps_window;
            const auto earliest = std::max(previous.press + cps_window, earliest_release - timing.hold);
            if (earliest > now)
            {
                WaitUntil(earliest, timer.get());
                continue;
            }
        }

        if (!SendButton(settings, true))
        {
            WaitUntil(now + timing.period, timer.get());
            continue;
        }
        const auto started = steady_clock::now();

        const auto sounds = biscotto::clicksounds::pick_click_sounds();
        if (!sounds.first.empty())
            p_SoundPlayer->TriggerSoundPlay(sounds.first);
        if (settings.jitter.chance > 0)
            p_Jitter->DoJitter(settings.target, settings.jitter);

        WaitUntil(started + timing.hold, timer.get());
        // Stopping the worker can interrupt the hold, but the release still counts.
        if (steady_clock::now() < earliest_release)
            std::this_thread::sleep_until(earliest_release);
        SendButton(settings, false);
        recent_clicks_.push_back({started, steady_clock::now()});
        if (!sounds.second.empty())
            p_SoundPlayer->TriggerSoundPlay(sounds.second);
        WaitUntil(started + timing.period, timer.get());
    }
}

void biscotto::clicker::publish_settings()
{
    Clicker::Settings left;
    left.target = clicking_window;
    left.native_input = misc::use_mouse_event || misc::target_uses_native_input;
    left.activation_mode = selected_enable_option;
    left.hotkey = keycode;
    left.timing_mode = static_cast<TimingMode>(randomization_mode);
    const int cps_variation = left.timing_mode == no_randomizations ? 0 : 1;
    left.min_cps = one_slider ? std::max(5, cps - cps_variation) : mincps;
    left.max_cps = one_slider ? std::min(20, cps + cps_variation) : maxcps;
    left.prefer_higher_cps = higher_cps;
    left.allow_visible_cursor = inventory;
    left.lock_on_right_button = rmb_lock;
    left.restrict_slots = options_found && slot_whitelist;
    std::copy(std::begin(whitelisted_slots), std::end(whitelisted_slots), left.allowed_slots.begin());
    left.jitter = {jitter::intensity_X, jitter::intensity_Y, jitter::enabled ? jitter::chance : 0};
    p_clicker->UpdateSettings(left);

    Clicker::Settings right;
    right.target = left.target;
    right.native_input = left.native_input;
    right.activation_mode = r::right_selected_enable_option;
    right.hotkey = r::right_keycode;
    right.min_cps = r::right_mincps;
    right.max_cps = r::right_maxcps;
    right.timing_mode = static_cast<TimingMode>(r::randomization_mode);
    right.allow_visible_cursor = r::right_inventory || r::right_only_inventory;
    right.require_visible_cursor = r::right_only_inventory;
    right.jitter = left.jitter;
    p_rightClicker->UpdateSettings(right);
}
