#pragma once

#include <Windows.h>
#include <mmsystem.h>
#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <mutex>
#include <thread>
#include <unordered_map>
#include <vector>

// play sound using mmeapi
class SoundPlayer
{
public:
	SoundPlayer();
	~SoundPlayer();

public:
	void StartThread();
	void StopThread();
	bool IsThreadAlive() const;

	void LoadSound(const std::filesystem::path& sound_file);
	void UnloadSound(const std::filesystem::path& sound_file);

	// play sound by given sound file
	void TriggerSoundPlay(const std::filesystem::path& sound_file);

	void SetDeviceID(uint32_t id);

	bool GetAllOutputDevices(std::vector<std::string>& vec) const;
	void GetAllCompatibleSounds(std::vector<std::string>& vec) const;

private:
	void Thread();
	void Reset();
	void PlayQueuedSound();

	HWAVEOUT m_hWaveOut = {};
	WAVEFORMATEX m_format = {};
	WAVEHDR m_header{};

	bool m_play = false;
	std::thread m_thread;
	std::atomic_bool m_threadFlag = false;
	std::condition_variable m_cv;
	std::mutex m_mutex;

	std::vector<char>* m_currentSoundBuf = nullptr;
	std::unordered_map<std::filesystem::path, std::vector<char>> m_soundBuffers;
	DWORD m_vol = 0xFFFF;
};

inline auto p_SoundPlayer = std::make_unique<SoundPlayer>();
