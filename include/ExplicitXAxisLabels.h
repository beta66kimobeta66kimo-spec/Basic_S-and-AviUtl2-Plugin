#pragma once

#include "Color.h"
#include "ExplicitXAxis.h"
#include "PlotArea.h"
#include "TextRenderer.h"

#include <cstdint>
#include <string>
#include <vector>

class ChartRenderer;

enum class ExplicitXAxisChartKind
{
    Line,
    Scatter,
    Other
};

inline constexpr float kAxisTickLabelGap = 5.0f;
inline constexpr float kExplicitXAxisLabelFontSize = 13.0f;

struct ExplicitXAxisLabelCommand
{
    std::wstring text;
    TextPoint position;
    TextStyle style;
    double normalizedPosition = 0.0;
};

[[nodiscard]] bool ShouldDrawExplicitXAxisLabels(
    ExplicitXAxisChartKind chartKind,
    bool hasDataSeries,
    DataModel::XLayoutMode xMode,
    bool layoutValid,
    bool axisVisible,
    float renderAlpha) noexcept;

[[nodiscard]] std::uint32_t PackTextRgb(Color color) noexcept;

[[nodiscard]] std::vector<ExplicitXAxisLabelCommand>
BuildExplicitXAxisLabelCommands(
    const ExplicitXAxisLayout& layout,
    const PlotArea& plotArea,
    float axisBaselineY,
    float tickLength,
    Color axisColor,
    float axisOpacity,
    float renderAlpha,
    TextRect objectClip,
    float labelSize = kExplicitXAxisLabelFontSize);

void DrawExplicitXAxisLabels(
    ChartRenderer& renderer,
    ExplicitXAxisChartKind chartKind,
    bool hasDataSeries,
    DataModel::XLayoutMode xMode,
    const ExplicitXAxisLayout& layout,
    const PlotArea& plotArea,
    float axisBaselineY,
    float tickLength,
    Color axisColor,
    float axisOpacity,
    bool axisVisible,
    TextRect objectClip,
    float labelSize = kExplicitXAxisLabelFontSize);
