#include "pch.h"
#include "app/Startup.h"

#include "app/AppState.h"
#include "audio/SoundPlayer.h"
#include "audio/SoundSettings.h"
#include "clicker/Clicker.h"
#include "clicker/ClickRecorder.h"
#include "clicker/DoubleClicker.h"
#include "clicker/Jitter.h"
#include "common/Helpers.h"
#include "common/Logger.h"
#include "config/Config.h"
#include "input/MinecraftHotbar.h"

namespace biscotto
{
void load_startup_settings()
{
    misc::exe_path = get_exe_path().parent_path();
    if (!p_SoundPlayer->GetAllOutputDevices(clicksounds::audio_device_list))
        LOG_ERROR("[Startup] Could not enumerate audio devices");
    p_SoundPlayer->GetAllCompatibleSounds(clicksounds::sounds_list);

    const auto app_data_size = GetEnvironmentVariableW(L"APPDATA", nullptr, 0);
    if (app_data_size != 0)
    {
        std::wstring app_data(app_data_size, L'\0');
        const auto written = GetEnvironmentVariableW(L"APPDATA", app_data.data(), app_data_size);
        if (written != 0 && written < app_data_size)
        {
            app_data.resize(written);
            std::ifstream options(std::filesystem::path(app_data) / ".minecraft" / "options.txt");
            hotbar_virtual_keycodes = input::read_minecraft_hotbar(options);
        }
    }

    options_found = !hotbar_virtual_keycodes.empty();
    if (!options_found)
        LOG_DEBUG("[Startup] Minecraft hotbar keys unavailable");

    const auto profiles = config::list_profiles(misc::exe_path);
    if (profiles.size() == 1)
        config::load_profile(profiles.front());
}

void stop_workers()
{
    p_clicker->StopThread();
    p_rightClicker->StopThread();
    p_doubleClicker->StopThread();
    p_clickRecorder->StopRecordingThread();
    p_clickRecorder->StopPlaybackThread();
    p_Jitter->StopThread();
    p_SoundPlayer->StopThread();
}
}
