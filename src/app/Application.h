#pragma once

#include "input/MouseHook.h"

#include <Windows.h>
#include <d3d9.h>

namespace biscotto
{
class Application
{
public:
    Application() = default;
    ~Application();

    Application(const Application&) = delete;
    Application& operator=(const Application&) = delete;

    bool Init();
    void Run();

private:
    bool CreateWindowAndRenderer();
    bool CreateDevice();
    void RenderFrame();
    void ResetDevice();
    static LRESULT CALLBACK WindowProc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);

    HINSTANCE instance_ = nullptr;
    ATOM window_class_ = 0;
    HWND window_ = nullptr;
    IDirect3D9* direct3d_ = nullptr;
    IDirect3DDevice9* device_ = nullptr;
    D3DPRESENT_PARAMETERS presentation_{};
    bool platform_ready_ = false;
    bool renderer_ready_ = false;
    input::MouseHook mouse_hook_;
};
}
