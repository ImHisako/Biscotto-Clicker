#include "pch.h"
#include "input/MinecraftHotbar.h"

#include "input/Keys.h"

#include <charconv>
#include <string_view>

namespace biscotto::input
{
std::vector<int> read_minecraft_hotbar(std::istream& options)
{
    constexpr std::string_view prefix = "key_key.hotbar.";
    std::vector<int> keycodes(9, 0);
    std::string line;
    while (std::getline(options, line))
    {
        if (line.compare(0, prefix.size(), prefix) != 0 || line.size() <= prefix.size() + 2)
            continue;
        const auto slot = line[prefix.size()];
        if (slot < '1' || slot > '9' || line[prefix.size() + 1] != ':')
            continue;
        if (line.back() == '\r')
            line.pop_back();

        int keycode = 0;
        const auto last = line.data() + line.size();
        const auto result = std::from_chars(line.data() + prefix.size() + 2, last, keycode);
        if (result.ec != std::errc{} || result.ptr != last)
            continue;
        const auto key = mc_as_vkc.find(keycode == -1 ? slot - '1' + 2 : keycode);
        if (key != mc_as_vkc.end())
            keycodes[slot - '1'] = key->second;
    }

    for (const int keycode : keycodes)
        if (keycode == 0)
            return {};
    return keycodes;
}
}
