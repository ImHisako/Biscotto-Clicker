#include "pch.h"
#include "ui/GUI.h"

#include "app/AppState.h"
#include "app/Product.h"
#include "ui/Tabs.h"
#include "ui/Theme.h"

#include <algorithm>
#include <cmath>
#include <imgui.h>

namespace biscotto::ui
{
namespace
{
void apply_theme(float delta_time)
{
    float hue, saturation, brightness;
    ImGui::ColorConvertRGBtoHSV(theme::main_col[0], theme::main_col[1], theme::main_col[2],
                               hue, saturation, brightness);
    if (theme::hue_loop_mode)
    {
        static float loop_hue = 0.0f;
        loop_hue = std::fmod(loop_hue + theme::speed * delta_time, 1.0f);
        hue = loop_hue;
        ImGui::ColorConvertHSVtoRGB(hue, saturation, brightness,
                                   theme::main_col[0], theme::main_col[1], theme::main_col[2]);
    }

    const auto shade = [&](float offset, float alpha = 1.0f) {
        ImVec4 color(0, 0, 0, alpha);
        ImGui::ColorConvertHSVtoRGB(hue, saturation, std::clamp(brightness + offset, 0.0f, 1.0f),
                                   color.x, color.y, color.z);
        return color;
    };

    auto& style = ImGui::GetStyle();
    style.FramePadding.y = 2.5f;
    style.TabRounding = 0;
    auto& colors = style.Colors;
    colors[ImGuiCol_Text] = ImColor(188, 188, 188);
    colors[ImGuiCol_ChildBg] = ImColor(20, 20, 20);
    colors[ImGuiCol_Border] = ImColor(36, 36, 36);
    colors[ImGuiCol_CheckMark] = shade(0.0f);
    colors[ImGuiCol_SliderGrab] = colors[ImGuiCol_CheckMark];
    colors[ImGuiCol_SliderGrabActive] = ImColor(0, 60, 12);
    colors[ImGuiCol_Button] = colors[ImGuiCol_CheckMark];
    colors[ImGuiCol_ButtonHovered] = shade(-0.1f);
    colors[ImGuiCol_ButtonActive] = shade(-0.2f, 0.8f);
    colors[ImGuiCol_FrameBg] = ImColor(16, 16, 16);
    colors[ImGuiCol_FrameBgActive] = colors[ImGuiCol_FrameBg];
    colors[ImGuiCol_FrameBgHovered] = colors[ImGuiCol_FrameBg];
    colors[ImGuiCol_PopupBg] = colors[ImGuiCol_FrameBg];
    colors[ImGuiCol_Tab] = colors[ImGuiCol_Border];
    colors[ImGuiCol_TabHovered] = shade(0.1f);
    colors[ImGuiCol_TabActive] = colors[ImGuiCol_CheckMark];
    colors[ImGuiCol_Header] = ImVec4(0.04f, 0.04f, 0.04f, 1.0f);
    colors[ImGuiCol_HeaderHovered] = colors[ImGuiCol_Header];
    colors[ImGuiCol_HeaderActive] = ImVec4(0.02f, 0.02f, 0.02f, 1.0f);
    colors[ImGuiCol_TitleBg] = ImVec4(0.10f, 0.09f, 0.12f, 1.0f);
    colors[ImGuiCol_TitleBgCollapsed] = ImVec4(1.0f, 0.98f, 0.95f, 0.75f);
    colors[ImGuiCol_TitleBgActive] = ImVec4(0.07f, 0.07f, 0.09f, 1.0f);
}

void render_tabs()
{
    struct Tab
    {
        const char* label;
        void (*render)();
    };
    constexpr Tab tabs[]{
        {"  clicker  ", render_clicker_tab},
        {"  configs  ", render_config_tab},
        {"  recorder  ", render_recorder_tab},
        {"   misc    ", render_options_tab},
    };

    auto render = render_clicker_tab;
    if (ImGui::BeginTabBar("##tabbar"))
    {
        for (const auto& tab : tabs)
        {
            if (ImGui::BeginTabItem(tab.label))
            {
                render = tab.render;
                ImGui::EndTabItem();
            }
        }
        ImGui::EndTabBar();
    }
    ImGui::SetCursorPos(ImVec2(20, 60));
    render();
}
}

void render_ui()
{
    apply_theme(ImGui::GetIO().DeltaTime);
    ImGui::SetNextWindowSize(ImVec2(window_width, window_height));
    const auto flags = ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoTitleBar |
                       ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse |
                       ImGuiWindowFlags_NoNavInputs;
    if (ImGui::Begin(app_name, nullptr, flags))
    {
        ImGui::TextColored(ImGui::GetStyle().Colors[ImGuiCol_CheckMark], "%s", app_name);
        ImGui::SameLine();
        ImGui::TextColored(ImVec4(0.2f, 0.2f, 0.2f, 1.0f), "%s", app_version);
#ifdef _DEBUG
        ImGui::SameLine();
        ImGui::TextColored(ImVec4(0.7f, 0.7f, 0.7f, 1.0f), "Debug Mode");
#endif
        render_tabs();
        ImGui::SetCursorPosY(ImGui::GetWindowSize().y - 20);
        ImGui::TextColored(ImColor(51, 51, 51), "made by vierkant");
        ImGui::SetCursorPos(ImVec2(ImGui::GetWindowSize().x - 45, 10));
        if (ImGui::Button("exit"))
            is_running = false;
    }
    ImGui::End();
    render_process_list();
}
}
