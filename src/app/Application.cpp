#include "pch.h"
#include "app/Application.h"

#include "app/Startup.h"
#include "common/Logger.h"
#include "ui/Dashboard.h"

namespace biscotto
{
Application::~Application()
{
    stop_workers();
    mouse_hook_.Stop();
}

void Application::Run()
{
    if (!mouse_hook_.Start())
        LOG_ERROR("[Application] Could not start the mouse hook");
    load_startup_settings();
    ui::run_dashboard();
}
}
