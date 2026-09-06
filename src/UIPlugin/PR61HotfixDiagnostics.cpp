#include "PR61HotfixDiagnostics.h"

#if defined(_DEBUG) && defined(BASIC_S_ENABLE_PR61_HOTFIX_DIAGNOSTICS)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <mutex>
#include <string>

namespace
{
std::mutex g_logMutex;
HANDLE g_log = INVALID_HANDLE_VALUE;

std::string Utf8(std::wstring_view text)
{
    if (text.empty()) return {};
    const int size = WideCharToMultiByte(CP_UTF8, 0, text.data(),
        static_cast<int>(text.size()), nullptr, 0, nullptr, nullptr);
    if (size <= 0) return {};
    std::string result(static_cast<std::size_t>(size), '\0');
    WideCharToMultiByte(CP_UTF8, 0, text.data(),
        static_cast<int>(text.size()), result.data(), size, nullptr, nullptr);
    return result;
}

void WriteLine(std::wstring_view line) noexcept
{
    if (g_log == INVALID_HANDLE_VALUE) return;
    std::string bytes = Utf8(line);
    bytes += "\r\n";
    DWORD written = 0;
    (void)WriteFile(g_log, bytes.data(), static_cast<DWORD>(bytes.size()),
        &written, nullptr);
    (void)FlushFileBuffers(g_log);
}

void EnsureSession() noexcept
{
    if (g_log != INVALID_HANDLE_VALUE) return;
    wchar_t temporary[MAX_PATH]{};
    const DWORD length = GetTempPathW(MAX_PATH, temporary);
    if (length == 0 || length >= MAX_PATH) return;
    const std::wstring path = std::wstring(temporary) +
        L"Basic_S_pr61_hotfixA_debug.log";
    g_log = CreateFileW(path.c_str(), GENERIC_WRITE, FILE_SHARE_READ,
        nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (g_log == INVALID_HANDLE_VALUE) return;
    SYSTEMTIME now{};
    GetLocalTime(&now);
    wchar_t session[256]{};
    swprintf_s(session,
        L"[PR61_HOTFIX_A_SESSION] pid=%lu thread=%lu timestamp=%04u-%02u-%02uT%02u:%02u:%02u.%03u",
        GetCurrentProcessId(), GetCurrentThreadId(), now.wYear, now.wMonth,
        now.wDay, now.wHour, now.wMinute, now.wSecond, now.wMilliseconds);
    WriteLine(session);
}
}
#endif

void LogPR61HotfixDiagnostic(std::wstring_view tag,
    std::wstring_view fields) noexcept
{
#if defined(_DEBUG) && defined(BASIC_S_ENABLE_PR61_HOTFIX_DIAGNOSTICS)
    std::lock_guard lock(g_logMutex);
    EnsureSession();
    if (g_log == INVALID_HANDLE_VALUE) return;
    SYSTEMTIME now{};
    GetLocalTime(&now);
    wchar_t prefix[256]{};
    swprintf_s(prefix,
        L"[%.*s] pid=%lu thread=%lu timestamp=%02u:%02u:%02u.%03u",
        static_cast<int>(tag.size()), tag.data(), GetCurrentProcessId(),
        GetCurrentThreadId(), now.wHour, now.wMinute, now.wSecond,
        now.wMilliseconds);
    std::wstring line(prefix);
    if (!fields.empty())
    {
        line.push_back(L' ');
        line.append(fields);
    }
    WriteLine(line);
#else
    (void)tag;
    (void)fields;
#endif
}
