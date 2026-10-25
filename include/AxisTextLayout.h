#pragma once

#include "Axis.h"
#include "AxisPresentationStyle.h"
#include "ChartPadding.h"
#include "ExplicitXAxisLabels.h"
#include "NumericYAxis.h"
#include "PlotArea.h"
#include "TextRenderer.h"

#include <string>
#include <vector>
#include <algorithm>
#include <cmath>

class ChartRenderer;

inline constexpr std::size_t kAxisTitleMaximumLength = 128;
inline constexpr float kAxisTitleFontSize = kDefaultAxisTitleSize;
inline constexpr float kAxisTitleGap = 6.0f;

struct AxisTitleState
{
    bool xEnabled = false;
    std::wstring xText;
    bool yEnabled = false;
    std::wstring yText;
};

struct CartesianAxisTextLayout
{
    float leftMargin = kCartesianYAxisLabelMargin;
    float rightMargin = 20.0f;
    float topMargin = 20.0f;
    float bottomMargin = 40.0f;
    TextPoint xTitleAnchor{};
    TextPoint yTitleAnchor{};
    bool drawXTitle = false;
    bool drawYTitle = false;
    bool drawXLabels = false;
    bool drawYLabels = false;
    bool xTitleBelow = true;
    bool yTitleLeft = true;
};

[[nodiscard]] inline bool SupportsCartesianAxisText(int chartType) noexcept
{
    return chartType >= 0 && chartType <= 2; // Bar, Line, Scatter only.
}

[[nodiscard]] inline bool IsValidAxisTitleText(std::wstring_view text) noexcept
{
    return text.size() <= kAxisTitleMaximumLength &&
        std::find(text.begin(), text.end(), L'\0') == text.end();
}
[[nodiscard]] inline bool ShouldDrawAxisTitle(bool enabled,
    std::wstring_view text, bool axisVisible, float axisOpacity,
    float renderAlpha) noexcept
{
    return enabled && IsDrawableText(text) && IsValidAxisTitleText(text) &&
        axisVisible && ClampTextOpacity(axisOpacity) > 0.0f &&
        ClampTextOpacity(renderAlpha) > 0.0f;
}
[[nodiscard]] inline int ComputeAxisLabelSkipFactor(float measuredExtent,
    float pixelSpacing) noexcept
{
    if (!std::isfinite(measuredExtent) || measuredExtent <= 0.0f ||
        !std::isfinite(pixelSpacing) || pixelSpacing <= 0.0f) return 1;
    return (std::max)(1, static_cast<int>(std::ceil(
        (measuredExtent + kAxisTickLabelGap) / pixelSpacing)));
}
[[nodiscard]] std::wstring Utf8AxisLabel(std::string_view text);

[[nodiscard]] CartesianAxisTextLayout BuildCartesianAxisTextLayout(
    TextRect objectBounds,
    const PlotArea& plotArea,
    float tickLength,
    float maximumYLabelWidth,
    float xLabelHeight,
    TextMetrics xTitleMetrics,
    TextMetrics yTitleMetrics,
    const AxisTitleState& titles,
    const AxisPresentationStyle& style,
    float xAnnotationDirection = 1.0f,
    float yAnnotationDirection = 1.0f) noexcept;

void DrawCartesianAxisTitles(
    ChartRenderer& renderer,
    const AxisTitleState& titles,
    const CartesianAxisTextLayout& layout,
    const Axis& xAxis,
    const Axis& yAxis,
    const AxisPresentationStyle& style,
    TextRect objectClip);
