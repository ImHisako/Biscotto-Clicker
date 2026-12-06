#include "pch.h"
#include "input/MouseHook.h"

#include "clicker/ClickRecorder.h"
#include "clicker/ClickerSettings.h"

#include <future>

namespace biscotto::input
{
namespace
{
LRESULT CALLBACK mouse_callback(int code, WPARAM message, LPARAM data)
{
    if (code == HC_ACTION)
    {
        switch (message)
        {
        case WM_MOUSEWHEEL:
        {
            const auto* event = reinterpret_cast<const MSLLHOOKSTRUCT*>(data);
            const auto delta = static_cast<short>(HIWORD(event->mouseData));
            if (delta != 0)
            {
                int slot = clicker::curr_slot;
                while (!clicker::curr_slot.compare_exchange_weak(slot, (slot + (delta < 0 ? 8 : 1)) % 9))
                {
                }
            }
            break;
        }
        case WM_LBUTTONDOWN:
        case WM_LBUTTONUP:
            p_clickRecorder->SaveDelay();
            break;
        }
    }
    return CallNextHookEx(nullptr, code, message, data);
}
}

MouseHook::~MouseHook()
{
    Stop();
}

bool MouseHook::Start()
{
    if (thread_.joinable())
        return true;

    std::promise<DWORD> ready;
    auto result = ready.get_future();
    thread_ = std::thread([ready = std::move(ready)]() mutable {
        MSG message{};
        PeekMessageW(&message, nullptr, 0, 0, PM_NOREMOVE);
        const auto hook = SetWindowsHookExW(WH_MOUSE_LL, mouse_callback, GetModuleHandleW(nullptr), 0);
        ready.set_value(hook ? GetCurrentThreadId() : 0);
        if (!hook)
            return;

        while (GetMessageW(&message, nullptr, 0, 0) > 0)
        {
            TranslateMessage(&message);
            DispatchMessageW(&message);
        }
        UnhookWindowsHookEx(hook);
    });

    thread_id_ = result.get();
    if (thread_id_ == 0)
        thread_.join();
    return thread_id_ != 0;
}

void MouseHook::Stop()
{
    if (!thread_.joinable())
        return;

    PostThreadMessageW(thread_id_, WM_QUIT, 0, 0);
    thread_.join();
    thread_id_ = 0;
}
}
