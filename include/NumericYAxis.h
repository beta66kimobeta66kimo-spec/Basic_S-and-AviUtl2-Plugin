#pragma once

#include "Axis.h"
#include "ChartPadding.h"
#include "ExplicitXAxisLabels.h"
#include "Grid.h"
#include "NumericAxis.h"
#include "PlotArea.h"
#include "Scale.h"

#include <string>
#include <vector>

class ChartRenderer;

enum class NumericYAxisChartKind
{
    Bar,
    Line,
    Scatter,
    BoxPlot,
    Polar
};

inline constexpr float kCartesianYAxisLabelMargin = 96.0f;

struct NumericYAxisTick
{
    double value = 0.0;
    float pixelY = 0.0f;
    float normalizedAxisPosition = 0.0f;
    std::string label;
};

struct NumericYAxisLayout
{
    NumericAxis::Domain scaleDomain;
    NumericAxis::TickSet candidateTicks;
    std::vector<NumericYAxisTick> visibleTicks;
    bool valid = false;
};

struct NumericYAxisLabelCommand
{
    std::wstring text;
    TextPoint position;
    TextStyle style;
    double value = 0.0;
};

[[nodiscard]] bool UsesNumericYAxisLabels(
    NumericYAxisChartKind chartKind) noexcept;

[[nodiscard]] bool ShouldDrawNumericYAxisLabels(
    NumericYAxisChartKind chartKind,
    bool layoutValid,
    bool axisVisible,
    float renderAlpha) noexcept;

[[nodiscard]] ChartPadding WithNumericYAxisLabelMargin(
    ChartPadding padding) noexcept;

[[nodiscard]] NumericYAxisLayout BuildNumericYAxisTicks(
    const Scale& scale,
    const PlotArea& plotArea,
    int targetTickCount = 6);

void ApplyNumericYAxisGeometry(
    const NumericYAxisLayout& layout,
    Grid& grid,
    Axis& yAxis);

[[nodiscard]] std::vector<NumericYAxisLabelCommand>
BuildNumericYAxisLabelCommands(
    const NumericYAxisLayout& layout,
    float axisBaselineX,
    float tickLength,
    Color axisColor,
    float axisOpacity,
    float renderAlpha,
    TextRect objectClip,
    float labelSize = kExplicitXAxisLabelFontSize);

void DrawNumericYAxisLabels(
    ChartRenderer& renderer,
    NumericYAxisChartKind chartKind,
    const NumericYAxisLayout& layout,
    const Axis& yAxis,
    TextRect objectClip,
    Color labelColor,
    float labelSize = kExplicitXAxisLabelFontSize);
