#include "pch.h"
#include "ui/Tabs.h"
#include "app/AppState.h"
#include "audio/SoundPlayer.h"
#include "audio/SoundSettings.h"
#include "clicker/Clicker.h"
#include "clicker/ClickerSettings.h"
#include "clicker/DoubleClicker.h"
#include "common/Helpers.h"
#include "input/Hotkeys.h"

#define IMGUI_DEFINE_MATH_OPERATORS
#include <imgui_internal.h>
#include <algorithm>

namespace biscotto::ui
{
namespace
{
void render_randomization_choice(int& selection)
{
    ImGui::SetNextItemWidth(-1);
    ImGui::Combo("##ClickTiming", &selection, clicker::randomization_options,
                 IM_ARRAYSIZE(clicker::randomization_options));
}

void render_left_clicker()
{
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(1, 3.5f));

    ImGui::BeginChild("left", ImVec2(ImGui::GetWindowSize().x, ImGui::GetWindowSize().y - 50));

    ImGui::Separator();

    if (ImGui::Checkbox("##Enable Left", &clicker::enabled))
    {
        if (clicker::enabled)
            p_clicker->StartThread();
        else p_clicker->StopThread();
    }

    ImGui::SameLine();
    ImGui::Text("enable");
    ImGui::SameLine();
    ImGui::TextColored(ImColor(51, 51, 51), "[%s]", input::key_label(clicker::key));

    if (ImGui::IsItemClicked())
        input::begin_key_binding(clicker::key, clicker::keycode);

    ImGui::Combo("##EnableOptions", &clicker::selected_enable_option, clicker::enable_options, IM_ARRAYSIZE(clicker::enable_options));
    render_randomization_choice(clicker::randomization_mode);
    ImGui::Spacing();

    if (clicker::one_slider)
    {
        ImGui::Text("average cps");
        ImGui::SliderInt("##cps", &clicker::cps, 5, 20, "%dcps");
    }
    else
    {
        int cps_limit = clicker::blatant_mode ? 100 : 20;

        ImGui::Text("min");

        if (ImGui::SliderInt("##Min", &clicker::mincps, 5, cps_limit, "%dcps"))
        {
            if (clicker::mincps > clicker::maxcps)
            {
                clicker::maxcps = clicker::mincps;
            }
        }

        ImGui::Text("max");
        if (ImGui::SliderInt("##Max", &clicker::maxcps, 5, cps_limit, "%dcps"))
        {
            if (clicker::maxcps < clicker::mincps)
            {
                clicker::mincps = clicker::maxcps;
            }
        }
    }

    ImGui::Spacing();

    ImGui::Checkbox("rmb lock", &clicker::rmb_lock);
    ImGui::Checkbox("when mouse visible", &clicker::inventory);
    if (ImGui::Checkbox("extended CPS range", &clicker::blatant_mode) && !clicker::blatant_mode)
    {
        if (clicker::maxcps > 20) clicker::maxcps = 20;
        if (clicker::mincps > 20) clicker::mincps = 20;
    }

    ImGui::Checkbox("prioritize higher cps", &clicker::higher_cps);
    ImGui::Checkbox("one slider", &clicker::one_slider);

    if (!options_found)
    {
        ImGui::PushItemFlag(ImGuiItemFlags_Disabled, true);
        ImGui::PushStyleVar(ImGuiStyleVar_Alpha, ImGui::GetStyle().Alpha / 2);
    }
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(1.f, 0.5f));
    ImGui::Checkbox("slot whitelist", &clicker::slot_whitelist);
    if (clicker::slot_whitelist) {
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0.7f, 1.f));
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(1.2f, 3.f));
        ImGui::SetCursorPosX(10);
        ImGui::Checkbox("##slot1", &clicker::whitelisted_slots[0]); ImGui::SameLine();
        ImGui::Checkbox("##slot2", &clicker::whitelisted_slots[1]); ImGui::SameLine();
        ImGui::Checkbox("##slot3", &clicker::whitelisted_slots[2]); ImGui::SameLine();
        ImGui::Checkbox("##slot4", &clicker::whitelisted_slots[3]); ImGui::SameLine();
        ImGui::Checkbox("##slot5", &clicker::whitelisted_slots[4]); ImGui::SameLine();
        ImGui::Checkbox("##slot6", &clicker::whitelisted_slots[5]); ImGui::SameLine();
        ImGui::Checkbox("##slot7", &clicker::whitelisted_slots[6]); ImGui::SameLine();
        ImGui::Checkbox("##slot8", &clicker::whitelisted_slots[7]); ImGui::SameLine();
        ImGui::Checkbox("##slot9", &clicker::whitelisted_slots[8]);
        ImGui::PopStyleVar();
        ImGui::PopStyleVar();
    }

    ImGui::PopStyleVar();

    if (!options_found)
    {
        ImGui::PopItemFlag();
        ImGui::PopStyleVar();
    }

    ImGui::PopStyleVar();

    ImGui::EndChild();
}

void render_right_clicker()
{
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(1, 3.5f));

    ImGui::BeginChild("right", ImVec2(ImGui::GetWindowSize().x, ImGui::GetWindowSize().y - 50));

    ImGui::Separator();

    if (ImGui::Checkbox("##Enable right", &clicker::r::right_enabled))
    {
        if (clicker::r::right_enabled)
            p_rightClicker->StartThread();
        else p_rightClicker->StopThread();
    }

    ImGui::SameLine();
    ImGui::Text("enable");
    ImGui::SameLine();

    ImGui::PushID("rightBindText");
    ImGui::TextColored(ImColor(51, 51, 51), "[%s]", input::key_label(clicker::r::right_key));
    ImGui::PopID();

    if (ImGui::IsItemClicked())
        input::begin_key_binding(clicker::r::right_key, clicker::r::right_keycode);

    ImGui::Combo("##EnableOptionsRight", &clicker::r::right_selected_enable_option, clicker::r::right_enable_options, IM_ARRAYSIZE(clicker::r::right_enable_options));
    render_randomization_choice(clicker::r::randomization_mode);

    ImGui::Spacing();

    ImGui::Text("min");
    if (ImGui::SliderInt("##Min right", &clicker::r::right_mincps, 5, 90, "%dcps"))
    {
        if (clicker::r::right_mincps > clicker::r::right_maxcps)
        {
            clicker::r::right_maxcps = clicker::r::right_mincps;
        }
    }
    ImGui::Text("max");
    if (ImGui::SliderInt("##Max right", &clicker::r::right_maxcps, 5, 90, "%dcps"))
    {
        if (clicker::r::right_maxcps < clicker::r::right_mincps)
        {
            clicker::r::right_mincps = clicker::r::right_maxcps;
        }
    }

    ImGui::Spacing();

    ImGui::Checkbox("##Inventory right", &clicker::r::right_inventory); ImGui::SameLine(); ImGui::Text("when mouse visible");
    ImGui::Checkbox("##Only Inventory right", &clicker::r::right_only_inventory); ImGui::SameLine(); ImGui::Text("only when mouse visible");
    if (!clicker::r::right_inventory && clicker::r::right_only_inventory) clicker::r::right_inventory = true;

    ImGui::PopStyleVar();
    ImGui::EndChild();
}

void render_click_sounds()
{
    std::lock_guard lock(clicksounds::selection_mutex);
    auto is_selected = [&](const std::string& sound) {
        return std::any_of(clicksounds::selected_clicksounds.begin(), clicksounds::selected_clicksounds.end(),
            [&sound](const std::pair<std::filesystem::path, std::filesystem::path>& pair) {
                return sound == pair.first || sound == pair.second;
            });
        };

    const auto update_click_sound_list = [&]() {
        p_SoundPlayer->GetAllCompatibleSounds(clicksounds::sounds_list);

        clicksounds::sounds_list.erase(
            std::remove_if(clicksounds::sounds_list.begin(), clicksounds::sounds_list.end(), is_selected),
            clicksounds::sounds_list.end());
        };

    if (clicksounds::selected_clicksounds.empty())
    {
        ImGui::PushItemFlag(ImGuiItemFlags_Disabled, true);
        ImGui::PushStyleVar(ImGuiStyleVar_Alpha, 0.5f);
    }
    if (ImGui::Checkbox("enabled", &clicksounds::enabled)) {
        if (clicksounds::enabled)
            p_SoundPlayer->StartThread();
        else
            p_SoundPlayer->StopThread();
    }
    if (clicksounds::selected_clicksounds.empty())
    {
        ImGui::PopItemFlag();
        ImGui::PopStyleVar();
    }

    ImGui::Checkbox("custom output device", &clicksounds::use_custom_output);

    ImGui::Text("selected: (%zu)", clicksounds::selected_clicksounds.size());
    ImGui::SameLine(0, 55);
    if (ImGui::Button("refresh"))
    {
        update_click_sound_list();
    }

    ImGui::BeginChild("##SelectedSoundsList", ImVec2(ImGui::GetWindowSize().x - 15, 100), true);

    if (!clicksounds::selected_clicksounds.empty())
    {
        static size_t popup_selection_index = 0;

        for (size_t i = 0; i < clicksounds::selected_clicksounds.size(); i++)
        {
            auto& [mouse_down, mouse_up] = clicksounds::selected_clicksounds[i];

            if (!mouse_up.empty())
            {
                const static ImVec4 previous_text_col = ImGui::GetStyleColorVec4(ImGuiCol_Text);
                static ImVec4 text_col = previous_text_col;
                ImGui::PushStyleColor(ImGuiCol_Text, text_col);
                ImGui::Text("[%zu] D:%s | U:%s", i, mouse_down.string().c_str(), mouse_up.string().c_str());
                ImGui::PopStyleColor();
                if (ImGui::IsItemClicked())
                {
                    std::swap(mouse_down, mouse_up);
                }
                else if (ImGui::IsItemClicked(ImGuiMouseButton_Right))
                {
                    popup_selection_index = i;
                    ImGui::OpenPopup("POPUP_SEL_CLICKSOUNDS_OPTION");
                }
                if (ImGui::IsItemHovered())
                {
                    text_col = { 1, 1, 1, 1 };

                    if (!ImGui::IsPopupOpen("POPUP_SEL_CLICKSOUNDS_OPTION"))
                    {
                        ImGui::BeginTooltip();
                        ImGui::Text("[%zu] mousedown:%s | mouseup:%s", i, mouse_down.string().c_str(), mouse_up.string().c_str());
                        ImGui::EndTooltip();
                    }
                }
                else
                {
                    text_col = previous_text_col;
                }
            }
            else
            {
                ImGui::Text("[%zu] %s", i, mouse_down.string().c_str());

                if (ImGui::BeginDragDropSource(ImGuiDragDropFlags_SourceAllowNullID))
                {
                    ImGui::SetDragDropPayload("DND_SEL_CLICKSOUND", &i, sizeof(i));
                    ImGui::Text("%s", mouse_down.string().c_str());
                    ImGui::EndDragDropSource();
                }

                if (ImGui::BeginDragDropTarget())
                {
                    const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("DND_SEL_CLICKSOUND", ImGuiDragDropFlags_SourceAllowNullID);
                    bool linked = false;
                    if (payload && payload->DataSize == sizeof(size_t))
                    {
                        const auto source = *static_cast<const size_t*>(payload->Data);
                        if (i != source && source < clicksounds::selected_clicksounds.size())
                        {
                            auto& sound = clicksounds::selected_clicksounds[source];
                            if (sound.second.empty())
                            {
                                mouse_up = sound.first;
                                clicksounds::selected_clicksounds.erase(clicksounds::selected_clicksounds.begin() + source);
                                linked = true;
                            }
                        }
                    }

                    ImGui::EndDragDropTarget();
                    if (linked)
                        break;
                }
            }

            ImGui::SameLine();

            ImGui::PushID(static_cast<int>(i));
            if (ImGui::Button("X"))
            {
                p_SoundPlayer->UnloadSound(mouse_down);
                if (!mouse_up.empty())
                    p_SoundPlayer->UnloadSound(mouse_up);

                clicksounds::selected_clicksounds.erase(clicksounds::selected_clicksounds.begin() + i);
                update_click_sound_list();
            }
            ImGui::PopID();
        }

        if (ImGui::BeginPopup("POPUP_SEL_CLICKSOUNDS_OPTION"))
        {
            if (popup_selection_index >= clicksounds::selected_clicksounds.size())
            {
                ImGui::CloseCurrentPopup();
                ImGui::EndPopup();
            }
            else
            {
                auto& [down, up] = clicksounds::selected_clicksounds[popup_selection_index];
                ImGui::TextColored({ 1, 1, 1, 0.6f }, "%s | %s", down.string().c_str(), up.string().c_str());
                ImGui::Separator();

                if (ImGui::MenuItem("unlink", nullptr, false, !up.empty()))
                {
                    auto unlinked = std::move(up);
                    up.clear();
                    clicksounds::selected_clicksounds.emplace_back(std::move(unlinked), std::filesystem::path{});
                    update_click_sound_list();
                }
                else if (ImGui::MenuItem("swap", nullptr, false, !up.empty()))
                    std::swap(down, up);
                else if (ImGui::MenuItem("unselect"))
                {
                    p_SoundPlayer->UnloadSound(down);
                    if (!up.empty())
                        p_SoundPlayer->UnloadSound(up);
                    clicksounds::selected_clicksounds.erase(clicksounds::selected_clicksounds.begin() + popup_selection_index);
                    update_click_sound_list();
                }
                ImGui::EndPopup();
            }
        }
    }
    else
    {
        ImGui::TextColored(ImVec4(1, 0, 0, 1), "no sounds selected");
        if (clicksounds::enabled)
        {
            clicksounds::enabled = false;
            p_SoundPlayer->StopThread();
        }
    }

    ImGui::Separator();

    if (clicksounds::sounds_list.empty())
    {
        ImGui::TextColored(ImVec4(1, 0, 0, 1), "no files found");
    }
    else
    {
        static int selected_item = 0;

        for (size_t i = 0; i < clicksounds::sounds_list.size(); i++) {
            const bool is_selected = (selected_item == i);
            if (ImGui::Selectable(clicksounds::sounds_list[i].c_str(), is_selected))
            {
                selected_item = i;
            }
            if (ImGui::IsItemFocused() && ImGui::IsMouseDoubleClicked(0))
            {
                clicksounds::selected_clicksounds.emplace_back(clicksounds::sounds_list[i], std::filesystem::path());

                p_SoundPlayer->LoadSound(clicksounds::sounds_list[i]);

                update_click_sound_list();
            }
        }
    }

    ImGui::EndChild(); //clicksounds

    if (!clicksounds::use_custom_output)
    {
        ImGui::PushItemFlag(ImGuiItemFlags_Disabled, true);
        ImGui::PushStyleVar(ImGuiStyleVar_Alpha, 0.5f);
    }

    if (ImGui::BeginCombo("##OutputDevices", clicksounds::selected_device.c_str()))
    {
        for (size_t i = 0; i < clicksounds::audio_device_list.size(); i++)
        {
            bool selected = (clicksounds::selected_device == clicksounds::audio_device_list[i]);
            if (ImGui::Selectable(clicksounds::audio_device_list[i].c_str(), selected))
            {
                clicksounds::selected_device = clicksounds::audio_device_list[i];
                clicksounds::selected_device_ID = i;
                p_SoundPlayer->SetDeviceID(clicksounds::selected_device_ID);
            //  p_SoundPlayer->get_audioDevVol(&clicksounds::volume);
            }
            if (selected)
                ImGui::SetItemDefaultFocus();
        }
        ImGui::EndCombo();
    }

    ImGui::Checkbox("randomize volume", &clicksounds::randomize_volume);

    if (clicksounds::randomize_volume)
    {
        ImGui::Text("min");
        if (ImGui::SliderInt("##minVol", &clicksounds::volume_min, 5, 50, ""))
        {
            if (clicksounds::volume_min > clicksounds::volume_max)
            {
                clicksounds::volume_max = clicksounds::volume_min;
            }
        }
        ImGui::Text("max");
        if (ImGui::SliderInt("##maxVol", &clicksounds::volume_max, 5, 50, ""))
        {
            if (clicksounds::volume_max < clicksounds::volume_min)
            {
                clicksounds::volume_min = clicksounds::volume_max;
            }
        }
    }
    else
    {
        ImGui::SliderInt("##volSlider", &clicksounds::volume_percent, 5, 50, "");
    }

    if (!clicksounds::use_custom_output)
    {
        ImGui::PopItemFlag();
        ImGui::PopStyleVar();
    }

    //temp
#ifdef _DEBUG
    ImGui::Text("Press for Test");
    if (ImGui::IsItemHovered())
    {
        static bool once = false;
        static std::filesystem::path mouse_up_sound;
        if (ImGui::IsMouseDown(ImGuiMouseButton_Left))
        {
            if (!once && !clicksounds::selected_clicksounds.empty())
            {
                const auto& sound = clicksounds::selected_clicksounds[random_int(0, static_cast<int>(clicksounds::selected_clicksounds.size() - 1))];
                mouse_up_sound = sound.second;
                p_SoundPlayer->TriggerSoundPlay(sound.first);
                once = true;
            }
        }
        else
        {
            if (once)
            {
                if (!mouse_up_sound.empty())
                    p_SoundPlayer->TriggerSoundPlay(mouse_up_sound);

                once = false;
            }
        }
    }
#endif
}

void render_double_clicker()
{
    if (ImGui::Checkbox("enabled", &double_clicker::enabled))
    {
        if (double_clicker::enabled)
            p_doubleClicker->StartThread();
        else
            p_doubleClicker->StopThread();
    }
    ImGui::SameLine(); ImGui::TextColored(ImColor(51, 51, 51), "[%s]", input::key_label(double_clicker::key));
    if (ImGui::IsItemClicked())
        input::begin_key_binding(double_clicker::key, double_clicker::keycode);

    ImGui::Text("delay");
    ImGui::SliderInt("##delay", &double_clicker::delay, 0, 200, "%dms");
    ImGui::Spacing();

    ImGui::Text("chance");
    ImGui::SliderInt("##chance", &double_clicker::chance, 1, 100, "%d%%");
    ImGui::Spacing();

    ImGui::Text("min interval");
    if (ImGui::SliderInt("##min interval", &double_clicker::min_interval, 1, 15, "%dms"))
    {
        if (double_clicker::min_interval > double_clicker::max_interval)
        {
            double_clicker::max_interval = double_clicker::min_interval;
        }
    }
    ImGui::Spacing();

    ImGui::Text("max interval");
    if (ImGui::SliderInt("##max interval", &double_clicker::max_interval, 1, 15, "%dms"))
    {
        if (double_clicker::max_interval < double_clicker::min_interval)
        {
            double_clicker::min_interval = double_clicker::max_interval;
        }
    }

    if (double_clicker::min_interval > double_clicker::max_interval) double_clicker::max_interval = double_clicker::min_interval;
}
}

void render_clicker_tab()
{
    static int clickertab = 0;
    static int clickertab2 = 0;
    ImGui::BeginChild("clicker", ImVec2(ImGui::GetWindowSize().x / 2 - 30, 310), true);
    ImGui::SetCursorPosX(ImGui::GetWindowSize().x / 2 - 50);
    ImGui::BeginTabBar("##ClickerTabs");

    if (clickertab2 != 0) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.45, 0.45, 0.45, 1));
    if (ImGui::BeginTabItem("left")) { clickertab = 0; ImGui::EndTabItem(); }
    if (clickertab2 != 0) ImGui::PopStyleColor();

    if (clickertab2 != 1) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.45, 0.45, 0.45, 1));
    if (ImGui::BeginTabItem("right")) { clickertab = 1; ImGui::EndTabItem(); }
    if (clickertab2 != 1)ImGui::PopStyleColor();
    clickertab2 = clickertab;
    ImGui::EndTabBar();

    if (clickertab == 0)
        render_left_clicker();
    else
        render_right_clicker();
    ImGui::EndChild();

    ImGui::SameLine();

    //CLICKSOUNDS & DOUBLECLICKER
    static int clickertabmisc = 0;
    static int clickertabmisc2 = 0;
    ImGui::SetCursorPosX(ImGui::GetWindowSize().x - ImVec2(ImGui::GetWindowSize().x / 2 - 30, 200).x - 20);
    ImGui::BeginChild("##ClickerExtraOptions", ImVec2(ImGui::GetWindowSize().x / 2 - 30, 310), true);

    if (ImGui::BeginTabBar("##ClickerOthers"))
    {
        if (clickertabmisc2 != 0) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.45, 0.45, 0.45, 1));
        if (ImGui::BeginTabItem("clicksounds")) { clickertabmisc = 0; ImGui::EndTabItem(); }
        if (clickertabmisc2 != 0) ImGui::PopStyleColor();

        if (clickertabmisc2 != 1) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.45, 0.45, 0.45, 1));
        if (ImGui::BeginTabItem("double clicker")) { clickertabmisc = 1; ImGui::EndTabItem(); }
        if (clickertabmisc2 != 1) ImGui::PopStyleColor();
        clickertabmisc2 = clickertabmisc;

        ImGui::EndTabBar();
    }

    ImGui::Separator();

    if (clickertabmisc == 0)
        render_click_sounds();
    else
        render_double_clicker();
    ImGui::EndChild();
}
}
