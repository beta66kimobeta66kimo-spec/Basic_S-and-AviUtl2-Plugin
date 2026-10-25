#include "AxisTextLayout.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <windows.h>

std::wstring Utf8AxisLabel(std::string_view text)
{
    if (text.empty() || text.size() > static_cast<std::size_t>((std::numeric_limits<int>::max)())) return {};
    const int sourceLength = static_cast<int>(text.size());
    const int required = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS,
        text.data(), sourceLength, nullptr, 0);
    if (required <= 0) return {};
    std::wstring result(static_cast<std::size_t>(required), L'\0');
    return MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, text.data(),
        sourceLength, result.data(), required) == required ? result : std::wstring{};
}

CartesianAxisTextLayout BuildCartesianAxisTextLayout(
    TextRect objectBounds,
    const PlotArea& plotArea,
    float tickLength,
    float maximumYLabelWidth,
    float xLabelHeight,
    TextMetrics xTitleMetrics,
    TextMetrics yTitleMetrics,
    const AxisTitleState& titles,
    const AxisPresentationStyle& rawStyle,
    float xAnnotationDirection,
    float yAnnotationDirection) noexcept
{
    (void)objectBounds;
    const AxisPresentationStyle style = SanitizeAxisPresentationStyle(rawStyle);
    CartesianAxisTextLayout result;
    const auto xVisibility = ResolveAxisPresentationVisibility(style.showXAxis,
        style.showXTicks, style.showXLabels, titles.xEnabled,
        IsDrawableText(titles.xText) && IsValidAxisTitleText(titles.xText));
    const auto yVisibility = ResolveAxisPresentationVisibility(style.showYAxis,
        style.showYTicks, style.showYLabels, titles.yEnabled,
        IsDrawableText(titles.yText) && IsValidAxisTitleText(titles.yText));
    const float safeTick = (std::max)(tickLength, 0.0f);
    const float xTickSpace = xVisibility.ticks ? safeTick : 0.0f;
    const float yTickSpace = yVisibility.ticks ? safeTick : 0.0f;
    const float yLabelWidth = yVisibility.labels ? (std::max)(maximumYLabelWidth, 0.0f) : 0.0f;
    const float labelHeight = xVisibility.labels ? (std::max)(xLabelHeight, 0.0f) : 0.0f;
    const float yContent = yTickSpace +
        (yVisibility.labels ? kAxisTickLabelGap + yLabelWidth + kAxisTitleGap : 0.0f) +
        (yVisibility.title ? (std::max)(yTitleMetrics.height, style.titleSize) + kAxisTitleGap : 0.0f);
    const float xContent = xTickSpace + (xVisibility.labels ? kAxisTickLabelGap + labelHeight : 0.0f) +
        (xVisibility.title ? kAxisTitleGap + (std::max)(xTitleMetrics.height, style.titleSize) : 0.0f);
    const bool xBelow = xAnnotationDirection >= 0.0f;
    const bool yLeft = yAnnotationDirection >= 0.0f;
    const float yRequired = yVisibility.labels
        ? (std::max)(kCartesianYAxisLabelMargin, yContent)
        : (std::max)(50.0f, yContent + 10.0f);
    const float xRequired = (std::max)(40.0f, xContent + 8.0f);
    result.leftMargin = yLeft ? yRequired : 50.0f;
    result.rightMargin = yLeft ? 20.0f : (std::max)(20.0f, yRequired);
    result.topMargin = xBelow ? 20.0f : (std::max)(20.0f, xRequired);
    result.bottomMargin = xBelow ? xRequired : 40.0f;
    result.drawXTitle = xVisibility.title;
    result.drawYTitle = yVisibility.title;
    result.drawXLabels = xVisibility.labels;
    result.drawYLabels = yVisibility.labels;
    const float xOffset = xTickSpace +
        (xVisibility.labels ? kAxisTickLabelGap + labelHeight : 0.0f) +
        (xVisibility.title ? kAxisTitleGap : 0.0f);
    result.xTitleAnchor = {plotArea.x + plotArea.width * 0.5f,
        xBelow ? plotArea.y + plotArea.height + xOffset
               : plotArea.y - xOffset};
    const float yTitleHalf =
        (std::max)(yTitleMetrics.height, style.titleSize) * 0.5f;
    result.yTitleAnchor = {
        yLeft ? plotArea.x - yTitleHalf - 5.0f
              : plotArea.x + plotArea.width + yTitleHalf + 5.0f,
        plotArea.y + plotArea.height * 0.5f};
    result.xTitleBelow = xBelow;
    result.yTitleLeft = yLeft;
    return result;
}
