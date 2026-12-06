#pragma once

#include <Windows.h>
#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

namespace biscotto
{
	// Returns whether window is focused
	bool window_is_focused(const HWND& window);

	// Returns list of all files in directory with given extension
	std::vector<std::string> get_all_files_ext(const std::filesystem::path& path, const char* ext, const bool include_ext = false);

	// Returns executable path (including exe file name)
	std::filesystem::path get_exe_path();
	std::filesystem::path path_from_utf8(std::string_view name);
	std::string path_to_utf8(const std::filesystem::path& path);

	std::string get_date_str(std::string_view format);

	float random_float(float min, float max);

	int random_int(int min, int max);

	// https://blat-blatnik.github.io/computerBear/making-accurate-sleep-function/
	void precise_sleep(double seconds);
}
