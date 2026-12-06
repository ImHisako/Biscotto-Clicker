#pragma once

#include "input/MouseHook.h"

namespace biscotto
{
class Application
{
public:
    ~Application();
    void Run();

private:
    input::MouseHook mouse_hook_;
};
}
