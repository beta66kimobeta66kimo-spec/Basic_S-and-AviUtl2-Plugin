#include "AxisPresentationStyle.h"

#include <algorithm>
#include <cmath>

namespace
{
bool InRange(float value, float minimum, float maximum) noexcept
{
    return std::isfinite(value) && value >= minimum && value <= maximum;
}
}

bool IsValidAxisPresentationStyle(const AxisPresentationStyle& style) noexcept
{
    return style.axisColor <= 0x00FFFFFFu && style.labelColor <= 0x00FFFFFFu &&
        style.titleColor <= 0x00FFFFFFu && InRange(style.axisWidth, 0.1f, 10.0f) &&
        InRange(style.axisOpacity, 0.0f, 100.0f) && InRange(style.tickLength, 0.0f, 30.0f) &&
        InRange(style.labelSize, 6.0f, 72.0f) && InRange(style.titleSize, 6.0f, 96.0f);
}

AxisPresentationStyle SanitizeAxisPresentationStyle(const AxisPresentationStyle& style) noexcept
{
    return IsValidAxisPresentationStyle(style) ? style : AxisPresentationStyle{};
}

AxisPresentationVisibility ResolveAxisPresentationVisibility(bool showAxis,
    bool showTicks, bool showLabels, bool titleEnabled, bool titleHasText) noexcept
{
    return {showAxis, showAxis && showTicks, showAxis && showLabels,
        showAxis && titleEnabled && titleHasText};
}

std::uint32_t ResolveAxisLabelColor(const AxisPresentationStyle& style) noexcept
{
    return style.followAxisColorForLabels ? style.axisColor : style.labelColor;
}

std::uint32_t ResolveAxisTitleColor(const AxisPresentationStyle& style) noexcept
{
    return style.followAxisColorForTitles ? style.axisColor : style.titleColor;
}

float ComposeAxisAlpha(float elementAlpha, float axisOpacityPercent,
    float renderAlpha) noexcept
{
    const auto safe = [](float value, float maximum) {
        return (std::clamp)(std::isfinite(value) ? value : 0.0f, 0.0f, maximum);
    };
    return safe(elementAlpha, 1.0f) * (safe(axisOpacityPercent, 100.0f) / 100.0f) *
        safe(renderAlpha, 1.0f);
}

bool SupportsAxisPresentationStyle(int chartType) noexcept
{
    return chartType >= 0 && chartType <= 2;
}
