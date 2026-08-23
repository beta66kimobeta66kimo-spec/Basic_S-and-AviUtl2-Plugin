#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "Color.h"
#include "HeatmapValueMapping.h"
#include "HeatmapGeometry.h"
#include "MatrixData.h"
#include "PlotArea.h"
#include "TextRendererMath.h"

struct HeatmapLabels
{
    std::vector<std::wstring> rowLabels;
    std::vector<std::wstring> columnLabels;
};

struct HeatmapPresentationLayout
{
    bool valid = false;
    PlotArea cellPlot;
    PlotArea legendBar;
};

struct HeatmapLegendSegment
{
    PlotArea bounds;
    Color color;
};

struct HeatmapLegend
{
    bool valid = false;
    HeatmapRange range;
    std::wstring minimumLabel;
    std::wstring maximumLabel;
    std::vector<HeatmapLegendSegment> segments;
};

enum class HeatmapLabelTiming { WithCells = 0, AfterCells = 1 };
enum class HeatmapRevealPattern { Cell = 0, Row = 1, Column = 2 };
enum class HeatmapRevealTiming { Together = 0, Sequential = 1 };

struct HeatmapRevealState
{
    std::vector<float> cellAlpha;
    std::vector<float> labelAlpha;
};

inline constexpr std::size_t kHeatmapLegendSegmentCount = 24;

[[nodiscard]] std::wstring FormatHeatmapValue(double value);
// Host TEXT readback may represent line breaks as literal escape sequences.
// Normalize that boundary representation to LF before parsing or presenting
// labels in a multiline EDIT control.
[[nodiscard]] std::wstring NormalizeHeatmapLabelText(
    std::wstring_view serialized);
[[nodiscard]] HeatmapLabels GenerateDefaultHeatmapLabels(
    std::size_t rows, std::size_t columns);
[[nodiscard]] std::vector<std::wstring> ParseHeatmapCategoryLabels(
    std::wstring_view serialized, std::size_t count, wchar_t prefix);
[[nodiscard]] std::wstring SerializeHeatmapCategoryLabels(
    const std::vector<std::wstring>& labels);
[[nodiscard]] std::wstring FormatHeatmapCategoryLabelsForEditor(
    const std::vector<std::wstring>& labels);
[[nodiscard]] HeatmapPresentationLayout BuildHeatmapPresentationLayout(
    const PlotArea& outerPlot, bool reserveCategoryLabels,
    bool reserveLegend, float maximumRowLabelWidth,
    float columnLabelHeight, float legendLabelHeight) noexcept;
[[nodiscard]] bool CanFitHeatmapCellLabel(
    const PlotArea& cellBounds, float textWidth, float textHeight,
    float padding = 2.0f) noexcept;
[[nodiscard]] std::optional<float> FitHeatmapCellLabelFontSize(
    const PlotArea& cellBounds, float measuredWidth, float measuredHeight,
    float requestedFontSize, float minimumFontSize = 6.0f,
    float padding = 2.0f) noexcept;
[[nodiscard]] bool CanDrawHeatmapCategoryLabels(
    const HeatmapPresentationLayout& layout, std::size_t rows,
    std::size_t columns, float maximumColumnLabelWidth,
    float rowLabelHeight, float padding = 2.0f) noexcept;
[[nodiscard]] TextPoint GetHeatmapRowLabelAnchor(
    const HeatmapPresentationLayout& layout, std::size_t row,
    std::size_t rows, float gap = 6.0f) noexcept;
[[nodiscard]] TextPoint GetHeatmapColumnLabelAnchor(
    const HeatmapPresentationLayout& layout, std::size_t column,
    std::size_t columns, float gap = 6.0f) noexcept;
[[nodiscard]] HeatmapLegend BuildHeatmapLegend(
    const MatrixData& matrix, const PlotArea& legendBar,
    const Color& lowColor, const Color& highColor,
    std::size_t segmentCount = kHeatmapLegendSegmentCount);
[[nodiscard]] HeatmapRevealState BuildHeatmapRevealState(
    const std::vector<HeatmapCell>& drawableCells, float progress,
    HeatmapRevealPattern pattern, HeatmapRevealTiming timing,
    HeatmapLabelTiming labelTiming);
