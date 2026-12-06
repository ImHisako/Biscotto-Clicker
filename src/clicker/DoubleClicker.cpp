#include "pch.h"
#include "DoubleClicker.h"
#include "app/AppState.h"
#include "clicker/ClickerSettings.h"
#include "common/Helpers.h"

void DoubleClicker::StartThread()
{
	if (m_thread.joinable())
		return;
	m_mouseDoubleClickingStage = 0;
	m_doOnceFlag = false;
	m_mouseFlag = false;
	m_threadFlag = true;
	m_thread = std::thread{ &DoubleClicker::Thread, this };
	m_checkerThread = std::thread{ &DoubleClicker::MouseDownCheckerThread, this };
}

void DoubleClicker::StopThread()
{
	{
		std::lock_guard lock(m_mutex);
		m_threadFlag = false;
	}
	m_cv.notify_one();

	if (m_thread.joinable()) 
		m_thread.join();

	if (m_checkerThread.joinable()) 
		m_checkerThread.join();
}

bool DoubleClicker::IsThreadAlive() const
{
	return m_threadFlag;
}

void DoubleClicker::Thread()
{
	while (m_threadFlag)
	{
		std::unique_lock lock(m_mutex);
		m_cv.wait(lock, [&] { return !m_threadFlag || (biscotto::window_is_focused(biscotto::clicking_window) && m_mouseFlag && !m_doOnceFlag); });

		if (!m_threadFlag)
			break;

		m_mouseDoubleClickingStage = 1;
		m_doOnceFlag = true;
		lock.unlock();
		this->DoubleClick();
	}
}

void DoubleClicker::MouseDownCheckerThread()
{
	while (m_threadFlag)
	{
		if (biscotto::window_is_focused(biscotto::clicking_window))
		{
			std::lock_guard lock(m_mutex);
			if (GetAsyncKeyState(VK_LBUTTON) & 0x8000 && !m_mouseFlag)
			{
				if (m_mouseDoubleClickingStage == 2)
				{
					m_mouseDoubleClickingStage = 3;
				}
				m_mouseFlag = true;
				m_cv.notify_one();
			}
			else if (!GetAsyncKeyState(VK_LBUTTON))
			{
				if (m_mouseDoubleClickingStage == 1)
				{
					m_mouseDoubleClickingStage = 2;
				}
				else
					m_doOnceFlag = false;

				m_mouseFlag = false;
			}
		}

		std::this_thread::sleep_for(std::chrono::milliseconds(1));
	}
}

void DoubleClicker::DoubleClick()
{
	const int interval = biscotto::random_int(biscotto::double_clicker::min_interval, biscotto::double_clicker::max_interval);
	POINT point{};
	GetCursorPos(&point);
	if (biscotto::random_int(1, 100) < biscotto::double_clicker::chance)
	{
		for (int i = 0; i < interval && m_threadFlag && m_mouseDoubleClickingStage != 3; ++i)
			std::this_thread::sleep_for(std::chrono::milliseconds(1));
		if (m_threadFlag && m_mouseDoubleClickingStage != 3)
			PostMessage(biscotto::clicking_window, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(point.x, point.y));
	}
	std::unique_lock lock(m_mutex);
	m_cv.wait_for(lock, std::chrono::milliseconds(biscotto::double_clicker::delay), [&] { return !m_threadFlag; });
	m_mouseDoubleClickingStage = 0;
}
