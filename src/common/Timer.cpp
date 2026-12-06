#include "pch.h"
#include "common/Timer.h"

namespace biscotto
{

	Timer::Timer(bool start /*= false*/)
	{
		if (start)
			Start();
	}

	void Timer::Start()
	{
		m_start = std::chrono::high_resolution_clock::now();
	}

}
