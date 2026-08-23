#pragma once

#include <cstdint>

inline constexpr float kDefaultAxisWidth = 3.0f;
inline constexpr float kDefaultAxisOpacity = 100.0f;
inline constexpr float kDefaultAxisTickLength = 10.0f;
inline constexpr float kDefaultAxisLabelSize = 13.0f;
inline constexpr float kDefaultAxisTitleSize = 15.0f;
inline constexpr std::uint32_t kDefaultAxisColor = 0x00FFFFFFu;

struct AxisPresentationStyle
{
    bool showXAxis = true;
    bool showYAxis = true;
    std::uint32_t axisColor = kDefaultAxisColor;
    float axisWidth = kDefaultAxisWidth;
    float axisOpacity = kDefaultAxisOpacity;
    bool showXTicks = true;
    bool showYTicks = true;
    float tickLength = kDefaultAxisTickLength;
    bool showXLabels = true;
    bool showYLabels = true;
    float labelSize = kDefaultAxisLabelSize;
    bool followAxisColorForLabels = true;
    std::uint32_t labelColor = kDefaultAxisColor;
    float titleSize = kDefaultAxisTitleSize;
    bool followAxisColorForTitles = true;
    std::uint32_t titleColor = kDefaultAxisColor;
};

struct AxisPresentationVisibility
{
    bool baseline = false;
    bool ticks = false;
    bool labels = false;
    bool title = false;
};

[[nodiscard]] bool IsValidAxisPresentationStyle(const AxisPresentationStyle& style) noexcept;
[[nodiscard]] AxisPresentationStyle SanitizeAxisPresentationStyle(const AxisPresentationStyle& style) noexcept;
[[nodiscard]] AxisPresentationVisibility ResolveAxisPresentationVisibility(
    bool showAxis, bool showTicks, bool showLabels, bool titleEnabled,
    bool titleHasText) noexcept;
[[nodiscard]] std::uint32_t ResolveAxisLabelColor(const AxisPresentationStyle& style) noexcept;
[[nodiscard]] std::uint32_t ResolveAxisTitleColor(const AxisPresentationStyle& style) noexcept;
[[nodiscard]] float ComposeAxisAlpha(float elementAlpha,
    float axisOpacityPercent, float renderAlpha) noexcept;
[[nodiscard]] bool SupportsAxisPresentationStyle(int chartType) noexcept;

