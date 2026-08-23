#include "HeatmapGeometry.h"

#include <algorithm>
#include <cmath>

#include "HeatmapValueMapping.h"

std::vector<HeatmapCell> BuildHeatmapCells(
    const MatrixData& matrix, const PlotArea& plotArea,
    const Color& lowColor, const Color& highColor, double spacing)
{
    std::vector<HeatmapCell> cells;
    if (!matrix.IsValid() || !std::isfinite(plotArea.x) ||
        !std::isfinite(plotArea.y) || !std::isfinite(plotArea.width) ||
        !std::isfinite(plotArea.height) || plotArea.width <= 0.0f ||
        plotArea.height <= 0.0f)
    {
        return cells;
    }

    const HeatmapRange range = CalculateHeatmapRange(matrix);
    if (!range.valid)
    {
        return cells;
    }

    const double cellWidth = static_cast<double>(plotArea.width) /
        static_cast<double>(matrix.Columns());
    const double cellHeight = static_cast<double>(plotArea.height) /
        static_cast<double>(matrix.Rows());
    if (!std::isfinite(cellWidth) || !std::isfinite(cellHeight) ||
        cellWidth <= 0.0 || cellHeight <= 0.0)
    {
        return cells;
    }

    // Keep even excessive user spacing drawable and strictly positive. The
    // 90% cap leaves a deterministic minimum cell body without inventing an
    // invalid or negative rectangle.
    const double maximumSpacing = (std::min)(cellWidth, cellHeight) * 0.9;
    const double safeSpacing = std::isfinite(spacing) ?
        (std::clamp)(spacing, 0.0, maximumSpacing) : 0.0;
    const double inset = safeSpacing * 0.5;

    cells.reserve(matrix.ValueCount());
    for (std::size_t row = 0; row < matrix.Rows(); ++row)
    {
        for (std::size_t column = 0; column < matrix.Columns(); ++column)
        {
            const std::optional<double> value = matrix.ValueAt(row, column);
            if (!value)
            {
                continue;
            }
            const std::optional<double> normalized =
                NormalizeHeatmapValue(range, *value);
            if (!normalized)
            {
                continue;
            }

            const double baseLeft = plotArea.x + column * cellWidth;
            const double baseTop = plotArea.y + row * cellHeight;
            const double baseRight = plotArea.x + (column + 1) * cellWidth;
            const double baseBottom = plotArea.y + (row + 1) * cellHeight;
            HeatmapCell cell;
            cell.row = row;
            cell.column = column;
            cell.value = *value;
            cell.normalizedValue = *normalized;
            cell.bounds = {
                static_cast<float>(baseLeft + inset),
                static_cast<float>(baseTop + inset),
                static_cast<float>(baseRight - baseLeft - safeSpacing),
                static_cast<float>(baseBottom - baseTop - safeSpacing)
            };
            if (cell.bounds.width <= 0.0f || cell.bounds.height <= 0.0f)
            {
                continue;
            }
            cell.color = InterpolateHeatmapColor(
                lowColor, highColor, *normalized);
            cells.push_back(cell);
        }
    }
    return cells;
}
