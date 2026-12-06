#pragma once

#include <Windows.h>
#include <string>
#include <vector>

namespace biscotto::misc
{
struct ProcInfo
{
    DWORD proc_id;
    std::wstring title;
    HWND hwnd;
};

std::vector<ProcInfo> get_window_list();
void update_clicking_window();
}
