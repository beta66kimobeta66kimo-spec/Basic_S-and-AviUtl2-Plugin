#pragma once

#include <cmath>
#include <iomanip>
#include <limits>
#include <sstream>
#include <string>

namespace Standalone::PresentationLayout
{
enum class Page : int { TitlesLegend, Series, LayoutTheme };

[[nodiscard]] inline std::wstring FormatNumber(double value,
    int maximumDecimals = 3)
{
    if (!std::isfinite(value)) return L"";
    std::wostringstream stream;
    stream << std::fixed << std::setprecision((std::max)(0, maximumDecimals))
        << value;
    std::wstring result = stream.str();
    const auto dot = result.find(L'.');
    if (dot != std::wstring::npos)
    {
        while (!result.empty() && result.back() == L'0') result.pop_back();
        if (!result.empty() && result.back() == L'.') result.pop_back();
    }
    if (result == L"-0") result = L"0";
    return result;
}
}
