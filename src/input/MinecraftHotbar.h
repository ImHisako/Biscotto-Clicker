#pragma once

#include <iosfwd>
#include <vector>

namespace biscotto::input
{
    std::vector<int> read_minecraft_hotbar(std::istream& options);
}
