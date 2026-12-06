#include "pch.h"
#include "app/Application.h"

#include "app/AppState.h"
#include "app/Product.h"
#include "app/Startup.h"
#include "clicker/Clicker.h"
#include "clicker/ClickerSettings.h"
#include "common/Helpers.h"
#include "common/Logger.h"
#include "input/Hotkeys.h"
#include "platform/Windows.h"
#include "ui/GUI.h"

#include <imgui.h>
#include <imgui_impl_dx9.h>
#include <imgui_impl_win32.h>

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND, UINT, WPARAM, LPARAM);

namespace biscotto
{
namespace
{
constexpr wchar_t window_class_name[] = L"BiscottoClickerWindow";

void update_clicker_input()
{
    CURSORINFO cursor{sizeof(CURSORINFO)};
    if (GetCursorInfo(&cursor))
        clicker::cursor_visible = (cursor.flags & CURSOR_SHOWING) != 0;

    if (!clicker::slot_whitelist || !clicker::enabled || !window_is_focused(clicking_window))
        return;

    for (size_t slot = 0; slot < hotbar_virtual_keycodes.size(); ++slot)
    {
        if (GetAsyncKeyState(hotbar_virtual_keycodes[slot]) & 1)
            clicker::curr_slot = static_cast<int>(slot);
    }
}
}

Application::~Application()
{
    stop_workers();
    mouse_hook_.Stop();

    if (renderer_ready_)
        ImGui_ImplDX9_Shutdown();
    renderer_ready_ = false;
    if (platform_ready_)
        ImGui_ImplWin32_Shutdown();
    if (ImGui::GetCurrentContext())
        ImGui::DestroyContext();
    if (device_)
        device_->Release();
    if (direct3d_)
        direct3d_->Release();
    if (window_ && IsWindow(window_))
        DestroyWindow(window_);
    if (window_class_)
        UnregisterClassW(window_class_name, instance_);
}

bool Application::Init()
{
    if (!CreateWindowAndRenderer())
        return false;

    if (!mouse_hook_.Start())
        LOG_ERROR("[Application] Could not start the mouse hook");
    load_startup_settings();
    is_running = true;
    return true;
}

void Application::Run()
{
    while (is_running)
    {
        MSG message{};
        while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE))
        {
            if (message.message == WM_QUIT)
                return;
            TranslateMessage(&message);
            DispatchMessageW(&message);
        }

        misc::update_clicking_window();
        update_clicker_input();
        clicker::publish_settings();
        input::process_hotkeys();
        RenderFrame();
    }
}

bool Application::CreateWindowAndRenderer()
{
    instance_ = GetModuleHandleW(nullptr);
    WNDCLASSEXW window_class{};
    window_class.cbSize = sizeof(window_class);
    window_class.style = CS_CLASSDC;
    window_class.lpfnWndProc = WindowProc;
    window_class.hInstance = instance_;
    window_class.lpszClassName = window_class_name;
    window_class_ = RegisterClassExW(&window_class);
    if (!window_class_)
    {
        LOG_ERROR("[Application] Could not register the window class");
        return false;
    }

    const int x = (GetSystemMetrics(SM_CXSCREEN) - window_width) / 2;
    const int y = (GetSystemMetrics(SM_CYSCREEN) - window_height) / 2;
    window_ = CreateWindowW(window_class_name, app_window_name, WS_OVERLAPPEDWINDOW,
                            x, y, window_width, window_height, nullptr, nullptr, instance_, this);
    if (!window_ || !CreateDevice())
    {
        LOG_ERROR("[Application] Could not create the window or Direct3D device");
        return false;
    }

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui::GetIO().ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard | ImGuiConfigFlags_ViewportsEnable;
    ImGui::StyleColorsDark();
    auto& style = ImGui::GetStyle();
    style.WindowRounding = 0.0f;
    style.Colors[ImGuiCol_WindowBg].w = 1.0f;

    platform_ready_ = ImGui_ImplWin32_Init(window_);
    renderer_ready_ = platform_ready_ && ImGui_ImplDX9_Init(device_);
    return renderer_ready_;
}

bool Application::CreateDevice()
{
    direct3d_ = Direct3DCreate9(D3D_SDK_VERSION);
    if (!direct3d_)
        return false;

    presentation_.Windowed = TRUE;
    presentation_.SwapEffect = D3DSWAPEFFECT_DISCARD;
    presentation_.BackBufferFormat = D3DFMT_UNKNOWN;
    presentation_.EnableAutoDepthStencil = TRUE;
    presentation_.AutoDepthStencilFormat = D3DFMT_D16;
    presentation_.PresentationInterval = D3DPRESENT_INTERVAL_ONE;
    return SUCCEEDED(direct3d_->CreateDevice(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, window_,
                                            D3DCREATE_HARDWARE_VERTEXPROCESSING, &presentation_, &device_));
}

void Application::RenderFrame()
{
    ImGui_ImplDX9_NewFrame();
    ImGui_ImplWin32_NewFrame();
    ImGui::NewFrame();
    if (!misc::window_hidden)
        ui::render_ui();
    ImGui::Render();

    device_->SetRenderState(D3DRS_ZENABLE, FALSE);
    device_->SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
    device_->SetRenderState(D3DRS_SCISSORTESTENABLE, FALSE);
    device_->Clear(0, nullptr, D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER, D3DCOLOR_XRGB(114, 140, 153), 1.0f, 0);
    if (SUCCEEDED(device_->BeginScene()))
    {
        ImGui_ImplDX9_RenderDrawData(ImGui::GetDrawData());
        device_->EndScene();
    }
    ImGui::UpdatePlatformWindows();
    ImGui::RenderPlatformWindowsDefault();

    const HRESULT result = device_->Present(nullptr, nullptr, nullptr, nullptr);
    if (result == D3DERR_DEVICELOST)
    {
        if (device_->TestCooperativeLevel() == D3DERR_DEVICENOTRESET)
            ResetDevice();
        else
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
}

void Application::ResetDevice()
{
    ImGui_ImplDX9_InvalidateDeviceObjects();
    if (SUCCEEDED(device_->Reset(&presentation_)))
        ImGui_ImplDX9_CreateDeviceObjects();
}

LRESULT CALLBACK Application::WindowProc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
    if (message == WM_NCCREATE)
    {
        const auto* create = reinterpret_cast<const CREATESTRUCTW*>(lparam);
        SetWindowLongPtrW(window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(create->lpCreateParams));
    }
    auto* app = reinterpret_cast<Application*>(GetWindowLongPtrW(window, GWLP_USERDATA));
    if (ImGui::GetCurrentContext() && ImGui_ImplWin32_WndProcHandler(window, message, wparam, lparam))
        return 1;

    switch (message)
    {
    case WM_SIZE:
        if (app && app->renderer_ready_ && wparam != SIZE_MINIMIZED)
        {
            app->presentation_.BackBufferWidth = LOWORD(lparam);
            app->presentation_.BackBufferHeight = HIWORD(lparam);
            app->ResetDevice();
        }
        return 0;
    case WM_SYSCOMMAND:
        if ((wparam & 0xfff0) == SC_KEYMENU)
            return 0;
        break;
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    case WM_DPICHANGED:
        if (ImGui::GetCurrentContext() && (ImGui::GetIO().ConfigFlags & ImGuiConfigFlags_DpiEnableScaleViewports))
        {
            const auto* rect = reinterpret_cast<const RECT*>(lparam);
            SetWindowPos(window, nullptr, rect->left, rect->top, rect->right - rect->left,
                         rect->bottom - rect->top, SWP_NOZORDER | SWP_NOACTIVATE);
        }
        break;
    }
    return DefWindowProcW(window, message, wparam, lparam);
}
}
