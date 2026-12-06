#include "pch.h"
#include "platform/Windows.h"

#include "app/AppState.h"

namespace biscotto::misc
{
namespace
{
BOOL CALLBACK collect_window(HWND window, LPARAM data)
{
    if (!IsWindowVisible(window))
        return TRUE;

    const auto length = GetWindowTextLengthW(window);
    if (length <= 0)
        return TRUE;

    std::wstring title(static_cast<size_t>(length) + 1, L'\0');
    const int written = GetWindowTextW(window, title.data(), length + 1);
    if (written == 0)
        return TRUE;

    title.resize(written);
    DWORD process_id = 0;
    GetWindowThreadProcessId(window, &process_id);
    auto& windows = *reinterpret_cast<std::vector<ProcInfo>*>(data);
    windows.push_back({process_id, std::move(title), window});
    return TRUE;
}
}

std::vector<ProcInfo> get_window_list()
{
    std::vector<ProcInfo> windows;
    EnumWindows(collect_window, reinterpret_cast<LPARAM>(&windows));
    return windows;
}

void update_clicking_window()
{
    using namespace std::chrono;
    static int last_mode = -1;
    static steady_clock::time_point next_scan;
    const auto now = steady_clock::now();
    if (selected_click_window == last_mode && now < next_scan)
        return;

    last_mode = selected_click_window;
    HWND window = nullptr;
    auto interval = seconds(5);
    switch (selected_click_window)
    {
    case 0:
        window = GetForegroundWindow();
        interval = seconds(3);
        break;
    case 1:
        window = FindWindowW(L"LWJGL", nullptr);
        interval = window ? seconds(6) : seconds(3);
        break;
    case 2:
        if (!custom_window_title.empty())
            window = FindWindowW(nullptr, custom_window_title.c_str());
        break;
    }
    pid = 0;
    if (window)
        GetWindowThreadProcessId(window, &pid);
    clicking_window = window;
    next_scan = now + interval;
}

}
