#pragma once

#include <cstdint>
#include <string>
#include <string_view>

namespace ColorCodec
{
// Custom editor and FILTER_ITEM_COLOR state use 0x00RRGGBB.
// The Host text contract is exactly six hexadecimal RRGGBB digits.
[[nodiscard]] inline std::string FormatHostColorRRGGBB(std::uint32_t color)
{
    static constexpr char digits[] = "0123456789ABCDEF";
    std::string result(6, '0');
    color &= 0x00FFFFFFu;
    for (int index = 5; index >= 0; --index)
    {
        result[static_cast<std::size_t>(index)] = digits[color & 0x0Fu];
        color >>= 4;
    }
    return result;
}

[[nodiscard]] inline bool ParseHostColorRRGGBB(
    std::wstring_view text, std::uint32_t& color) noexcept
{
    if (text.size() != 6) return false;
    std::uint32_t result = 0;
    for (const wchar_t character : text)
    {
        std::uint32_t digit = 0;
        if (character >= L'0' && character <= L'9')
            digit = static_cast<std::uint32_t>(character - L'0');
        else if (character >= L'A' && character <= L'F')
            digit = static_cast<std::uint32_t>(character - L'A' + 10);
        else if (character >= L'a' && character <= L'f')
            digit = static_cast<std::uint32_t>(character - L'a' + 10);
        else
            return false;
        result = (result << 4) | digit;
    }
    color = result;
    return true;
}

// Win32 COLORREF is 0x00BBGGRR; internal RGB is 0x00RRGGBB.
[[nodiscard]] inline std::uint32_t ColorRefToInternalRgb(
    std::uint32_t colorRef) noexcept
{
    return ((colorRef & 0x0000FFu) << 16) |
        (colorRef & 0x00FF00u) | ((colorRef & 0xFF0000u) >> 16);
}

[[nodiscard]] inline std::uint32_t InternalRgbToColorRef(
    std::uint32_t rgb) noexcept
{
    return ColorRefToInternalRgb(rgb);
}
}
