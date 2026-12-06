#pragma once

#include "clicker/ClickerSettings.h"

#include <Windows.h>
#include <atomic>
#include <condition_variable>
#include <memory>
#include <mutex>
#include <optional>
#include <thread>

class Jitter
{
public:
    ~Jitter();

    void DoJitter(HWND target, const biscotto::jitter::Settings& settings);
    void StartThread();
    void StopThread();
    bool IsThreadAlive() const;

private:
    struct Motion
    {
        HWND target;
        POINT remaining;
    };

    void Run();

    std::atomic_bool running_{false};
    std::condition_variable wake_;
    std::mutex mutex_;
    std::optional<Motion> pending_;
    std::thread thread_;
};

inline auto p_Jitter = std::make_unique<Jitter>();
