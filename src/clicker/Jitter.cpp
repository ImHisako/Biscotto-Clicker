#include "pch.h"
#include "clicker/Jitter.h"

#include "app/AppState.h"
#include "common/Helpers.h"

#include <algorithm>

Jitter::~Jitter()
{
    StopThread();
}

void Jitter::DoJitter(HWND target, const biscotto::jitter::Settings& settings)
{
    if (!target || (settings.intensity_x == 0 && settings.intensity_y == 0) ||
        biscotto::random_int(1, 100) > settings.chance)
        return;

    POINT distance{};
    do
    {
        distance.x = biscotto::random_int(-settings.intensity_x, settings.intensity_x);
        distance.y = biscotto::random_int(-settings.intensity_y, settings.intensity_y);
    } while (distance.x == 0 && distance.y == 0);

    {
        std::lock_guard lock(mutex_);
        if (!running_)
            return;
        pending_ = Motion{target, distance};
    }
    wake_.notify_one();
}

void Jitter::StartThread()
{
    std::lock_guard lock(mutex_);
    if (thread_.joinable())
        return;
    running_ = true;
    thread_ = std::thread(&Jitter::Run, this);
}

void Jitter::StopThread()
{
    {
        std::lock_guard lock(mutex_);
        running_ = false;
        pending_.reset();
    }
    wake_.notify_one();
    if (thread_.joinable())
        thread_.join();
}

bool Jitter::IsThreadAlive() const
{
    return running_;
}

void Jitter::Run()
{
    std::unique_lock lock(mutex_);
    while (running_)
    {
        wake_.wait(lock, [this] { return !running_ || pending_.has_value(); });
        if (!running_)
            return;

        auto& motion = *pending_;
        if (motion.target != biscotto::clicking_window || motion.target != GetForegroundWindow())
        {
            pending_.reset();
            continue;
        }

        INPUT event{};
        event.type = INPUT_MOUSE;
        event.mi.dwFlags = MOUSEEVENTF_MOVE;
        event.mi.dx = std::clamp(motion.remaining.x, -1L, 1L);
        event.mi.dy = std::clamp(motion.remaining.y, -1L, 1L);
        motion.remaining.x -= event.mi.dx;
        motion.remaining.y -= event.mi.dy;
        if (SendInput(1, &event, sizeof(event)) != 1 || (motion.remaining.x == 0 && motion.remaining.y == 0))
        {
            pending_.reset();
            continue;
        }

        wake_.wait_for(lock, std::chrono::milliseconds(biscotto::random_int(3, 10)), [this] { return !running_; });
    }
}
