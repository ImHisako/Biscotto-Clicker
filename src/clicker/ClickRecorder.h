#pragma once

#include <Windows.h>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

class ClickRecorder
{
public:
	~ClickRecorder();

public:
	void CalcVars();
	void Reset();
	void SaveDelay();
	size_t DelayCount();

	bool LoadFile(const std::string& name, const std::string& ext = ".txt");
	void SaveFile(const std::string& name, const std::string& ext = ".txt");

public:
	void StartPlaybackThread();
	void StopPlaybackThread();
	bool IsPlaybackThreadAlive() const;

	void StartRecordingThread();
	void StopRecordingThread();
	bool IsRecordingThreadAlive() const;

private:
	void PlaybackThread();
	void VarsCheckThread();
	bool WaitPlaybackDelay(std::chrono::microseconds delay);

private:
	int isFirst_click = 0;
	int k = 0;
	bool down = false;
	bool can_save = false;
	std::chrono::duration<float, std::milli> elapsed{};

private:
	std::thread m_playbackThread, m_recordThread;
	std::mutex m_playbackMutex, m_recordMutex;
	std::condition_variable m_playbackCV, m_recordCV;
	std::atomic_bool m_playbackFlag = false, m_recordFlag = false;
	std::vector<float> playback_delays_;
};

inline auto p_clickRecorder = std::make_unique<ClickRecorder>();
