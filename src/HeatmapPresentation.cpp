#include "HeatmapPresentation.h"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <system_error>

namespace
{
constexpr float kCategoryGap = 6.0f;
constexpr float kLegendGap = 10.0f;
constexpr float kLegendBarHeight = 12.0f;
constexpr float kLegendLabelGap = 4.0f;

bool IsValidPlot(const PlotArea& plot) noexcept
{
    return std::isfinite(plot.x) && std::isfinite(plot.y) &&
        std::isfinite(plot.width) && std::isfinite(plot.height) &&
        plot.width > 0.0f && plot.height > 0.0f;
}
}

std::wstring FormatHeatmapValue(double value)
{
    if (!std::isfinite(value)) return {};
    char buffer[64]{};
    const auto result = std::to_chars(
        buffer, buffer + sizeof(buffer), value, std::chars_format::general, 6);
    if (result.ec != std::errc{}) return {};
    return std::wstring(buffer, result.ptr);
}

std::wstring NormalizeHeatmapLabelText(std::wstring_view serialized)
{
    std::wstring normalized;
    normalized.reserve(serialized.size());
    for (std::size_t index = 0; index < serialized.size(); ++index)
    {
        const wchar_t current = serialized[index];
        if (current == L'\\' && index + 1 < serialized.size())
        {
            const wchar_t escaped = serialized[index + 1];
            if (escaped == L'n')
            {
                normalized.push_back(L'\n');
                ++index;
                continue;
            }
            if (escaped == L'r')
            {
                normalized.push_back(L'\n');
                ++index;
                // Treat an escaped CRLF pair as one canonical LF.
                if (index + 2 < serialized.size() &&
                    serialized[index + 1] == L'\\' &&
                    serialized[index + 2] == L'n')
                    index += 2;
                continue;
            }
        }
        if (current == L'\r')
        {
            normalized.push_back(L'\n');
            if (index + 1 < serialized.size() && serialized[index + 1] == L'\n')
                ++index;
            continue;
        }
        normalized.push_back(current);
    }
    return normalized;
}

HeatmapLabels GenerateDefaultHeatmapLabels(
    std::size_t rows, std::size_t columns)
{
    HeatmapLabels labels;
    labels.rowLabels.reserve(rows);
    labels.columnLabels.reserve(columns);
    for (std::size_t row = 0; row < rows; ++row)
        labels.rowLabels.push_back(L"R" + std::to_wstring(row + 1));
    for (std::size_t column = 0; column < columns; ++column)
        labels.columnLabels.push_back(L"C" + std::to_wstring(column + 1));
    return labels;
}

std::vector<std::wstring> ParseHeatmapCategoryLabels(
    std::wstring_view serialized, std::size_t count, wchar_t prefix)
{
    const std::wstring normalized = NormalizeHeatmapLabelText(serialized);
    serialized = normalized;
    std::vector<std::wstring> parsed;
    std::size_t start = 0;
    while (start <= serialized.size())
    {
        const std::size_t end = serialized.find(L'\n', start);
        std::wstring line(serialized.substr(start,
            end == std::wstring_view::npos ? serialized.size() - start : end - start));
        if (!line.empty() && line.back() == L'\r') line.pop_back();
        parsed.push_back(std::move(line));
        if (end == std::wstring_view::npos) break;
        start = end + 1;
    }
    parsed.resize((std::min)(parsed.size(), count));
    while (parsed.size() < count) parsed.emplace_back();
    for (std::size_t index = 0; index < count; ++index)
        if (parsed[index].empty())
            parsed[index] = std::wstring(1, prefix) + std::to_wstring(index + 1);
    return parsed;
}

std::wstring SerializeHeatmapCategoryLabels(
    const std::vector<std::wstring>& labels)
{
    std::wstring serialized;
    for (std::size_t index = 0; index < labels.size(); ++index)
    {
        if (index != 0) serialized.push_back(L'\n');
        serialized += labels[index];
    }
    return serialized;
}

std::wstring FormatHeatmapCategoryLabelsForEditor(
    const std::vector<std::wstring>& labels)
{
    const std::wstring canonical = SerializeHeatmapCategoryLabels(labels);
    std::wstring editorText;
    editorText.reserve(canonical.size() + labels.size());
    for (const wchar_t value : canonical)
    {
        if (value == L'\n') editorText.push_back(L'\r');
        editorText.push_back(value);
    }
    return editorText;
}

HeatmapPresentationLayout BuildHeatmapPresentationLayout(
    const PlotArea& outerPlot, bool reserveCategoryLabels,
    bool reserveLegend, float maximumRowLabelWidth,
    float columnLabelHeight, float legendLabelHeight) noexcept
{
    HeatmapPresentationLayout result;
    if (!IsValidPlot(outerPlot)) return result;
    const float left = reserveCategoryLabels
        ? (std::max)(0.0f, maximumRowLabelWidth) + kCategoryGap : 0.0f;
    const float top = reserveCategoryLabels
        ? (std::max)(0.0f, columnLabelHeight) + kCategoryGap : 0.0f;
    const float bottom = reserveLegend
        ? kLegendGap + kLegendBarHeight + kLegendLabelGap +
            (std::max)(0.0f, legendLabelHeight)
        : 0.0f;
    result.cellPlot = {outerPlot.x + left, outerPlot.y + top,
        outerPlot.width - left, outerPlot.height - top - bottom};
    if (!IsValidPlot(result.cellPlot)) return result;
    if (reserveLegend)
    {
        result.legendBar = {result.cellPlot.x,
            result.cellPlot.y + result.cellPlot.height + kLegendGap,
            result.cellPlot.width, kLegendBarHeight};
        if (!IsValidPlot(result.legendBar) ||
            result.legendBar.y + result.legendBar.height + kLegendLabelGap +
                (std::max)(0.0f, legendLabelHeight) >
                outerPlot.y + outerPlot.height + 1.0e-4f)
            return {};
    }
    result.valid = true;
    return result;
}

bool CanFitHeatmapCellLabel(const PlotArea& cellBounds,
    float textWidth, float textHeight, float padding) noexcept
{
    if (!IsValidPlot(cellBounds) || !std::isfinite(textWidth) ||
        !std::isfinite(textHeight) || !std::isfinite(padding) ||
        textWidth <= 0.0f || textHeight <= 0.0f)
        return false;
    const float inset = (std::max)(0.0f, padding);
    return textWidth + inset * 2.0f <= cellBounds.width &&
        textHeight + inset * 2.0f <= cellBounds.height;
}

std::optional<float> FitHeatmapCellLabelFontSize(
    const PlotArea& cellBounds, float measuredWidth, float measuredHeight,
    float requestedFontSize, float minimumFontSize, float padding) noexcept
{
    if (!IsValidPlot(cellBounds) || !std::isfinite(measuredWidth) ||
        !std::isfinite(measuredHeight) || !std::isfinite(requestedFontSize) ||
        !std::isfinite(minimumFontSize) || !std::isfinite(padding) ||
        measuredWidth <= 0.0f || measuredHeight <= 0.0f ||
        requestedFontSize <= 0.0f || minimumFontSize <= 0.0f)
        return std::nullopt;
    if (CanFitHeatmapCellLabel(
        cellBounds, measuredWidth, measuredHeight, padding))
        return requestedFontSize;
    const float inset = (std::max)(0.0f, padding);
    const float availableWidth = cellBounds.width - inset * 2.0f;
    const float availableHeight = cellBounds.height - inset * 2.0f;
    if (availableWidth <= 0.0f || availableHeight <= 0.0f)
        return std::nullopt;
    const float scale = (std::min)(availableWidth / measuredWidth,
        availableHeight / measuredHeight);
    if (!std::isfinite(scale) || scale <= 0.0f) return std::nullopt;
    const float fitted = (std::min)(requestedFontSize,
        requestedFontSize * scale * 0.98f);
    return fitted >= minimumFontSize ? std::optional<float>(fitted) : std::nullopt;
}

bool CanDrawHeatmapCategoryLabels(
    const HeatmapPresentationLayout& layout, std::size_t rows,
    std::size_t columns, float maximumColumnLabelWidth,
    float rowLabelHeight, float padding) noexcept
{
    if (!layout.valid || rows == 0 || columns == 0 ||
        !std::isfinite(maximumColumnLabelWidth) ||
        !std::isfinite(rowLabelHeight) || !std::isfinite(padding))
        return false;
    const float cellWidth = layout.cellPlot.width / static_cast<float>(columns);
    const float cellHeight = layout.cellPlot.height / static_cast<float>(rows);
    const float inset = (std::max)(0.0f, padding);
    return maximumColumnLabelWidth + inset * 2.0f <= cellWidth &&
        rowLabelHeight + inset * 2.0f <= cellHeight;
}

TextPoint GetHeatmapRowLabelAnchor(const HeatmapPresentationLayout& layout,
    std::size_t row, std::size_t rows, float gap) noexcept
{
    if (!layout.valid || rows == 0 || row >= rows || !std::isfinite(gap))
        return {};
    return {layout.cellPlot.x - (std::max)(0.0f, gap),
        layout.cellPlot.y + (static_cast<float>(row) + 0.5f) *
            layout.cellPlot.height / static_cast<float>(rows)};
}

TextPoint GetHeatmapColumnLabelAnchor(
    const HeatmapPresentationLayout& layout, std::size_t column,
    std::size_t columns, float gap) noexcept
{
    if (!layout.valid || columns == 0 || column >= columns ||
        !std::isfinite(gap))
        return {};
    return {layout.cellPlot.x + (static_cast<float>(column) + 0.5f) *
            layout.cellPlot.width / static_cast<float>(columns),
        layout.cellPlot.y - (std::max)(0.0f, gap)};
}

HeatmapLegend BuildHeatmapLegend(const MatrixData& matrix,
    const PlotArea& legendBar, const Color& lowColor,
    const Color& highColor, std::size_t segmentCount)
{
    HeatmapLegend result;
    result.range = CalculateHeatmapRange(matrix);
    if (!result.range.valid || !IsValidPlot(legendBar) || segmentCount < 2)
        return result;
    result.minimumLabel = FormatHeatmapValue(result.range.minimum);
    result.maximumLabel = FormatHeatmapValue(result.range.maximum);
    if (result.minimumLabel.empty() || result.maximumLabel.empty()) return result;
    result.segments.reserve(segmentCount);
    for (std::size_t index = 0; index < segmentCount; ++index)
    {
        const float left = legendBar.x + legendBar.width *
            static_cast<float>(index) / static_cast<float>(segmentCount);
        const float right = legendBar.x + legendBar.width *
            static_cast<float>(index + 1) / static_cast<float>(segmentCount);
        const double normalized = static_cast<double>(index) /
            static_cast<double>(segmentCount - 1);
        result.segments.push_back({
            {left, legendBar.y, right - left, legendBar.height},
            InterpolateHeatmapColor(lowColor, highColor, normalized)});
    }
    result.valid = true;
    return result;
}

HeatmapRevealState BuildHeatmapRevealState(
    const std::vector<HeatmapCell>& drawableCells, float progress,
    HeatmapRevealPattern pattern, HeatmapRevealTiming timing,
    HeatmapLabelTiming labelTiming)
{
    HeatmapRevealState result;
    const std::size_t drawableCellCount = drawableCells.size();
    result.cellAlpha.assign(drawableCellCount, 0.0f);
    result.labelAlpha.assign(drawableCellCount, 0.0f);
    if (drawableCellCount == 0) return result;
    const float clamped = (std::clamp)(
        std::isfinite(progress) ? progress : 0.0f, 0.0f, 1.0f);
    const auto setAlpha = [&](std::size_t index, float alpha)
    {
        result.cellAlpha[index] = alpha;
        result.labelAlpha[index] = labelTiming == HeatmapLabelTiming::WithCells
            ? alpha : (clamped >= 1.0f ? 1.0f : 0.0f);
    };
    if (pattern == HeatmapRevealPattern::Cell &&
        timing == HeatmapRevealTiming::Together)
    {
        for (std::size_t index = 0; index < drawableCellCount; ++index)
            setAlpha(index, clamped);
        return result;
    }

    std::vector<std::vector<std::size_t>> groups;
    if (pattern == HeatmapRevealPattern::Cell)
    {
        groups.reserve(drawableCellCount);
        for (std::size_t index = 0; index < drawableCellCount; ++index)
            groups.push_back({index});
    }
    else
    {
        std::size_t maximumGroup = 0;
        for (const HeatmapCell& cell : drawableCells)
            maximumGroup = (std::max)(maximumGroup,
                pattern == HeatmapRevealPattern::Row ? cell.row : cell.column);
        std::vector<std::vector<std::size_t>> indexed(maximumGroup + 1);
        for (std::size_t index = 0; index < drawableCellCount; ++index)
        {
            const HeatmapCell& cell = drawableCells[index];
            indexed[pattern == HeatmapRevealPattern::Row ?
                cell.row : cell.column].push_back(index);
        }
        // Entirely non-finite rows/columns are absent rather than consuming an
        // empty animation stage.
        for (auto& group : indexed)
            if (!group.empty()) groups.push_back(std::move(group));
    }
    if (groups.empty()) return result;
    const float groupPosition = clamped * static_cast<float>(groups.size());
    for (std::size_t groupIndex = 0; groupIndex < groups.size(); ++groupIndex)
    {
        const float groupProgress = (std::clamp)(
            groupPosition - static_cast<float>(groupIndex), 0.0f, 1.0f);
        const auto& group = groups[groupIndex];
        if (timing == HeatmapRevealTiming::Together)
        {
            for (const std::size_t index : group) setAlpha(index, groupProgress);
        }
        else
        {
            const float memberPosition = groupProgress * static_cast<float>(group.size());
            for (std::size_t member = 0; member < group.size(); ++member)
                setAlpha(group[member], (std::clamp)(memberPosition -
                    static_cast<float>(member), 0.0f, 1.0f));
        }
    }
    return result;
}
