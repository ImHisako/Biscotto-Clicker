#pragma once

#include <Windows.h>
#include <string>
#include <vector>

namespace biscotto::misc
{
enum class MinecraftBackend { None, Lwjgl, Glfw, Sdl, Unknown };
enum class MinecraftClient { Java, Lunar };

struct MinecraftWindow
{
    MinecraftBackend backend = MinecraftBackend::None;
    MinecraftClient client = MinecraftClient::Java;
};

struct ProcInfo
{
    DWORD proc_id = 0;
    std::wstring title;
    HWND hwnd = nullptr;
    std::wstring class_name;
    MinecraftWindow minecraft{};
};

std::vector<ProcInfo> get_window_list();
const ProcInfo& current_target();
const ProcInfo& custom_window();
void select_custom_window(const ProcInfo& window);
void update_clicking_window();
}
