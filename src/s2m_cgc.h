#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace s2m_cgc
{
    void feed(int mode, const std::vector<uint64_t>& keep);
    std::string stat();
    bool hooked();   // true once the exe+0xd2352 detour is installed (its prologue then no longer matches the stock bytes)
}
