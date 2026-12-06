#pragma once

#include <atomic>
#include <condition_variable>
#include <memory>
#include <mutex>
#include <thread>

class DoubleClicker
{
public:
	void StartThread();
	void StopThread();
	bool IsThreadAlive() const;

private:
	void Thread();
	void MouseDownCheckerThread();
	void DoubleClick();

private:
	std::thread m_thread;
	std::thread m_checkerThread;
	std::atomic_bool m_threadFlag = false;
	std::mutex m_mutex;
	std::condition_variable m_cv;

	std::atomic_int m_mouseDoubleClickingStage{0};
	bool m_doOnceFlag = false;
	bool m_mouseFlag = false;
};

inline auto p_doubleClicker = std::make_unique<DoubleClicker>();
