#pragma once

#include <string>

namespace biscotto::input
{
    void process_hotkeys();
    void begin_key_binding(std::string& label, int& keycode);
    const char* key_label(const std::string& label);
}
