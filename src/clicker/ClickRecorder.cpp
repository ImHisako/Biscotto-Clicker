#include "pch.h"
#include "ClickRecorder.h"
#include "app/AppState.h"
#include "audio/SoundPlayer.h"
#include "audio/SoundSettings.h"
#include "clicker/ClickerSettings.h"
#include "common/Helpers.h"
#include "common/Logger.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace
{
auto start_clock = std::chrono::steady_clock::now();
}

ClickRecorder::~ClickRecorder()
{
	StopPlaybackThread();
	StopRecordingThread();
}

void ClickRecorder::CalcVars()
{
	std::lock_guard lock(m_recordMutex);
	float fulltime = 0;
	for (float click_delay : biscotto::clickrecorder::click_delays)
		fulltime += click_delay / biscotto::clickrecorder::multiplier;

	biscotto::clickrecorder::total_clicks = biscotto::clickrecorder::click_delays.size() / 2;
	biscotto::clickrecorder::average_cps = fulltime > 0 ? (biscotto::clickrecorder::total_clicks / fulltime) * 1000 : 0;
}

void ClickRecorder::Reset()
{
	std::lock_guard lock(m_recordMutex);
	this->isFirst_click = 0;
	this->k = 0;
	biscotto::clickrecorder::click_delays.clear();
	biscotto::clickrecorder::fulltime = 0;
	biscotto::clickrecorder::average_cps = 0.0;
}

void ClickRecorder::VarsCheckThread()
{
	std::unique_lock lock(m_recordMutex);
	while (!m_recordCV.wait_for(lock, std::chrono::milliseconds(10), [&] { return !m_recordFlag; }))
	{
		const auto idle = std::chrono::duration<double>(std::chrono::steady_clock::now() - start_clock);
		if (biscotto::clickrecorder::record_status == biscotto::clickrecorder::recordStatus::RECORDING &&
		    biscotto::clickrecorder::skip_on_delay && idle.count() > biscotto::clickrecorder::skip_delay)
		{
			isFirst_click = -1;
			biscotto::clickrecorder::record_status = biscotto::clickrecorder::recordStatus::SKIPPING_NEXT_CLICK;
		}
	}
	
}

void ClickRecorder::SaveDelay()
{
	std::lock_guard lock(m_recordMutex);
	if (!can_save)
		return;

	if (isFirst_click <= 0) {
		start_clock = std::chrono::steady_clock::now();
		isFirst_click++;
	}
	else
	{
		biscotto::clickrecorder::record_status = biscotto::clickrecorder::recordStatus::RECORDING;

		elapsed = std::chrono::steady_clock::now() - start_clock;
		biscotto::clickrecorder::click_delays.emplace_back(float(elapsed.count()));
		biscotto::clickrecorder::fulltime += float(elapsed.count());
		start_clock = std::chrono::steady_clock::now();

		k++;
		if (k % 2 == 0) 
			biscotto::clickrecorder::total_clicks++;
		const auto fulltime = biscotto::clickrecorder::fulltime;
		biscotto::clickrecorder::average_cps = fulltime > 0 ? (biscotto::clickrecorder::total_clicks / fulltime) * 1000 : 0;
	}
}

size_t ClickRecorder::DelayCount()
{
	std::lock_guard lock(m_recordMutex);
	return biscotto::clickrecorder::click_delays.size();
}

bool ClickRecorder::LoadFile(const std::string& name, const std::string& ext)
{
	std::ifstream f(biscotto::misc::exe_path / biscotto::path_from_utf8(name + ext));
	if (!f)
	{
		LOG_ERROR("failed to open file");
		return false;
	}

	std::vector<float> delays;
	float num;
	while (f >> num)
	{
		if (!std::isfinite(num) || num < 0)
			return false;
		delays.push_back(num);
	}
	if (f.bad() || !f.eof())
		return false;
	const bool restart_playback = IsPlaybackThreadAlive();
	StopPlaybackThread();
	{
		std::lock_guard lock(m_recordMutex);
		biscotto::clickrecorder::click_delays = std::move(delays);
	}
	biscotto::clickrecorder::click_start_point = 0;
	CalcVars();
	if (restart_playback)
		StartPlaybackThread();
	return true;
}

bool ClickRecorder::SaveFile(const std::string& name, const std::string& ext)
{
	std::vector<float> delays;
	{
		std::lock_guard lock(m_recordMutex);
		delays = biscotto::clickrecorder::click_delays;
	}
	std::ofstream output(biscotto::misc::exe_path / biscotto::path_from_utf8(name + ext));
	for (const float delay : delays)
		output << delay << '\n';
	output.close();
	if (!output)
		LOG_ERROR("[Recorder] Could not save recording");
	return static_cast<bool>(output);
}

void ClickRecorder::StartPlaybackThread()
{
	if (m_playbackThread.joinable())
		return;
	{
		std::lock_guard lock(m_recordMutex);
		playback_delays_ = biscotto::clickrecorder::click_delays;
	}
	m_playbackFlag = true;
	m_playbackThread = std::thread{ &ClickRecorder::PlaybackThread, this };
}

void ClickRecorder::StopPlaybackThread()
{
	{
		std::lock_guard lock(m_playbackMutex);
		m_playbackFlag = false;
	}

	m_playbackCV.notify_one();

	if (m_playbackThread.joinable())
		m_playbackThread.join();
}

bool ClickRecorder::IsPlaybackThreadAlive() const
{
	return m_playbackFlag;
}

void ClickRecorder::StartRecordingThread()
{
	if (m_recordThread.joinable())
		return;
	{
		std::lock_guard lock(m_recordMutex);
		can_save = true;
	}
	m_recordFlag = true;
	m_recordThread = std::thread{ &ClickRecorder::VarsCheckThread, this };
}

void ClickRecorder::StopRecordingThread()
{
	{
		std::lock_guard lock(m_recordMutex);
		m_recordFlag = false;
		can_save = false;
	}

	m_recordCV.notify_one();

	if (m_recordThread.joinable())
		m_recordThread.join();
}

bool ClickRecorder::IsRecordingThreadAlive() const
{
	return m_recordFlag;
}

bool ClickRecorder::WaitPlaybackDelay(std::chrono::microseconds delay)
{
	using namespace std::chrono;
	if (biscotto::misc::compatibility_mode && delay <= milliseconds(20))
	{
		biscotto::precise_sleep(duration<double>(delay).count());
		return m_playbackFlag;
	}
	std::unique_lock lock(m_playbackMutex);
	return !m_playbackCV.wait_for(lock, delay, [&] { return !m_playbackFlag; });
}

void ClickRecorder::PlaybackThread()
{
	using namespace std::chrono;
	using namespace biscotto;
	using namespace clickrecorder;
	size_t index = 0;
	bool was_playing = false;

	while (m_playbackFlag)
	{
		const HWND target = clicking_window;
		if (playback_delays_.size() < 2 || !target || !(GetAsyncKeyState(VK_LBUTTON) & 0x8000) ||
		    (clicker::cursor_visible && !inventory))
		{
			if (was_playing)
			{
				if (randomize_start_point)
					index = static_cast<size_t>(random_int(0, static_cast<int>(playback_delays_.size() / 2) - 1)) * 2;
				click_start_point = static_cast<int>(index);
				was_playing = false;
			}
			WaitPlaybackDelay(milliseconds(10));
			continue;
		}

		if (!was_playing)
		{
			const int requested_index = click_start_point;
			index = requested_index > 0 ? static_cast<size_t>(requested_index) : 0;
			index -= index % 2;
			was_playing = true;
		}
		if (index + 1 >= playback_delays_.size())
			index = 0;

		const auto delay_at = [&](size_t position) {
			const double micros = playback_delays_[position] * 1000.0 / multiplier;
			return microseconds(static_cast<int>(std::min(micros, static_cast<double>(std::numeric_limits<int>::max()))));
		};
		if (!WaitPlaybackDelay(delay_at(index)))
			return;

		POINT point{};
		GetCursorPos(&point);
		ScreenToClient(target, &point);
		const LPARAM position = MAKELPARAM(point.x, point.y);
		PostMessageW(target, WM_LBUTTONDOWN, MK_LBUTTON, position);

		const auto sounds = clicksounds::pick_click_sounds();
		if (!sounds.first.empty())
			p_SoundPlayer->TriggerSoundPlay(sounds.first);

		const bool keep_playing = WaitPlaybackDelay(delay_at(index + 1));
		PostMessageW(target, WM_LBUTTONUP, 0, position);
		if (!keep_playing)
			return;
		if (!sounds.second.empty())
			p_SoundPlayer->TriggerSoundPlay(sounds.second);
		index += 2;
	}
}
