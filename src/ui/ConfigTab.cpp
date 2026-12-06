#include "pch.h"
#include "ui/Tabs.h"

#include "app/AppState.h"
#include "config/Config.h"

#include <algorithm>
#include <array>
#include <imgui.h>

namespace biscotto::ui
{
void render_config_tab()
{
    namespace fs = std::filesystem;
    static auto profiles = config::list_profiles(misc::exe_path);
    static fs::path selected = profiles.empty() ? fs::path{} : profiles.front();
    static std::array<char, 1024> name = [] {
        std::array<char, 1024> buffer{};
        const auto initial_name = selected.empty() ? "config" : selected.stem().u8string();
        std::copy(initial_name.begin(), initial_name.end(), buffer.begin());
        return buffer;
    }();
    static const char* status = "";

    ImGui::BeginChild("##Configs", ImVec2(ImGui::GetWindowSize().x / 2 - 30, 310), true);
    ImGui::TextUnformatted("configs");
    ImGui::Separator();
    ImGui::BeginChild("##ConfigBox", ImVec2(0, 150), true);
    if (profiles.empty())
        ImGui::TextUnformatted("No profiles found");
    for (const auto& profile : profiles)
    {
        if (ImGui::Selectable(profile.filename().u8string().c_str(), selected == profile))
        {
            selected = profile;
            const auto stem = profile.stem().u8string();
            std::copy(stem.begin(), stem.end(), name.begin());
            name[stem.size()] = '\0';
            status = "";
        }
    }
    ImGui::EndChild();
    ImGui::SetNextItemWidth(-1);
    if (ImGui::InputText("##ProfileName", name.data(), name.size()))
    {
        selected.clear();
        status = "";
    }
    if (ImGui::Button("Refresh"))
        profiles = config::list_profiles(misc::exe_path);
    ImGui::EndChild();

    ImGui::SameLine();
    ImGui::BeginChild("##ConfigOptions", ImVec2(ImGui::GetWindowSize().x / 2 - 30, 155), true);
    ImGui::TextUnformatted("options");
    ImGui::Separator();

    const auto new_path = config::profile_path(misc::exe_path, fs::u8path(name.data()));
    auto existing = selected;
    if (existing.empty() && !new_path.empty())
    {
        const auto stem = new_path.stem().wstring();
        for (const auto& profile : profiles)
        {
            if (_wcsicmp(profile.stem().c_str(), stem.c_str()) == 0)
            {
                existing = profile;
                if (_wcsicmp(profile.extension().c_str(), new_path.extension().c_str()) == 0)
                    break;
            }
        }
    }

    ImGui::BeginDisabled(existing.empty());
    if (ImGui::Button("Load"))
        status = config::load_profile(existing) ? "Profile loaded" : "Could not load profile";
    ImGui::EndDisabled();

    ImGui::SameLine();
    ImGui::BeginDisabled(new_path.empty());
    if (ImGui::Button(existing.empty() ? "Create" : "Save"))
    {
        if (config::save_profile(new_path))
        {
            profiles = config::list_profiles(misc::exe_path);
            selected = new_path;
            status = "Profile saved";
        }
        else
            status = "Could not save profile";
    }
    ImGui::EndDisabled();
    ImGui::TextWrapped("%s", status);
    ImGui::EndChild();
}
}
