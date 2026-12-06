#include "pch.h"
#include "ui/Tabs.h"
#include "app/AppState.h"
#include "clicker/ClickerSettings.h"
#include "clicker/Jitter.h"
#include "input/Hotkeys.h"
#include "platform/Windows.h"
#include "ui/Theme.h"

#include <algorithm>
#include <imgui.h>

namespace biscotto::ui
{
namespace
{
bool show_process_list = false;
float previous_color[4]{};
std::vector<misc::ProcInfo> windows;

std::string window_label(const std::wstring& title)
{
    return std::filesystem::path(title).u8string();
}

void select_window(const misc::ProcInfo& window)
{
    misc::custom_window_title = window.title;
    misc::pid = window.proc_id;
    clicking_window = window.hwnd;
    show_process_list = false;
}
}

void render_options_tab()
{
    ImGui::BeginChild("misc", ImVec2(ImGui::GetWindowSize().x / 2 - 30, 310), true);
    ImGui::SetCursorPosX((ImGui::GetWindowSize().x / 2) - ImGui::CalcTextSize("misc").x + 10);
    ImGui::TextColored(ImColor(122, 122, 122), "misc");

    ImGui::Separator();

    ImGui::Checkbox("beep on toggle", &misc::beep_on_toggle);
    if (ImGui::Checkbox("compatibility mode", &misc::compatibility_mode))
        SetPriorityClass(GetCurrentProcess(), misc::compatibility_mode ? ABOVE_NORMAL_PRIORITY_CLASS : NORMAL_PRIORITY_CLASS);

    ImGui::Checkbox("use mouse_event", &misc::use_mouse_event);

    ImGui::Text("hide bind"); ImGui::SameLine(); ImGui::TextColored(ImColor(51, 51, 51), "[%s]", input::key_label(misc::hide_key));
    if (ImGui::IsItemClicked())
        input::begin_key_binding(misc::hide_key, misc::keycode);

    ImGui::ColorPicker3("##GuiCol", theme::main_col);

    if (ImGui::Checkbox("loop hue color", &theme::hue_loop_mode))
    {
        if (theme::hue_loop_mode)
            std::copy(std::begin(theme::main_col), std::end(theme::main_col), previous_color);
        else
            std::copy(std::begin(previous_color), std::end(previous_color), theme::main_col);
    }

    if (theme::hue_loop_mode)
        ImGui::SliderFloat("##hue loop speed", &theme::speed, 0.01, 1);

    ImGui::EndChild();

    ImGui::SameLine();

    ImGui::SetCursorPosX(ImGui::GetWindowSize().x - ImVec2(ImGui::GetWindowSize().x / 2 - 30, 200).x - 20);
    ImGui::BeginChild("jitter", ImVec2(ImGui::GetWindowSize().x / 2 - 30, 160), true);
    ImGui::SetCursorPosX(ImGui::GetWindowSize().x / 2 - ImGui::CalcTextSize("jitter").x + 16);
    ImGui::TextColored(ImColor(122, 122, 122), "jitter");

    ImGui::Separator();

    if (ImGui::Checkbox("enable", &jitter::enabled))
    {
        if (jitter::enabled)
            p_Jitter->StartThread();
        else
            p_Jitter->StopThread();
    }
    ImGui::Text("intensity X");
    ImGui::SliderInt("##intensityx", &jitter::intensity_X, 1, 10);
    ImGui::Text("intensity Y");
    ImGui::SliderInt("##intensityy", &jitter::intensity_Y, 1, 10);
    ImGui::Spacing();
    ImGui::Text("chance");
    ImGui::SliderInt("##Chance", &jitter::chance, 1, 100, "%d%%");

    ImGui::EndChild();

    ImGui::SetCursorPosX(ImGui::GetWindowSize().x - ImVec2(ImGui::GetWindowSize().x / 2 - 30, 200).x - 20);
    ImGui::SetCursorPosY(230);
    ImGui::BeginChild("custom window",ImVec2(ImGui::GetWindowSize().x / 2 - 30, 140), true);
    ImGui::SetCursorPosX((ImGui::GetWindowSize().x / 2) - ImGui::CalcTextSize("custom window").x + 10);
    ImGui::TextColored(ImColor(122, 122, 122), "    custom window");

    ImGui::Separator();

    ImGui::Combo("##ClickingWindow", &misc::selected_click_window, misc::window_options, IM_ARRAYSIZE(misc::window_options));

    if (misc::selected_click_window == 2)
    {
        auto title = window_label(misc::custom_window_title);
        ImGui::InputText("##CustomWindowName", title.data(), title.size() + 1, ImGuiInputTextFlags_ReadOnly);
        ImGui::SameLine();
        if (ImGui::Button("..."))
        {
            windows = misc::get_window_list();
            show_process_list = !show_process_list;
        }
    }

    if (clicking_window == NULL)
        ImGui::TextColored(ImVec4(205, 0, 0, 255), "no active window found");
    else
        ImGui::TextColored(ImColor(0, 205, 0), "Clicking on PID: %lu", misc::pid);

    ImGui::EndChild();
}

void render_process_list()
{
    if (!show_process_list || misc::selected_click_window != 2)
        return;

    if (ImGui::Begin("Process List", &show_process_list, ImGuiWindowFlags_NoDocking))
    {
        if (ImGui::Button("refresh"))
            windows = misc::get_window_list();
        static HWND selected = nullptr;
        for (const auto& window : windows)
        {
            ImGui::PushID(window.hwnd);
            if (ImGui::Selectable(window_label(window.title).c_str(), selected == window.hwnd,
                                  ImGuiSelectableFlags_AllowDoubleClick))
            {
                selected = window.hwnd;
                if (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left))
                    select_window(window);
            }
            if (selected == window.hwnd && ImGui::Button("select as active"))
                select_window(window);
            ImGui::PopID();
        }
    }
    ImGui::End();
}
}
