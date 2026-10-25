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
    return style.axisColor <= 0x00FFFFFFu &&
        style.xAxisColor <= 0x00FFFFFFu && style.yAxisColor <= 0x00FFFFFFu &&
        style.tickColor <= 0x00FFFFFFu && style.labelColor <= 0x00FFFFFFu &&
        style.titleColor <= 0x00FFFFFFu && InRange(style.axisWidth, 0.1f, 10.0f) &&
        InRange(style.axisOpacity, 0.0f, 100.0f) && InRange(style.tickLength, 0.0f, 30.0f) &&
        InRange(style.xAxisWidth, 0.1f, 10.0f) &&
        InRange(style.yAxisWidth, 0.1f, 10.0f) &&
        InRange(style.xAxisOpacity, 0.0f, 100.0f) &&
        InRange(style.yAxisOpacity, 0.0f, 100.0f) &&
        InRange(style.tickWidth, 0.1f, 10.0f) &&
        InRange(style.labelSize, 6.0f, 72.0f) && InRange(style.titleSize, 6.0f, 96.0f) &&
        static_cast<int>(style.xPosition) >= 0 && static_cast<int>(style.xPosition) <= 3 &&
        static_cast<int>(style.yPosition) >= 0 && static_cast<int>(style.yPosition) <= 3 &&
        static_cast<int>(style.titlePosition) >= 0 &&
        static_cast<int>(style.titlePosition) <= 1 &&
        std::isfinite(style.xCustomValue) && std::isfinite(style.yCustomValue);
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
    return (chartType >= 0 && chartType <= 2) || chartType == 7 || chartType == 8;
}

namespace
{
AxisLinePlacement ResolvePlacement(double requested, double minimum,
    double maximum, float pixelMinimum, float pixelMaximum, bool inverted) noexcept
{
    if (!std::isfinite(requested) || !std::isfinite(minimum) ||
        !std::isfinite(maximum) || maximum < minimum ||
        !std::isfinite(pixelMinimum) || !std::isfinite(pixelMaximum) ||
        pixelMaximum < pixelMinimum) return {};
    const double clamped = (std::clamp)(requested, minimum, maximum);
    const double ratio = maximum > minimum
        ? (clamped - minimum) / (maximum - minimum) : 0.5;
    const double mapped = inverted ? 1.0 - ratio : ratio;
    const float coordinate = pixelMinimum + static_cast<float>(mapped) *
        (pixelMaximum - pixelMinimum);
    const float center = (pixelMinimum + pixelMaximum) * 0.5f;
    return {coordinate, coordinate <= center ? -1.0f : 1.0f,
        requested != clamped, true};
}
}

AxisLinePlacement ResolveXAxisPlacement(XAxisPosition position,
    double customValue, double yMinimum, double yMaximum,
    float plotTop, float plotBottom) noexcept
{
    if (position == XAxisPosition::Bottom)
        return {plotBottom, 1.0f, false, true};
    if (position == XAxisPosition::Top)
        return {plotTop, -1.0f, false, true};
    return ResolvePlacement(position == XAxisPosition::Zero ? 0.0 : customValue,
        yMinimum, yMaximum, plotTop, plotBottom, true);
}

AxisLinePlacement ResolveYAxisPlacement(YAxisPosition position,
    double customValue, double xMinimum, double xMaximum,
    float plotLeft, float plotRight) noexcept
{
    if (position == YAxisPosition::Left)
        return {plotLeft, -1.0f, false, true};
    if (position == YAxisPosition::Right)
        return {plotRight, 1.0f, false, true};
    AxisLinePlacement result = ResolvePlacement(
        position == YAxisPosition::Zero ? 0.0 : customValue,
        xMinimum, xMaximum, plotLeft, plotRight, false);
    if (result.valid)
    {
        const float center = (plotLeft + plotRight) * 0.5f;
        result.annotationDirection = result.coordinate <= center ? -1.0f : 1.0f;
    }
    return result;
}
