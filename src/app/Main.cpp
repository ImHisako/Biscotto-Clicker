#include "pch.h"
#include "app/Application.h"
#include "common/Logger.h"

int WINAPI WinMain(HINSTANCE, HINSTANCE, PSTR, int)
{
    try
    {
        biscotto::Application application;
        application.Run();
        return 0;
    }
    catch (const std::exception& error)
    {
        LOG_ERRORF("Could not run Biscotto Clicker: %s", error.what());
        MessageBoxA(nullptr, error.what(), "Biscotto Clicker", MB_OK | MB_ICONERROR);
        return 1;
    }
}
