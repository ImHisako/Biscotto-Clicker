#include "pch.h"
#include "input/Hotkeys.h"

#include "app/AppState.h"
#include "clicker/Clicker.h"
#include "clicker/ClickerSettings.h"
#include "clicker/ClickRecorder.h"
#include "clicker/DoubleClicker.h"
#include "input/Keys.h"

namespace biscotto::input
{
namespace
{
std::string* binding_label = nullptr;
int* binding_keycode = nullptr;

bool was_pressed(int keycode)
{
    return keycode != 0 && (GetAsyncKeyState(keycode) & 1);
}

bool is_toggle_mode(int mode)
{
    return mode == 0 || mode == 2;
}

template<typename Worker>
void toggle_worker(bool& enabled, Worker& worker)
{
    if (enabled)
        worker.StopThread();
    else
        worker.StartThread();
    enabled = !enabled;
}

void poll_key_binding()
{
    for (int keycode = 3; keycode <= 250; ++keycode)
    {
        if ((GetAsyncKeyState(keycode) & 0x8000) == 0)
            continue;

        *binding_keycode = keycode == VK_ESCAPE ? 0 : keycode;
        *binding_label = keycode == VK_ESCAPE ? "none" : keys[keycode - 1];
        binding_label = nullptr;
        binding_keycode = nullptr;
        return;
    }
}

}

void set_recording_enabled(bool requested)
{
    using namespace clickrecorder;
    if (requested == enabled)
        return;
    if (!requested)
    {
        p_clickRecorder->StopRecordingThread();
        if (auto_unbind)
        {
            keycode = 0;
            key = "none";
        }
        click_start_point = 0;
        record_status = recordStatus::NOT_RECORDING;
        enabled = false;
    }
    else
    {
        total_clicks = 0;
        record_status = recordStatus::AWAITING_FOR_CLICK;
        p_clickRecorder->Reset();
        enabled = true;
        p_clickRecorder->StartRecordingThread();
    }
}

void begin_key_binding(std::string& label, int& keycode)
{
    binding_label = &label;
    binding_keycode = &keycode;
}

const char* key_label(const std::string& label)
{
    return binding_label == &label ? ".." : label.c_str();
}

void process_hotkeys()
{
    if (binding_label)
    {
        poll_key_binding();
        return;
    }

    if (was_pressed(misc::keycode))
        misc::window_hidden = !misc::window_hidden;

    const bool left_pressed = is_toggle_mode(clicker::selected_enable_option) &&
                              was_pressed(clicker::keycode);
    const bool shares_key = clicker::keycode == clicker::r::right_keycode;
    const bool right_pressed = is_toggle_mode(clicker::r::right_selected_enable_option) &&
                               ((left_pressed && shares_key) || was_pressed(clicker::r::right_keycode));

    if ((left_pressed || right_pressed) && misc::beep_on_toggle)
        Beep(350, 100);
    if (left_pressed)
        toggle_worker(clicker::enabled, *p_clicker);
    if (right_pressed)
        toggle_worker(clicker::r::right_enabled, *p_rightClicker);

    if (was_pressed(clickrecorder::keycode))
        set_recording_enabled(!clickrecorder::enabled);
    if (was_pressed(clickrecorder::keycode_playback) && p_clickRecorder->DelayCount() >= 2)
    {
        clickrecorder::playback_enabled = !clickrecorder::playback_enabled;
        if (clickrecorder::playback_enabled)
            p_clickRecorder->StartPlaybackThread();
        else
            p_clickRecorder->StopPlaybackThread();
    }
    if (was_pressed(double_clicker::keycode))
        toggle_worker(double_clicker::enabled, *p_doubleClicker);
}
}
