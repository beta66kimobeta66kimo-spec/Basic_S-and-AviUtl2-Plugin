#pragma once
#include <windows.h>
#include <chrono>
#include <psapi.h>
#include <filesystem>
#include <fstream>
#include <mutex>
namespace Standalone::ImportDiagnostics {
using Clock=std::chrono::steady_clock;
inline void Record(const char* stage,double milliseconds) noexcept {
    try {
        wchar_t path[32768]{};
        const auto size=GetEnvironmentVariableW(L"BASICS_IMPORT_PROFILE_PATH",path,32768);
        if(!size || size>=32768)return;
        static std::mutex mutex;std::lock_guard lock(mutex);
        std::ofstream out(std::filesystem::path(path),std::ios::app);
        out<<stage<<','<<milliseconds<<'\n';
        PROCESS_MEMORY_COUNTERS_EX p{};
        if(K32GetProcessMemoryInfo(GetCurrentProcess(),reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&p),sizeof(p))){
            auto file=std::filesystem::path(path);file+=L".memory.csv";
            std::ofstream mem(file,std::ios::app);
            mem<<stage<<','<<GetTickCount64()<<','<<p.PrivateUsage<<','<<p.WorkingSetSize<<','<<p.PeakWorkingSetSize<<','<<p.PeakPagefileUsage<<'\n';
        }
    }catch(...){} // Diagnostics cannot change import success/atomicity.
}
inline void Record(const char* stage,Clock::time_point begin) noexcept {
    Record(stage,std::chrono::duration<double,std::milli>(Clock::now()-begin).count());
}
}
