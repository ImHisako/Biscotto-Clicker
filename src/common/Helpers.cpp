#include "pch.h"
#include "common/Helpers.h"

#include <iomanip>

namespace biscotto 
{
	bool window_is_focused(const HWND& window)
	{
		return GetForegroundWindow() == window;
	}

	namespace
	{
		std::mt19937& random_engine()
		{
			thread_local std::mt19937 engine(std::random_device{}());
			return engine;
		}
	}

	std::vector<std::string> get_all_files_ext(const std::filesystem::path& path, const char* ext, const bool includeExt)
	{
		std::vector<std::string> files;
		std::error_code error;
		const std::filesystem::directory_iterator end;
		for (std::filesystem::directory_iterator entry(path, error); !error && entry != end; entry.increment(error))
		{
			std::error_code entry_error;
			if (entry->path().extension() == ext && entry->is_regular_file(entry_error))
				files.push_back((includeExt ? entry->path().filename() : entry->path().stem()).string());
		}
		return files;
	}

	std::filesystem::path get_exe_path()
	{
		std::wstring path(MAX_PATH, L'\0');
		while (true)
		{
			const auto size = static_cast<DWORD>(path.size());
			const auto written = GetModuleFileNameW(nullptr, path.data(), size);
			if (written == 0)
				return {};
			if (written < size)
				return path.substr(0, written);
			path.resize(path.size() * 2);
		}
	}

	std::string get_date_str(std::string_view format)
	{
		std::ostringstream ss;
		auto t = std::time(nullptr);
		tm newtime{};

		localtime_s(&newtime, &t);

		ss << std::put_time(&newtime, format.data());
		return ss.str();
	}

	std::filesystem::path path_from_utf8(std::string_view name)
	{
		return std::filesystem::path(std::u8string(name.begin(), name.end()));
	}

	std::string path_to_utf8(const std::filesystem::path& path)
	{
		const auto utf8 = path.u8string();
		return std::string(reinterpret_cast<const char*>(utf8.data()), utf8.size());
	}

	float random_float(float min, float max)
	{
		std::uniform_real_distribution<float> dis(min, max);
		return dis(random_engine());
	}

	int random_int(int min, int max)
	{
		std::uniform_int_distribution<int> dis(min, max);
		return dis(random_engine());
	}

	void precise_sleep(double seconds)
	{
		thread_local double estimate = 0.005;
		thread_local double mean = 0.005;
		thread_local double m2 = 0;
		thread_local int64_t count = 1;

		while (seconds > estimate) {
			auto start = std::chrono::steady_clock::now();
			std::this_thread::sleep_for(std::chrono::milliseconds(1));
			auto end = std::chrono::steady_clock::now();

			double observed = std::chrono::duration<double>(end - start).count();
			seconds -= observed;

			++count;
			double delta = observed - mean;
			mean += delta / count;
			m2 += delta * (observed - mean);
			double stddev = sqrt(m2 / (count - 1));
			estimate = mean + stddev;
		}

		const auto start = std::chrono::steady_clock::now();
		while (std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count() < seconds)
		{
		}
	}

}
