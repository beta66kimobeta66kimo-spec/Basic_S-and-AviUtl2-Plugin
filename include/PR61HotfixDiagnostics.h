#pragma once

#include <string_view>

// Retained only as a compile-time diagnostic hook for targeted regression
// builds. Production builds leave BASIC_S_ENABLE_PR61_HOTFIX_DIAGNOSTICS
// undefined, so no diagnostic file is opened or modified.
void LogPR61HotfixDiagnostic(std::wstring_view tag,
    std::wstring_view fields = {}) noexcept;
