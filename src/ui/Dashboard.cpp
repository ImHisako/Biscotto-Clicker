#include "pch.h"
#include "ui/Dashboard.h"

#include "app/AppState.h"
#include "app/Product.h"
#include "audio/SoundPlayer.h"
#include "audio/SoundSettings.h"
#include "clicker/Clicker.h"
#include "clicker/ClickerSettings.h"
#include "clicker/ClickRecorder.h"
#include "clicker/DoubleClicker.h"
#include "clicker/Jitter.h"
#include "common/Helpers.h"
#include "config/Config.h"
#include "input/Hotkeys.h"
#include "platform/Windows.h"
#include "ui/Theme.h"

#include "biscotto-window.h"

#include <algorithm>
#include <cmath>
#include <cwctype>
#include <functional>
#include <iomanip>
#include <iterator>

namespace biscotto::ui
{
namespace
{
namespace fs = std::filesystem;
using Text = slint::SharedString;
using TextModel = slint::VectorModel<Text>;
using Id = ControlId;

Text text(const fs::path& path)
{
    return Text(path_to_utf8(path));
}

template<typename Range>
std::shared_ptr<TextModel> make_text_model(const Range& values)
{
    std::vector<Text> rows;
    for (const auto& value : values)
        rows.emplace_back(value);
    return std::make_shared<TextModel>(std::move(rows));
}

template<typename Worker>
void set_worker(bool& value, bool enabled, Worker& worker)
{
    value = enabled;
    if (enabled)
        worker.StartThread();
    else
        worker.StopThread();
}

struct Binding
{
    Control row;
    std::function<void(Control&)> read;
    std::function<void(int)> edit;
};

Binding toggle(Id id, const char* label, bool& value, std::function<void(bool)> apply = {},
               std::function<bool()> available = {})
{
    return {{id, ControlKind::Toggle, label, {}, 0, 0, 0, {}, true},
            [&value, available](Control& row) {
                row.value = value;
                row.available = !available || available();
            },
            [&value, apply](int selected) {
                if (apply)
                    apply(selected != 0);
                else
                    value = selected != 0;
            }};
}

Binding number(Id id, const char* label, int low, int high,
               std::function<int()> read, std::function<void(int)> edit)
{
    return {{id, ControlKind::Number, label, {}, 0, low, high, {}, true},
            [read](Control& row) { row.value = read(); }, std::move(edit)};
}

Binding number(Id id, const char* label, int& value, int low, int high)
{
    return number(id, label, low, high, [&value] { return value; },
                  [&value, low, high](int next) { value = std::clamp(next, low, high); });
}

Binding limit(Id id, const char* label, int& value, int& other, bool minimum, int low, int high)
{
    return number(id, label, low, high, [&value] { return value; },
                  [&value, &other, minimum, low, high](int next) {
        value = std::clamp(next, low, high);
        other = minimum ? std::max(other, value) : std::min(other, value);
    });
}

Binding choice(Id id, const char* label, int& value, const std::shared_ptr<TextModel>& choices,
               std::function<void(int)> apply = {})
{
    return {{id, ControlKind::Choice, label, {}, 0, 0, 0, choices, choices->row_count() != 0},
            [&value](Control& row) { row.value = value; },
            [&value, choices, apply](int selected) {
                if (selected < 0 || static_cast<size_t>(selected) >= choices->row_count())
                    return;
                value = selected;
                if (apply)
                    apply(selected);
            }};
}

Binding shortcut(Id id, const char* label, std::string& value, int& keycode)
{
    return {{id, ControlKind::Shortcut, label, {}, 0, 0, 0, {}, true},
            [&value](Control& row) {
                const std::string_view key = input::key_label(value);
                row.hint = key == ".." ? "Press a key" : key == "none" ? "Set shortcut" : Text(key);
            },
            [&value, &keycode](int) { input::begin_key_binding(value, keycode); }};
}

class ControlGroup
{
public:
    explicit ControlGroup(std::vector<Binding> bindings)
        : bindings_(std::move(bindings))
    {
        std::vector<Control> rows;
        for (auto& binding : bindings_)
        {
            binding.read(binding.row);
            rows.push_back(binding.row);
        }
        model = std::make_shared<slint::VectorModel<Control>>(std::move(rows));
    }

    void Refresh()
    {
        for (size_t i = 0; i < bindings_.size(); ++i)
        {
            auto& binding = bindings_[i];
            auto next = binding.row;
            binding.read(next);
            if (next != binding.row)
            {
                binding.row = next;
                model->set_row_data(i, next);
            }
        }
    }

    bool Edit(Id id, int value)
    {
        for (auto& binding : bindings_)
        {
            if (binding.row.id == id)
            {
                if (binding.row.available)
                    binding.edit(value);
                return true;
            }
        }
        return false;
    }

    std::shared_ptr<slint::VectorModel<Control>> model;

private:
    std::vector<Binding> bindings_;
};

std::vector<Binding> left_controls(const std::shared_ptr<TextModel>& modes, const std::shared_ptr<TextModel>& timings)
{
    using namespace clicker;
    return {
        toggle(Id::LeftEnabled, "Enabled", enabled, [](bool on) { set_worker(enabled, on, *p_clicker); }),
        choice(Id::LeftMode, "Activation", selected_enable_option, modes),
        shortcut(Id::LeftKey, "Shortcut", key, keycode),
        choice(Id::LeftTiming, "Timing", randomization_mode, timings),
        toggle(Id::LeftOneSlider, "Use average CPS", one_slider),
    };
}

std::vector<Binding> left_rates()
{
    using namespace clicker;
    auto dynamic_limit = [](Id id, const char* label, int& value, int& other, bool minimum) {
        auto binding = limit(id, label, value, other, minimum, 5, 100);
        binding.read = [&value](Control& row) {
            row.value = value;
            row.maximum = blatant_mode ? 100 : 20;
            row.available = !one_slider;
        };
        return binding;
    };
    auto average = number(Id::LeftAverage, "Average CPS", cps, 5, 20);
    average.read = [](Control& row) { row.value = cps; row.available = one_slider; };
    return {
        dynamic_limit(Id::LeftMin, "Minimum CPS", mincps, maxcps, true),
        dynamic_limit(Id::LeftMax, "Maximum CPS", maxcps, mincps, false),
        std::move(average),
    };
}

std::vector<Binding> left_options()
{
    using namespace clicker;
    return {
        toggle(Id::LeftHigher, "Higher CPS", higher_cps, {},
               [] { return randomization_mode != no_randomizations; }),
        toggle(Id::LeftExtended, "Extended CPS", blatant_mode, [](bool on) {
            blatant_mode = on;
            if (!on)
            {
                mincps = std::min(mincps, 20);
                maxcps = std::min(maxcps, 20);
            }
        }),
        toggle(Id::LeftInventory, "Visible cursor", inventory),
        toggle(Id::LeftLock, "Pause on RMB", rmb_lock),
        toggle(Id::LeftWhitelist, "Hotbar whitelist", slot_whitelist, {}, [] { return options_found; }),
    };
}

std::vector<Binding> right_controls(const std::shared_ptr<TextModel>& modes, const std::shared_ptr<TextModel>& timings)
{
    using namespace clicker::r;
    return {
        toggle(Id::RightEnabled, "Enabled", right_enabled, [](bool on) { set_worker(right_enabled, on, *p_rightClicker); }),
        choice(Id::RightMode, "Activation", right_selected_enable_option, modes),
        shortcut(Id::RightKey, "Shortcut", right_key, right_keycode),
        choice(Id::RightTiming, "Timing", randomization_mode, timings),
    };
}

std::vector<Binding> right_rates()
{
    using namespace clicker::r;
    return {
        limit(Id::RightMin, "Minimum CPS", right_mincps, right_maxcps, true, 5, 90),
        limit(Id::RightMax, "Maximum CPS", right_maxcps, right_mincps, false, 5, 90),
    };
}

std::vector<Binding> right_options()
{
    using namespace clicker::r;
    return {
        toggle(Id::RightInventory, "Allow visible cursor", right_inventory, [](bool on) {
            right_inventory = on;
            if (!on)
                right_only_inventory = false;
        }),
        toggle(Id::RightOnlyInventory, "Only with visible cursor", right_only_inventory, [](bool on) {
            right_only_inventory = on;
            if (on)
                right_inventory = true;
        }),
    };
}

std::vector<Binding> double_controls()
{
    using namespace double_clicker;
    return {
        toggle(Id::DoubleEnabled, "Enabled", enabled, [](bool on) { set_worker(enabled, on, *p_doubleClicker); }),
        shortcut(Id::DoubleKey, "Shortcut", key, keycode),
    };
}

std::vector<Binding> double_fields()
{
    using namespace double_clicker;
    return {
        number(Id::DoubleDelay, "Delay (ms)", delay, 0, 200),
        number(Id::DoubleChance, "Chance (%)", chance, 1, 100),
        limit(Id::DoubleMin, "Minimum interval (ms)", min_interval, max_interval, true, 1, 15),
        limit(Id::DoubleMax, "Maximum interval (ms)", max_interval, min_interval, false, 1, 15),
    };
}

std::vector<Binding> record_controls()
{
    using namespace clickrecorder;
    return {
        toggle(Id::RecordEnabled, "Record clicks", enabled, input::set_recording_enabled),
        shortcut(Id::RecordKey, "Recording shortcut", key, keycode),
        toggle(Id::RecordAutoUnbind, "Clear shortcut on stop", auto_unbind),
        toggle(Id::RecordSkip, "Skip long pauses", skip_on_delay),
        number(Id::RecordSkipTenths, "Pause threshold (0.1 s)", 1, 36000,
               [] { return static_cast<int>(std::clamp(skip_delay, 0.1, 3600.0) * 10); },
               [](int value) { skip_delay = value / 10.0; }),
        toggle(Id::RecordCustomExtension, "Use custom file extension", custom_extension),
    };
}

std::vector<Binding> playback_controls()
{
    using namespace clickrecorder;
    return {
        toggle(Id::PlayEnabled, "Enabled", playback_enabled, [](bool on) {
            playback_enabled = on;
            if (on)
                p_clickRecorder->StartPlaybackThread();
            else
                p_clickRecorder->StopPlaybackThread();
        }),
        shortcut(Id::PlayKey, "Playback shortcut", key_playback, keycode_playback),
        toggle(Id::PlayInventory, "Allow visible cursor", inventory),
        toggle(Id::PlayRandom, "Random starting point", randomize_start_point),
        number(Id::PlayMultiplier, "Playback speed (%)", 100, 200, [] { return static_cast<int>(multiplier * 100); },
               [](int value) {
                   multiplier = std::clamp(value, 100, 200) / 100.0f;
                   p_clickRecorder->CalcVars();
               }),
        number(Id::PlayStart, "Starting point", 0, 99999, [] { return click_start_point.load(); },
               [](int value) {
                   const auto count = p_clickRecorder->DelayCount();
                   click_start_point = value >= 0 && static_cast<size_t>(value) < count ? value - value % 2 : 0;
               }),
    };
}

std::vector<Binding> sound_controls()
{
    using namespace clicksounds;
    return {
        toggle(Id::SoundEnabled, "Enabled", enabled, [](bool on) {
            {
                std::lock_guard lock(selection_mutex);
                enabled = on && !selected_clicksounds.empty();
            }
            if (enabled)
                p_SoundPlayer->StartThread();
            else
                p_SoundPlayer->StopThread();
        }, [] { return !selected_clicksounds.empty(); }),
        toggle(Id::SoundCustom, "Custom audio device", use_custom_output, [](bool on) {
            use_custom_output = on;
            if (on && selected_device_ID >= 0 && static_cast<size_t>(selected_device_ID) < audio_device_list.size())
            {
                selected_device = audio_device_list[selected_device_ID];
                p_SoundPlayer->SetDeviceID(selected_device_ID);
            }
        }, [] { return !audio_device_list.empty(); }),
        choice(Id::SoundOutput, "Output device", selected_device_ID, make_text_model(audio_device_list), [](int id) {
            selected_device = audio_device_list[id];
            p_SoundPlayer->SetDeviceID(id);
        }),
        toggle(Id::SoundRandom, "Randomize volume", randomize_volume),
        number(Id::SoundVolume, "Volume (%)", volume_percent, 5, 50),
        limit(Id::SoundMin, "Minimum volume (%)", volume_min, volume_max, true, 5, 50),
        limit(Id::SoundMax, "Maximum volume (%)", volume_max, volume_min, false, 5, 50),
    };
}

std::vector<Binding> input_controls()
{
    return {
        toggle(Id::Beep, "Beep on toggle", misc::beep_on_toggle),
        toggle(Id::Compatibility, "Compatibility mode", misc::compatibility_mode, [](bool on) {
            misc::compatibility_mode = on;
            SetPriorityClass(GetCurrentProcess(), on ? ABOVE_NORMAL_PRIORITY_CLASS : NORMAL_PRIORITY_CLASS);
        }),
        toggle(Id::WindowsInput, "Use Windows input", misc::use_mouse_event),
        shortcut(Id::HideKey, "Hide window shortcut", misc::hide_key, misc::keycode),
    };
}

std::vector<Binding> jitter_controls()
{
    using namespace jitter;
    return {
        toggle(Id::JitterEnabled, "Enabled", enabled, [](bool on) { set_worker(enabled, on, *p_Jitter); }),
        number(Id::JitterX, "Horizontal intensity", intensity_X, 1, 10),
        number(Id::JitterY, "Vertical intensity", intensity_Y, 1, 10),
        number(Id::JitterChance, "Chance (%)", chance, 1, 100),
    };
}

std::vector<Binding> appearance_controls()
{
    const auto channel = [](Id id, const char* label, int index) {
        return number(id, label, 0, 255,
                      [index] { return static_cast<int>(std::lround(std::clamp(theme::main_col[index], 0.0f, 1.0f) * 255)); },
                      [index](int value) { theme::main_col[index] = std::clamp(value, 0, 255) / 255.0f; });
    };
    return {
        toggle(Id::CustomAccent, "Use custom accent", theme::custom_accent),
        channel(Id::AccentRed, "Red", 0),
        channel(Id::AccentGreen, "Green", 1),
        channel(Id::AccentBlue, "Blue", 2),
        toggle(Id::CycleHue, "Cycle accent hue", theme::hue_loop_mode),
        number(Id::HueSpeed, "Hue cycle speed (%)", 1, 100,
               [] { return static_cast<int>(std::clamp(theme::speed, 0.01f, 1.0f) * 100); },
               [](int value) { theme::speed = std::clamp(value, 1, 100) / 100.0f; }),
    };
}

void update_hotbar()
{
    const HWND target = clicking_window;
    if (!clicker::slot_whitelist || !clicker::enabled || !target || GetForegroundWindow() != target)
        return;
    for (size_t slot = 0; slot < hotbar_virtual_keycodes.size(); ++slot)
        if (GetAsyncKeyState(hotbar_virtual_keycodes[slot]) & 1)
            clicker::curr_slot = static_cast<int>(slot);
}

const char* record_status_label(clickrecorder::recordStatus status)
{
    using Status = clickrecorder::recordStatus;
    switch (status)
    {
    case Status::AWAITING_FOR_CLICK: return "Waiting for a click";
    case Status::RECORDING: return "Recording";
    case Status::SKIPPING_NEXT_CLICK: return "Skipping a pause";
    case Status::NOT_RECORDING: return "Idle";
    }
    return "Idle";
}

std::string target_label(const misc::MinecraftWindow& minecraft)
{
    const std::string client = minecraft.client == misc::MinecraftClient::Lunar ? "Lunar Client" : "Minecraft Java";
    switch (minecraft.backend)
    {
    case misc::MinecraftBackend::Lwjgl: return client + " / LWJGL 2";
    case misc::MinecraftBackend::Glfw: return client + " / GLFW";
    case misc::MinecraftBackend::Sdl: return client + " / SDL3";
    case misc::MinecraftBackend::Unknown: return client;
    case misc::MinecraftBackend::None: return "Windows";
    }
    return "Windows";
}

std::wstring fold(std::wstring text)
{
    for (auto& ch : text)
        ch = std::towlower(ch);
    return text;
}

class Controller
{
public:
    explicit Controller(slint::ComponentHandle<BiscottoWindow>& window)
        : window_(window), data_(window->global<Dashboard>()),
          activation_(make_text_model(clicker::enable_options)),
          timings_(make_text_model(clicker::randomization_options)),
          groups_{
              ControlGroup(left_controls(activation_, timings_)),
              ControlGroup(right_controls(activation_, timings_)),
              ControlGroup(double_controls()),
              ControlGroup(record_controls()),
              ControlGroup(playback_controls()),
              ControlGroup(sound_controls()),
              ControlGroup(input_controls()),
              ControlGroup(jitter_controls()),
              ControlGroup(appearance_controls()),
              ControlGroup(left_options()),
              ControlGroup(right_options()),
              ControlGroup(left_rates()),
              ControlGroup(right_rates()),
              ControlGroup(double_fields()),
          }
    {
        data_.set_version(app_version);
        data_.set_left_controls(groups_[0].model);
        data_.set_right_controls(groups_[1].model);
        data_.set_double_controls(groups_[2].model);
        data_.set_record_controls(groups_[3].model);
        data_.set_playback_controls(groups_[4].model);
        data_.set_sound_controls(groups_[5].model);
        data_.set_input_controls(groups_[6].model);
        data_.set_jitter_controls(groups_[7].model);
        data_.set_appearance_controls(groups_[8].model);
        data_.set_left_options(groups_[9].model);
        data_.set_right_options(groups_[10].model);
        data_.set_left_rates(groups_[11].model);
        data_.set_right_rates(groups_[12].model);
        data_.set_double_fields(groups_[13].model);
        data_.set_hotbar(hotbar_);
        data_.set_hotbar_available(options_found);
        WireCallbacks();
        Tick();
    }

    void Run()
    {
        window_->window().on_close_requested([] {
            slint::quit_event_loop();
            return slint::CloseRequestResponse::HideWindow;
        });
        timer_.start(slint::TimerMode::Repeated, std::chrono::milliseconds(20), [this] { Tick(); });
        window_->show();
        slint::run_event_loop(slint::EventLoopMode::RunUntilQuit);
        timer_.stop();
        window_->hide();
    }

private:
    void WireCallbacks()
    {
        data_.on_change_control([this](Id id, int value) {
            for (auto& group : groups_)
                if (group.Edit(id, value))
                    break;
            clicker::publish_settings();
            RefreshControls();
        });
        data_.on_change_slot([this](int index, bool enabled) {
            if (index >= 0 && static_cast<size_t>(index) < std::size(clicker::whitelisted_slots))
            {
                clicker::whitelisted_slots[index] = enabled;
                hotbar_->set_row_data(index, enabled);
                clicker::publish_settings();
            }
        });
        data_.on_change_target_mode([this](int index) {
            if (index < 0 || static_cast<size_t>(index) >= std::size(misc::window_options))
                return;
            misc::selected_click_window = index;
            misc::update_clicking_window();
            clicker::publish_settings();
            if (index == 2)
                RefreshWindows();
            RefreshTarget();
        });
        data_.on_refresh_windows([this] { RefreshWindows(); });
        data_.on_filter_windows([this](const Text& filter) {
            window_filter_ = fold(path_from_utf8(std::string_view(filter)).wstring());
            PublishWindows();
        });
        data_.on_choose_window([this](int index) {
            if (index < 0 || static_cast<size_t>(index) >= filtered_windows_.size())
                return;
            misc::select_custom_window(filtered_windows_[index]);
            clicker::publish_settings();
            RefreshTarget();
        });
        data_.on_refresh_profiles([this] { RefreshProfiles(); });
        data_.on_load_profile([this](int index) {
            if (index < 0 || static_cast<size_t>(index) >= profiles_.size())
                return;
            const bool loaded = config::load_profile(profiles_[index]);
            if (loaded)
            {
                data_.set_profile_name(text(profiles_[index].stem()));
                misc::update_clicking_window();
                clicker::publish_settings();
                RefreshControls();
                RefreshTarget();
            }
            data_.set_notice(loaded ? "Profile loaded." : "Could not load the profile.");
        });
        data_.on_save_profile([this](const Text& name) {
            const auto path = config::profile_path(misc::exe_path, path_from_utf8(std::string_view(name)));
            if (path.empty())
            {
                data_.set_notice("Enter a valid profile name.");
                return;
            }
            const bool saved = config::save_profile(path);
            if (saved)
                RefreshProfiles();
            data_.set_notice(saved ? "Profile saved." : "Could not save the profile.");
        });
        data_.on_read_recording([this](const Text& name, const Text& extension) {
            RecordingFile(name, extension, false);
        });
        data_.on_write_recording([this](const Text& name, const Text& extension) {
            RecordingFile(name, extension, true);
        });
        data_.on_refresh_sounds([this] { RefreshSounds(); });
        data_.on_add_sound([this](int down, int up) { AddSound(down, up); });
        data_.on_remove_sound([this](int index) { RemoveSound(index); });
        data_.on_preview_sound([this](int index) {
            const auto path = SoundPath(index);
            if (!path.empty())
            {
                p_SoundPlayer->LoadSound(path);
                p_SoundPlayer->TriggerSoundPlay(path);
            }
        });
    }

    void RefreshAccent(std::chrono::steady_clock::time_point now)
    {
        auto accent = slint::Color::from_rgb_uint8(255, 186, 120);
        if (theme::custom_accent)
            accent = slint::Color::from_rgb_float(std::clamp(theme::main_col[0], 0.0f, 1.0f),
                                                  std::clamp(theme::main_col[1], 0.0f, 1.0f),
                                                  std::clamp(theme::main_col[2], 0.0f, 1.0f));
        if (theme::hue_loop_mode)
        {
            const auto elapsed = std::chrono::duration<float>(now - start_time_).count();
            accent = slint::Color::from_hsva(std::fmod(elapsed * theme::speed, 1.0f) * 360.0f,
                                             0.56f, 0.98f, 1.0f);
        }
        data_.set_accent(accent);
    }

    void Tick()
    {
        CURSORINFO cursor{sizeof(CURSORINFO)};
        if (GetCursorInfo(&cursor))
            clicker::cursor_visible = (cursor.flags & CURSOR_SHOWING) != 0;
        misc::update_clicking_window();
        update_hotbar();
        input::process_hotkeys();
        clicker::publish_settings();

        if (hidden_ != misc::window_hidden)
        {
            hidden_ = misc::window_hidden;
            if (hidden_)
                window_->hide();
            else
                window_->show();
        }

        const auto now = std::chrono::steady_clock::now();
        if (!hidden_ && now >= next_refresh_)
        {
            next_refresh_ = now + std::chrono::milliseconds(100);
            RefreshControls();
            RefreshTarget();
            RefreshAccent(now);
            data_.set_recorded_clicks(clickrecorder::total_clicks);
            data_.set_recorded_delays(static_cast<int>(p_clickRecorder->DelayCount()));
            data_.set_recorder_status(record_status_label(clickrecorder::record_status));
            std::ostringstream average;
            average << std::fixed << std::setprecision(1) << clickrecorder::average_cps.load();
            data_.set_average_cps(Text(average.str()));
        }
    }

    void RefreshControls()
    {
        for (auto& group : groups_)
            group.Refresh();
        data_.set_left_running(clicker::enabled);
        data_.set_right_running(clicker::r::right_enabled);
        data_.set_use_average_cps(clicker::one_slider);
        for (size_t i = 0; i < std::size(clicker::whitelisted_slots); ++i)
            if (hotbar_->row_data(i) != clicker::whitelisted_slots[i])
                hotbar_->set_row_data(i, clicker::whitelisted_slots[i]);
    }

    void RefreshTarget()
    {
        const auto& target = misc::current_target();
        data_.set_target_mode(misc::selected_click_window);
        data_.set_target_focused(target.hwnd && GetForegroundWindow() == target.hwnd);
        if (target.hwnd)
        {
            data_.set_target_title(text(fs::path(target.title)));
            data_.set_target_detail(Text(target_label(target.minecraft) + "  |  PID " +
                                         std::to_string(target.proc_id)));
        }
        else
        {
            data_.set_target_title("No target selected");
            const auto& custom = misc::custom_window();
            data_.set_target_detail(misc::selected_click_window == 2 && custom.hwnd
                                    ? text(fs::path(L"Unavailable: " + custom.title)) : Text("Open Minecraft Java or Lunar Client, or choose a window."));
        }
    }

    void RefreshWindows()
    {
        windows_ = misc::get_window_list();
        PublishWindows();
    }

    void PublishWindows()
    {
        filtered_windows_.clear();
        std::vector<Text> labels;
        for (const auto& entry : windows_)
        {
            if (fold(entry.title + L" " + entry.class_name).find(window_filter_) == std::wstring::npos)
                continue;
            filtered_windows_.push_back(entry);
            labels.push_back(text(fs::path(entry.title + L"  |  " + entry.class_name + L"  |  PID " +
                                           std::to_wstring(entry.proc_id))));
        }
        data_.set_windows(std::make_shared<TextModel>(std::move(labels)));
    }

    void RefreshProfiles()
    {
        profiles_ = config::list_profiles(misc::exe_path);
        std::vector<Text> labels;
        for (const auto& profile : profiles_)
            labels.push_back(text(profile.filename()));
        data_.set_profiles(std::make_shared<TextModel>(std::move(labels)));
    }

    void RecordingFile(const Text& name, const Text& extension, bool save)
    {
        const std::string filename(std::string_view{name});
        std::string suffix = clickrecorder::custom_extension ? std::string(std::string_view(extension)) : ".txt";
        if (!suffix.empty() && suffix.front() != '.')
            suffix.insert(suffix.begin(), '.');
        if (suffix.size() < 2 ||
            config::profile_path(misc::exe_path, path_from_utf8(filename)).empty() ||
            config::profile_path(misc::exe_path, path_from_utf8(filename + suffix)).empty())
        {
            data_.set_notice("Enter a valid recording name and extension.");
            return;
        }
        if (clickrecorder::enabled)
        {
            data_.set_notice("Stop recording before opening or saving a file.");
            return;
        }
        const bool ok = save ? p_clickRecorder->SaveFile(filename, suffix) : p_clickRecorder->LoadFile(filename, suffix);
        data_.set_notice(ok ? (save ? "Recording saved." : "Recording loaded.") : "Could not open the recording file.");
    }

    fs::path SoundPath(int index) const
    {
        if (index <= 0 || static_cast<size_t>(index) > clicksounds::sounds_list.size())
            return {};
        return fs::path(clicksounds::sounds_list[index - 1]);
    }

    void RefreshSounds()
    {
        p_SoundPlayer->GetAllCompatibleSounds(clicksounds::sounds_list);
        std::vector<Text> labels;
        if (!clicksounds::sounds_list.empty())
        {
            labels.emplace_back("None");
            for (const auto& sound : clicksounds::sounds_list)
                labels.push_back(text(fs::path(sound)));
        }
        data_.set_sound_files(std::make_shared<TextModel>(std::move(labels)));
        PublishSoundPairs();
    }

    void PublishSoundPairs()
    {
        std::vector<Text> labels;
        for (const auto& [down, up] : clicksounds::selected_clicksounds)
            labels.push_back(text(up.empty() ? down : fs::path(down.wstring() + L"  /  " + up.wstring())));
        data_.set_sound_pairs(std::make_shared<TextModel>(std::move(labels)));
        RefreshControls();
    }

    void AddSound(int down, int up)
    {
        auto press = SoundPath(down);
        auto release = SoundPath(up);
        if (press.empty())
            return;
        {
            std::lock_guard lock(clicksounds::selection_mutex);
            auto& sounds = clicksounds::selected_clicksounds;
            if (std::find(sounds.begin(), sounds.end(), clicksounds::ClickSounds{press, release}) != sounds.end())
                return;
            p_SoundPlayer->LoadSound(press);
            if (!release.empty())
                p_SoundPlayer->LoadSound(release);
            sounds.emplace_back(std::move(press), std::move(release));
        }
        PublishSoundPairs();
    }

    void RemoveSound(int index)
    {
        bool stop = false;
        {
            std::lock_guard lock(clicksounds::selection_mutex);
            auto& sounds = clicksounds::selected_clicksounds;
            if (index < 0 || static_cast<size_t>(index) >= sounds.size())
                return;
            const auto removed = sounds[index];
            sounds.erase(sounds.begin() + index);
            for (const auto& path : {removed.first, removed.second})
            {
                if (!path.empty() && std::none_of(sounds.begin(), sounds.end(), [&](const auto& pair) {
                    return pair.first == path || pair.second == path;
                }))
                    p_SoundPlayer->UnloadSound(path);
            }
            stop = sounds.empty() && clicksounds::enabled;
            if (stop)
                clicksounds::enabled = false;
        }
        if (stop)
            p_SoundPlayer->StopThread();
        PublishSoundPairs();
    }

    slint::ComponentHandle<BiscottoWindow>& window_;
    const Dashboard& data_;
    std::shared_ptr<TextModel> activation_;
    std::shared_ptr<TextModel> timings_;
    std::array<ControlGroup, 14> groups_;
    std::shared_ptr<slint::VectorModel<bool>> hotbar_ =
        std::make_shared<slint::VectorModel<bool>>(std::vector<bool>(9));
    std::vector<fs::path> profiles_;
    std::vector<misc::ProcInfo> windows_;
    std::vector<misc::ProcInfo> filtered_windows_;
    std::wstring window_filter_;
    slint::Timer timer_;
    const std::chrono::steady_clock::time_point start_time_ = std::chrono::steady_clock::now();
    std::chrono::steady_clock::time_point next_refresh_{};
    bool hidden_ = false;
};
}

void run_dashboard()
{
    auto window = BiscottoWindow::create();
    Controller controller(window);
    controller.Run();
}
}
