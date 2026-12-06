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
    misc::select_custom_window(window);
    show_process_list = false;
}

const char* backend_label(misc::MinecraftBackend backend)
{
    switch (backend)
    {
    case misc::MinecraftBackend::Lwjgl: return "Minecraft Java / LWJGL 2";
    case misc::MinecraftBackend::Glfw: return "Minecraft Java / GLFW";
    case misc::MinecraftBackend::Sdl: return "Minecraft Java / SDL3";
    case misc::MinecraftBackend::Unknown: return "Minecraft Java";
    default: return nullptr;
    }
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

    ImGui::Checkbox("use Windows input", &misc::use_mouse_event);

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
    ImGui::TextColored(ImColor(122, 122, 122), "Target window");

    ImGui::Separator();

    ImGui::SetNextItemWidth(-1);
    ImGui::Combo("##ClickingWindow", &misc::selected_click_window, misc::window_options, IM_ARRAYSIZE(misc::window_options));

    if (misc::selected_click_window == 2)
    {
        if (ImGui::Button("Choose window"))
        {
            windows = misc::get_window_list();
            show_process_list = true;
        }
    }

    const auto& target = misc::current_target();
    const auto& selection = misc::custom_window();
    if (target.hwnd)
    {
        ImGui::TextWrapped("%s", window_label(target.title).c_str());
        if (const char* backend = backend_label(target.minecraft))
            ImGui::TextDisabled("%s", backend);
    }
    else if (misc::selected_click_window == 2 && selection.hwnd)
        ImGui::TextWrapped("Window unavailable: %s", window_label(selection.title).c_str());
    else
        ImGui::TextDisabled("No target window");

    ImGui::EndChild();
}

void render_process_list()
{
    if (!show_process_list || misc::selected_click_window != 2)
        return;

    ImGui::SetNextWindowSize(ImVec2(460, 340), ImGuiCond_FirstUseEver);
    if (ImGui::Begin("Choose target window", &show_process_list, ImGuiWindowFlags_NoDocking))
    {
        static ImGuiTextFilter filter;
        if (ImGui::Button("Refresh"))
            windows = misc::get_window_list();
        ImGui::TextUnformatted("Filter by title or window class");
        filter.Draw("##WindowSearch", -1);
        ImGui::Separator();
        bool any_visible = false;
        for (const auto& window : windows)
        {
            const auto title = window_label(window.title);
            const auto class_name = window_label(window.class_name);
            if (!filter.PassFilter((title + " " + class_name).c_str()))
                continue;
            any_visible = true;
            ImGui::PushID(window.hwnd);
            const auto row = title + "###window";
            if (ImGui::Selectable(row.c_str(), misc::custom_window().hwnd == window.hwnd))
                select_window(window);
            const char* backend = backend_label(window.minecraft);
            ImGui::TextDisabled("%s  |  PID %lu", backend ? backend : class_name.c_str(), window.proc_id);
            ImGui::PopID();
            if (!show_process_list)
                break;
        }
        if (!any_visible)
            ImGui::TextDisabled("No matching windows");
    }
    ImGui::End();
}
}
