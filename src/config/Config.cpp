#include "pch.h"
#include "config/Config.h"

#include "app/AppState.h"
#include "clicker/Clicker.h"
#include "clicker/ClickerSettings.h"
#include "clicker/ClickRecorder.h"
#include "clicker/DoubleClicker.h"
#include "clicker/Jitter.h"
#include "common/Logger.h"
#include "common/Helpers.h"
#include "ui/Theme.h"

#include <algorithm>
#include <json.hpp>

namespace biscotto::config
{
namespace
{
using json = nlohmann::json;
namespace fs = std::filesystem;
constexpr wchar_t profile_extension[] = L".biscotto";
constexpr wchar_t legacy_extension[] = L".toad";

template<typename Field>
void visit_profile_fields(Field field)
{
    field("lcpsmin", clicker::mincps);
    field("lcpsmax", clicker::maxcps);
    field("lcps", clicker::cps);
    field("rcpsmin", clicker::r::right_mincps);
    field("rcpsmax", clicker::r::right_maxcps);
    field("lenabled", clicker::enabled);
    field("higher_cps", clicker::higher_cps);
    field("blatant_mode", clicker::blatant_mode);
    field("rmb_lock", clicker::rmb_lock);
    field("linventory", clicker::inventory);
    field("lkeycode", clicker::keycode);
    field("lkey", clicker::key);
    field("lenableoption", clicker::selected_enable_option);
    field("left_randomization", clicker::randomization_mode);
    field("lone_slider", clicker::one_slider);
    field("dclicker_key", double_clicker::key);
    field("dclicker_keycode", double_clicker::keycode);
    field("dclicker_enabled", double_clicker::enabled);
    field("dclicker_delay", double_clicker::delay);
    field("dmin_interval", double_clicker::min_interval);
    field("dmax_interval", double_clicker::max_interval);
    field("dclicker_chance", double_clicker::chance);
    field("slot_whitelist", clicker::slot_whitelist);
    for (size_t slot = 0; slot < std::size(clicker::whitelisted_slots); ++slot)
        field("Slot" + std::to_string(slot), clicker::whitelisted_slots[slot]);
    field("renabled", clicker::r::right_enabled);
    field("rkeycode", clicker::r::right_keycode);
    field("rkey", clicker::r::right_key);
    field("rmincps", clicker::r::right_mincps);
    field("rmaxcps", clicker::r::right_maxcps);
    field("rinventory", clicker::r::right_inventory);
    field("ronlyinventory", clicker::r::right_only_inventory);
    field("renableoption", clicker::r::right_selected_enable_option);
    field("right_randomization", clicker::r::randomization_mode);
    field("beep_on_toggle", misc::beep_on_toggle);
    field("compatibility_mode", misc::compatibility_mode);
    field("use_mouse_event", misc::use_mouse_event);
    field("hide_key", misc::hide_key);
    field("hide_keycode", misc::keycode);
    field("selected_click_window", misc::selected_click_window);
    field("main_colr", theme::main_col[0]);
    field("main_colg", theme::main_col[1]);
    field("main_colb", theme::main_col[2]);
    field("custom_accent", theme::custom_accent);
    field("cycle_hue", theme::hue_loop_mode);
    field("hue_speed", theme::speed);
    field("jenabled", jitter::enabled);
    field("jyintensity", jitter::intensity_Y);
    field("jxintensity", jitter::intensity_X);
    field("jchance", jitter::chance);
    field("crenabled", clickrecorder::enabled);
    field("crinventory", clickrecorder::inventory);
    field("crkey", clickrecorder::key);
    field("crkeycode", clickrecorder::keycode);
    field("crplenabled", clickrecorder::playback_enabled);
    field("crplkey", clickrecorder::key_playback);
    field("crplkeycode", clickrecorder::keycode_playback);
    field("crext", clickrecorder::custom_extension);
    field("crrandstart", clickrecorder::randomize_start_point);
    field("crmultiplier", clickrecorder::multiplier);
    field("crskipdelay", clickrecorder::skip_delay);
    field("crskipdelayenabled", clickrecorder::skip_on_delay);
    field("crautounbind", clickrecorder::auto_unbind);
}

template<typename T>
void read_field(const json& data, const std::string& key, T& value)
{
    const auto entry = data.find(key);
    if (entry == data.end())
        return;

    try
    {
        value = entry->get<T>();
    }
    catch (const json::exception& error)
    {
        LOG_ERRORF("[Config] Invalid value for %s: %s", key.c_str(), error.what());
    }
}

void clamp_interval(int& minimum, int& maximum, int low, int high)
{
    minimum = std::clamp(minimum, low, high);
    maximum = std::clamp(maximum, low, high);
    if (minimum > maximum)
        std::swap(minimum, maximum);
}

void validate_settings()
{
    clicker::cps = std::clamp(clicker::cps, 5, 20);
    clamp_interval(clicker::mincps, clicker::maxcps, 5, clicker::blatant_mode ? 100 : 20);
    clamp_interval(clicker::r::right_mincps, clicker::r::right_maxcps, 5, 90);
    clamp_interval(double_clicker::min_interval, double_clicker::max_interval, 1, 15);
    double_clicker::delay = std::clamp(double_clicker::delay, 0, 200);
    double_clicker::chance = std::clamp(double_clicker::chance, 1, 100);
    jitter::intensity_X = std::clamp(jitter::intensity_X, 1, 10);
    jitter::intensity_Y = std::clamp(jitter::intensity_Y, 1, 10);
    jitter::chance = std::clamp(jitter::chance, 1, 100);
    clickrecorder::multiplier = std::clamp(clickrecorder::multiplier, 1.0f, 2.0f);
    clickrecorder::skip_delay = std::max(clickrecorder::skip_delay, 0.0);
    clicker::selected_enable_option = std::clamp(clicker::selected_enable_option, 0, 2);
    clicker::r::right_selected_enable_option = std::clamp(clicker::r::right_selected_enable_option, 0, 2);
    if (clicker::randomization_mode < clicker::randomizations ||
        clicker::randomization_mode > clicker::no_randomizations)
        clicker::randomization_mode = clicker::randomizations;
    if (clicker::r::randomization_mode < clicker::randomizations ||
        clicker::r::randomization_mode > clicker::no_randomizations)
        clicker::r::randomization_mode = clicker::randomizations;
    misc::selected_click_window = std::clamp(misc::selected_click_window, 0, 2);
}
}

bool load_profile(const fs::path& path)
{
    std::ifstream input(path);
    if (!input)
    {
        LOG_ERRORF("[Config] Could not open %s", path_to_utf8(path).c_str());
        return false;
    }

    json data;
    try
    {
        data = json::parse(input);
    }
    catch (const json::parse_error& error)
    {
        LOG_ERRORF("[Config] %s: %s", path_to_utf8(path).c_str(), error.what());
        return false;
    }
    if (!data.is_object())
    {
        LOG_ERROR("[Config] Expected a JSON object");
        return false;
    }

    // Workers read these settings during playback and clicking.
    p_clicker->StopThread();
    p_rightClicker->StopThread();
    p_doubleClicker->StopThread();
    p_Jitter->StopThread();
    p_clickRecorder->StopRecordingThread();
    p_clickRecorder->StopPlaybackThread();

    // Older versions also wrote these aliases for right-click speed.
    read_field(data, "rcpsmin", clicker::r::right_mincps);
    read_field(data, "rcpsmax", clicker::r::right_maxcps);
    clicker::inventory = clicker::default_allow_visible_cursor;
    clicker::r::right_inventory = clicker::default_allow_visible_cursor;
    clicker::r::right_only_inventory = false;
    clicker::randomization_mode = clicker::randomizations;
    clicker::r::randomization_mode = clicker::randomizations;
    visit_profile_fields([&](const std::string& key, auto& value) { read_field(data, key, value); });
    validate_settings();
    clicker::publish_settings();

    if (clicker::enabled)
        p_clicker->StartThread();
    if (clicker::r::right_enabled)
        p_rightClicker->StartThread();
    if (double_clicker::enabled)
        p_doubleClicker->StartThread();
    if (jitter::enabled)
        p_Jitter->StartThread();
    if (clickrecorder::enabled)
    {
        clickrecorder::record_status = clickrecorder::recordStatus::AWAITING_FOR_CLICK;
        p_clickRecorder->StartRecordingThread();
    }
    else
        clickrecorder::record_status = clickrecorder::recordStatus::NOT_RECORDING;
    if (clickrecorder::playback_enabled)
        p_clickRecorder->StartPlaybackThread();

    return true;
}

bool save_profile(const fs::path& path)
{
    if (path.empty())
        return false;

    json data;
    visit_profile_fields([&](const std::string& key, const auto& value) { data[key] = value; });
    const auto encoded = data.dump(2, ' ', false, json::error_handler_t::replace);

    wchar_t temporary[MAX_PATH]{};
    if (!GetTempFileNameW(path.parent_path().c_str(), L"bsc", 0, temporary))
    {
        LOG_ERRORF("[Config] Could not create a temporary file for %s", path_to_utf8(path).c_str());
        return false;
    }

    std::ofstream output{fs::path(temporary)};
    output << encoded << '\n';
    output.close();
    if (output && MoveFileExW(temporary, path.c_str(), MOVEFILE_REPLACE_EXISTING))
        return true;

    DeleteFileW(temporary);
    LOG_ERRORF("[Config] Could not save %s", path_to_utf8(path).c_str());
    return false;
}

std::vector<fs::path> list_profiles(const fs::path& directory)
{
    std::vector<fs::path> profiles;
    std::error_code error;
    const fs::directory_iterator end;
    for (fs::directory_iterator entry(directory, error); !error && entry != end; entry.increment(error))
    {
        const auto extension = entry->path().extension().wstring();
        std::error_code entry_error;
        if ((_wcsicmp(extension.c_str(), profile_extension) == 0 ||
             _wcsicmp(extension.c_str(), legacy_extension) == 0) && entry->is_regular_file(entry_error))
            profiles.push_back(entry->path());
    }
    std::sort(profiles.begin(), profiles.end());
    return profiles;
}

fs::path profile_path(const fs::path& directory, const fs::path& name)
{
    const auto& text = name.native();
    if (text.empty() || text.size() > 255 - std::size(profile_extension) + 1 ||
        text.back() == L'.' || text.back() == L' ' ||
        text.find_first_of(L"<>:\"/\\|?*") != std::wstring::npos ||
        std::any_of(text.begin(), text.end(), [](wchar_t ch) { return ch < 32; }))
        return {};

    auto result = directory / name;
    result += profile_extension;
    return result;
}
}
