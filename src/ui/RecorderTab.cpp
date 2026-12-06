#include "pch.h"
#include "ui/Tabs.h"
#include "clicker/ClickRecorder.h"
#include "clicker/ClickerSettings.h"
#include "input/Hotkeys.h"

#include <imgui_internal.h>

namespace biscotto::ui
{
void render_recorder_tab()
{
    static char buf[25];
    static char buf2[15] = ".txt";

    ImGui::BeginChild("##recorderSettings", ImVec2(ImGui::GetWindowSize().x / 2 - 30, 160), true);
    ImGui::SetCursorPosX((ImGui::GetWindowSize().x / 2) - ImGui::CalcTextSize("settings").x + 10);
    ImGui::TextColored(ImColor(122, 122, 122), "  settings");

    ImGui::Separator();

    ImGui::Text("Bound to:");
    ImGui::SameLine(); ImGui::TextColored(ImColor(51, 51, 51), "[%s]", input::key_label(clickrecorder::key));
    if (ImGui::IsItemClicked())
        input::begin_key_binding(clickrecorder::key, clickrecorder::keycode);

    ImGui::Checkbox("unbind on toggle off", &clickrecorder::auto_unbind);
    ImGui::Checkbox("custom file extension", &clickrecorder::custom_extension);
    ImGui::Checkbox("skip delay after time", &clickrecorder::skip_on_delay);
    if (clickrecorder::skip_on_delay)
    {
        std::string frmt;
        clickrecorder::skip_delay == (int)clickrecorder::skip_delay ? frmt = "%.0f" : frmt = "%.1f";
        ImGui::PushItemWidth(100);
        ImGui::InputDouble("##skipDelay", &clickrecorder::skip_delay, 0.5, 1, frmt.c_str());
        ImGui::PopItemWidth();
        ImGui::SameLine();
        clickrecorder::skip_delay == 1.0 ? ImGui::Text("second") : ImGui::Text("seconds");
        if (clickrecorder::skip_delay < 0.1) clickrecorder::skip_delay = 0.1;
    }
    ImGui::PushItemWidth(120);
    ImGui::InputText("##name", buf, 25);
    ImGui::PopItemWidth();
    if (clickrecorder::custom_extension) {
        if (buf2[0] != '.') buf2[0] = '.';
        ImGui::SameLine();
        ImGui::SetCursorPosX(130);
        ImGui::PushItemWidth(ImGui::CalcTextSize(buf2).x + 5);
        ImGui::InputText("##extension", buf2, 15, ImGuiInputTextFlags_NoCursorFocus);
        ImGui::PopItemWidth();
    }
    else
    {
        ImGui::SameLine();
        ImGui::SetCursorPosX(130);
        ImGui::PushItemWidth(ImGui::CalcTextSize(".txt").x + 5);
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.1f, 0.1f, 0.1f, 1));
        char default_extension[] = ".txt";
        ImGui::InputText("##defaultext", default_extension, sizeof(default_extension), ImGuiInputTextFlags_ReadOnly);
        ImGui::PopStyleColor();
        ImGui::PopItemWidth();
    }
    if (ImGui::Button("load file"))
    {
        clickrecorder::custom_extension ? p_clickRecorder->LoadFile(buf, buf2) : p_clickRecorder->LoadFile(buf);
    }
    const auto delay_count = p_clickRecorder->DelayCount();
    if (!clickrecorder::enabled && delay_count != 0)
    {
        ImGui::SameLine();
        if (ImGui::Button("save file"))
        {
            clickrecorder::custom_extension ? p_clickRecorder->SaveFile(buf, buf2) : p_clickRecorder->SaveFile(buf);
        }
    }

    ImGui::EndChild(); // end of recorderSettings child

    ImGui::SameLine();

    ImGui::SetCursorPosX(ImGui::GetWindowSize().x - ImVec2(ImGui::GetWindowSize().x / 2 - 30, 200).x - 20);
    ImGui::BeginChild("##recorderInfo", ImVec2(ImGui::GetWindowSize().x / 2 - 30, 160),true);
    ImGui::SetCursorPosX((ImGui::GetWindowSize().x / 2) - ImGui::CalcTextSize("info").x + 10);
    ImGui::TextColored(ImColor(122, 122, 122), "info");

    ImGui::Separator();
    ImGui::Text("status: ");

    ImGui::SameLine();

    switch (clickrecorder::record_status.load())
    {
    case clickrecorder::recordStatus::AWAITING_FOR_CLICK:
        ImGui::TextColored(ImVec4(1, 1, 0, 1), "awaiting first click");
        break;
    case clickrecorder::recordStatus::NOT_RECORDING:
        ImGui::TextColored(ImVec4(1, 0, 0, 1), "not recording");
        break;
    case clickrecorder::recordStatus::RECORDING:
        ImGui::TextColored(ImVec4(0, 1, 0, 1), "recording");
        break;
    case clickrecorder::recordStatus::SKIPPING_NEXT_CLICK:
        ImGui::TextColored(ImVec4(1, 1, 0, 1), "skipping click");
        break;
    }

    ImGui::Text("average cps: [%.2f]", clickrecorder::average_cps.load());
    ImGui::Text("total clicks: [%i]", clickrecorder::total_clicks.load());
    ImGui::Text("lines loaded: [%zu]", delay_count);

    ImGui::PushItemWidth(50);
    ImGui::BeginDisabled(delay_count == 0);
    ImGui::Text("multiplier");
    ImGui::SameLine();
    if (ImGui::DragFloat("##ClickRecordermultiplier", &clickrecorder::multiplier, 0, 1, 2, "%.2f", 1) && delay_count != 0)
        p_clickRecorder->CalcVars();
    ImGui::EndDisabled();
    ImGui::PopItemWidth();
    ImGui::EndChild(); // end of recorderInfo child

    ImGui::SetCursorPos(ImVec2(20, 230));
    ImGui::BeginChild("##recorderPlayback", ImVec2(ImGui::GetWindowSize().x - 40, 140), true);
    ImGui::SetCursorPosX((ImGui::GetWindowSize().x / 2) - ImGui::CalcTextSize("playback").x + 10);
    ImGui::TextColored(ImColor(122, 122, 122), "  playback");

    ImGui::Separator();

    if (ImGui::Checkbox("enabled", &clickrecorder::playback_enabled))
    {
        if (clickrecorder::playback_enabled)
            p_clickRecorder->StartPlaybackThread();
        else
            p_clickRecorder->StopPlaybackThread();
    }
    ImGui::SameLine(); ImGui::TextColored(ImColor(51, 51, 51), "[%s]", input::key_label(clickrecorder::key_playback));
    if (ImGui::IsItemClicked())
        input::begin_key_binding(clickrecorder::key_playback, clickrecorder::keycode_playback);
    if (delay_count < 2)
    {
        ImGui::SameLine();
        ImGui::TextColored(ImVec4(1, 0, 0, 1), "There are no clicks loaded");
    }

    ImGui::PushID("recorderwhenvisib");
    ImGui::Checkbox("when mouse visible", &clickrecorder::inventory);
    ImGui::PopID();
    ImGui::Checkbox("randomize start", &clickrecorder::randomize_start_point);
    ImGui::Text("starting point"); ImGui::SameLine();
    int start_point = clickrecorder::click_start_point;
    if (ImGui::InputInt("##Playbackstartpoint", &start_point, 2))
    {
        if (start_point < 0 || static_cast<size_t>(start_point) >= delay_count)
            start_point = 0;
        clickrecorder::click_start_point = start_point - start_point % 2;
    }
    ImGui::EndChild(); // end of recorderPlayback child
}
}
