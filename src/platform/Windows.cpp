#include "pch.h"
#include "platform/Windows.h"

#include "app/AppState.h"

#include <algorithm>
#include <string_view>

namespace biscotto::misc
{
namespace
{
ProcInfo target_window;
ProcInfo selected_custom_window;

bool minecraft_title(std::wstring_view title)
{
    constexpr std::wstring_view prefix = L"Minecraft";
    if (title.substr(0, prefix.size()) != prefix)
        return false;
    title.remove_prefix(prefix.size());
    if (!title.empty() && title.front() == L'*')
        title.remove_prefix(1);
    if (title.empty())
        return true;
    const auto version = title.find_first_not_of(L' ');
    return version != std::wstring_view::npos && version > 0 &&
           title[version] >= L'0' && title[version] <= L'9';
}

bool lunar_title(std::wstring_view title)
{
    constexpr std::wstring_view prefix = L"Lunar Client";
    if (!title.starts_with(prefix))
        return false;
    title.remove_prefix(prefix.size());
    if (title.empty())
        return true;

    // Accept a version followed by build or session details, including bracketed versions.
    const auto version = title.find_first_not_of(L" \t([:-");
    return version != std::wstring_view::npos && version > 0 &&
           title[version] >= L'0' && title[version] <= L'9';
}

bool is_java_process(DWORD pid)
{
    const auto process = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    if (!process)
        return false;
    wchar_t image[1024]{};
    DWORD size = static_cast<DWORD>(std::size(image));
    const bool success = QueryFullProcessImageNameW(process, 0, image, &size) != FALSE;
    CloseHandle(process);
    if (!success)
        return false;
    const std::wstring_view path(image, size);
    const auto name = path.substr(path.find_last_of(L"\\/") + 1);
    return _wcsicmp(name.data(), L"javaw.exe") == 0 || _wcsicmp(name.data(), L"java.exe") == 0;
}

MinecraftWindow detect_minecraft(const ProcInfo& window)
{
    const bool lunar = lunar_title(window.title);
    if (!lunar && !minecraft_title(window.title))
        return {};

    const auto client = lunar ? MinecraftClient::Lunar : MinecraftClient::Java;
    if (window.class_name == L"LWJGL")
        return {MinecraftBackend::Lwjgl, client};
    if (window.class_name == L"GLFW30")
        return {MinecraftBackend::Glfw, client};
    if (window.class_name == L"SDL_app")
        return {MinecraftBackend::Sdl, client};
    if (is_java_process(window.proc_id))
        return {MinecraftBackend::Unknown, client};
    return {};
}

ProcInfo describe_window(HWND window)
{
    if (!window || !IsWindowVisible(window))
        return {};

    DWORD pid = 0;
    GetWindowThreadProcessId(window, &pid);
    if (!pid || pid == GetCurrentProcessId())
        return {};

    const int length = GetWindowTextLengthW(window);
    if (length <= 0)
        return {};
    std::wstring title(static_cast<size_t>(length) + 1, L'\0');
    const int written = GetWindowTextW(window, title.data(), length + 1);
    if (written == 0)
        return {};
    title.resize(written);

    wchar_t class_name[256]{};
    GetClassNameW(window, class_name, static_cast<int>(std::size(class_name)));
    ProcInfo info{pid, std::move(title), window, class_name};
    info.minecraft = detect_minecraft(info);
    return info;
}

bool is_minecraft(const ProcInfo& info)
{
    return info.minecraft.backend != MinecraftBackend::None;
}

BOOL CALLBACK collect_window(HWND window, LPARAM data)
{
    auto info = describe_window(window);
    if (info.hwnd)
        reinterpret_cast<std::vector<ProcInfo>*>(data)->push_back(std::move(info));
    return TRUE;
}

void set_target(ProcInfo info)
{
    target_window = std::move(info);
    target_uses_native_input = target_window.minecraft.backend == MinecraftBackend::Sdl;
    clicking_window = target_window.hwnd;
}

ProcInfo find_minecraft(HWND foreground)
{
    auto window = describe_window(foreground);
    if (is_minecraft(window))
        return window;

    window = describe_window(target_window.hwnd);
    if (is_minecraft(window))
        return window;

    const auto windows = get_window_list();
    return !windows.empty() && is_minecraft(windows.front()) ? windows.front() : ProcInfo{};
}

ProcInfo find_custom_window()
{
    if (!selected_custom_window.hwnd)
        return {};
    auto window = describe_window(selected_custom_window.hwnd);
    if (window.proc_id == selected_custom_window.proc_id && window.class_name == selected_custom_window.class_name)
    {
        // Keep the game details if the selected window changes its title in-game.
        if (!is_minecraft(window))
            window.minecraft = selected_custom_window.minecraft;
        selected_custom_window = window;
        return window;
    }

    const auto windows = get_window_list();
    const auto match = std::find_if(windows.begin(), windows.end(), [](const ProcInfo& candidate) {
        return candidate.proc_id == selected_custom_window.proc_id &&
               candidate.class_name == selected_custom_window.class_name &&
               candidate.title == selected_custom_window.title;
    });
    if (match == windows.end())
        return {};
    selected_custom_window = *match;
    return *match;
}
}

std::vector<ProcInfo> get_window_list()
{
    std::vector<ProcInfo> windows;
    EnumWindows(collect_window, reinterpret_cast<LPARAM>(&windows));
    std::stable_partition(windows.begin(), windows.end(), is_minecraft);
    return windows;
}

const ProcInfo& current_target()
{
    return target_window;
}

const ProcInfo& custom_window()
{
    return selected_custom_window;
}

void select_custom_window(const ProcInfo& window)
{
    auto current = describe_window(window.hwnd);
    if (current.proc_id != window.proc_id)
        return;
    if (!is_minecraft(current))
        current.minecraft = window.minecraft;
    selected_custom_window = current;
    if (selected_click_window == 2)
        set_target(std::move(current));
}

void update_clicking_window()
{
    using namespace std::chrono;
    static int last_mode = -1;
    static HWND last_foreground = nullptr;
    static steady_clock::time_point next_scan;
    const auto now = steady_clock::now();
    const HWND foreground = GetForegroundWindow();
    if (selected_click_window == last_mode && foreground == last_foreground &&
        now < next_scan && (!target_window.hwnd || IsWindow(target_window.hwnd)))
        return;

    last_mode = selected_click_window;
    last_foreground = foreground;
    next_scan = now + seconds(1);
    switch (selected_click_window)
    {
    case 0:
        set_target(describe_window(foreground));
        break;
    case 1:
        set_target(find_minecraft(foreground));
        break;
    case 2:
        set_target(find_custom_window());
        break;
    }
}
}
