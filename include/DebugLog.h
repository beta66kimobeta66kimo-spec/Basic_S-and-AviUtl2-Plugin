#pragma once

#include <fstream>

inline void DebugLog(const char* text)
{
    static std::ofstream log("C:\\Temp\\Basic_S.log", std::ios::app);

    log << text << '\n';
    log.flush();
}