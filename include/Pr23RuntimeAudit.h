#pragma once

#ifdef _DEBUG
#include <windows.h>

#include <string>

inline void WritePr23RuntimeAudit(const std::wstring& line)
{
    wchar_t directory[MAX_PATH]{};
    const DWORD length = GetTempPathW(MAX_PATH, directory);
    if (length == 0 || length >= MAX_PATH) return;
    const std::wstring path = std::wstring(directory) + L"Basic_S_PR23_audit.log";
    const HANDLE file = CreateFileW(path.c_str(), FILE_APPEND_DATA, FILE_SHARE_READ | FILE_SHARE_WRITE,
        nullptr, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) return;
    const std::wstring record = line + L"\r\n";
    const int byteCount = WideCharToMultiByte(CP_UTF8, 0, record.data(), static_cast<int>(record.size()), nullptr, 0, nullptr, nullptr);
    if (byteCount > 0)
    {
        std::string utf8(static_cast<size_t>(byteCount), '\0');
        WideCharToMultiByte(CP_UTF8, 0, record.data(), static_cast<int>(record.size()), utf8.data(), byteCount, nullptr, nullptr);
        DWORD written = 0;
        WriteFile(file, utf8.data(), static_cast<DWORD>(utf8.size()), &written, nullptr);
    }
    CloseHandle(file);
}
#else
inline void WritePr23RuntimeAudit(const std::wstring&) {}
#endif
