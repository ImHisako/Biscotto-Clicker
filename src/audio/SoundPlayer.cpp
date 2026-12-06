#include "pch.h"
#include "audio/SoundPlayer.h"
#include "app/AppState.h"
#include "audio/SoundSettings.h"
#include "common/Helpers.h"
#include "common/Logger.h"

#include <limits>

namespace fs = std::filesystem;

biscotto::clicksounds::ClickSounds biscotto::clicksounds::pick_click_sounds()
{
	std::lock_guard lock(selection_mutex);
	if (!enabled || selected_clicksounds.empty())
		return {};
	return selected_clicksounds[biscotto::random_int(0, static_cast<int>(selected_clicksounds.size()) - 1)];
}

SoundPlayer::SoundPlayer()
{
	ZeroMemory(&m_format, sizeof(WAVEFORMATEX));
	m_format.wFormatTag = WAVE_FORMAT_PCM;
	m_format.nChannels = 2;
	m_format.wBitsPerSample = 16;
	m_format.nSamplesPerSec = 44100;
	m_format.nBlockAlign = m_format.nChannels * m_format.wBitsPerSample / 8;
	m_format.nAvgBytesPerSec = m_format.nSamplesPerSec * m_format.nBlockAlign;
	m_format.cbSize = 0;
}

SoundPlayer::~SoundPlayer()
{
	StopThread();
	if (m_hWaveOut)
		waveOutClose(m_hWaveOut);
}

void SoundPlayer::StartThread()
{
	if (m_thread.joinable())
		return;
	m_threadFlag = true;
	m_thread = std::thread{ &SoundPlayer::Thread, this };
}

void SoundPlayer::StopThread()
{
	{
		std::lock_guard<std::mutex> lock(m_mutex);
		m_threadFlag = false;
	}

	m_cv.notify_one();

	if (m_thread.joinable())
		m_thread.join();

	std::lock_guard lock(m_mutex);
	m_currentSoundBuf = nullptr;
	m_play = false;
	Reset();
}

bool SoundPlayer::IsThreadAlive() const
{
	return m_threadFlag;
}

void SoundPlayer::LoadSound(const fs::path& sound_file)
{
	const auto absolute_path = biscotto::misc::exe_path / sound_file;
	std::ifstream input(absolute_path, std::ios::binary | std::ios::ate);
	if (!input)
	{
		LOG_ERRORF("[SoundPlayer] Could not open %s", biscotto::path_to_utf8(absolute_path).c_str());
		return;
	}

	// The custom output device expects PCM payloads. WAV files use a 44-byte header.
	const std::streamoff offset = absolute_path.extension() == ".wav" ? 44 : 0;
	const std::streamoff size = input.tellg() - offset;
	if (size <= 0 || size > std::numeric_limits<DWORD>::max())
		return;
	std::vector<char> buffer(static_cast<size_t>(size));
	if (!input.seekg(offset, std::ios::beg) || !input.read(buffer.data(), size))
		return;

	std::lock_guard lock(m_mutex);
	m_soundBuffers.try_emplace(sound_file, std::move(buffer));
}

void SoundPlayer::UnloadSound(const fs::path& sound_file)
{
	std::lock_guard lock(m_mutex);
	const auto entry = m_soundBuffers.find(sound_file);
	if (entry == m_soundBuffers.end())
		return;
	if (m_currentSoundBuf == &entry->second)
	{
		m_currentSoundBuf = nullptr;
		m_play = false;
	}
	if (m_header.lpData == entry->second.data())
		Reset();
	m_soundBuffers.erase(entry);
}

void SoundPlayer::TriggerSoundPlay(const fs::path& sound_file)
{
	{
		std::lock_guard lock(m_mutex);
		if (!m_hWaveOut || !biscotto::clicksounds::use_custom_output)
		{
			const auto absolute_path = biscotto::misc::exe_path / sound_file;
			PlaySoundW(absolute_path.c_str(), nullptr, SND_FILENAME | SND_NODEFAULT | SND_ASYNC);
			return;
		}

		const auto entry = m_soundBuffers.find(sound_file);
		if (entry == m_soundBuffers.end())
			return;
		m_currentSoundBuf = &entry->second;
		m_play = true;
	}
	m_cv.notify_one();
}

void SoundPlayer::SetDeviceID(uint32_t id)
{
	std::lock_guard lock(m_mutex);
	HWAVEOUT new_device = nullptr;
	const auto result = waveOutOpen(&new_device, id, &m_format, 0, 0, CALLBACK_NULL);
	if (result != MMSYSERR_NOERROR)
	{
		LOG_ERRORF("[SoundPlayer] wave out open error: %u", result);
		return;
	}
	Reset();
	if (m_hWaveOut)
		waveOutClose(m_hWaveOut);
	m_hWaveOut = new_device;
}

bool SoundPlayer::GetAllOutputDevices(std::vector<std::string>& vec) const
{
	vec.clear();
	for (uint32_t i = 0; i < waveOutGetNumDevs(); i++)
	{
		WAVEOUTCAPS wave;
		ZeroMemory(&wave, sizeof(WAVEOUTCAPS));
		if (waveOutGetDevCaps(i, &wave, sizeof(WAVEOUTCAPS)) != MMSYSERR_NOERROR) 
			return false;
		char ch[32];
		char defaultChar = ' ';
		WideCharToMultiByte(CP_ACP, 0, wave.szPname, -1, ch, 32, &defaultChar, NULL);

		vec.emplace_back(ch);
	}
	return true;
}

void SoundPlayer::GetAllCompatibleSounds(std::vector<std::string>& vec) const
{
	vec.clear();
	vec = biscotto::get_all_files_ext(biscotto::misc::exe_path, ".wav", true);

	auto rawfiles = biscotto::get_all_files_ext(biscotto::misc::exe_path, ".raw", true);
	if (!rawfiles.empty())
		vec.insert(vec.end(), rawfiles.begin(), rawfiles.end());
}

void SoundPlayer::Thread()
{
	while (m_threadFlag)
	{
		std::unique_lock<std::mutex> lock(m_mutex);
		m_cv.wait(lock, [&] { return !m_threadFlag || m_play; });

		if (!m_threadFlag)
			break;

		if (biscotto::clicksounds::randomize_volume)
			m_vol = 0xFFFF * biscotto::random_int(biscotto::clicksounds::volume_min, biscotto::clicksounds::volume_max) / 100;
		else 
			m_vol = 0xFFFF * biscotto::clicksounds::volume_percent / 100;
			
		PlayQueuedSound();

		m_play = false;
	}
}

void SoundPlayer::Reset()
{
	if (m_hWaveOut && m_header.lpData)
	{
		waveOutReset(m_hWaveOut);
		waveOutUnprepareHeader(m_hWaveOut, &m_header, sizeof(m_header));
		m_header = {};
	}
}

void SoundPlayer::PlayQueuedSound()
{
	if (!m_hWaveOut || !m_currentSoundBuf)
		return;
	Reset();
	waveOutSetVolume(m_hWaveOut, MAKELONG(m_vol, m_vol));
	m_header.dwBufferLength = static_cast<DWORD>(m_currentSoundBuf->size());
	m_header.lpData = m_currentSoundBuf->data();
	if (waveOutPrepareHeader(m_hWaveOut, &m_header, sizeof(m_header)) == MMSYSERR_NOERROR)
		waveOutWrite(m_hWaveOut, &m_header, sizeof(m_header));
	m_currentSoundBuf = nullptr;
}
