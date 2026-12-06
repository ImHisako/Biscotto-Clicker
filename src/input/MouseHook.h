#pragma once

#include <Windows.h>
#include <thread>

namespace biscotto::input
{
class MouseHook
{
public:
    ~MouseHook();
    bool Start();
    void Stop();

private:
    std::thread thread_;
    DWORD thread_id_ = 0;
};
}
