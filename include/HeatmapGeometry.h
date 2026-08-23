#pragma once

#include <cstddef>
#include <vector>

#include "Color.h"
#include "MatrixData.h"
#include "PlotArea.h"

struct HeatmapCell
{
    std::size_t row = 0;
    std::size_t column = 0;
    double value = 0.0;
    double normalizedValue = 0.0;
    PlotArea bounds;
    Color color = Colors::Black;
};

// Row zero is placed at the top of the plot area. With zero spacing the cells
// exactly tile the complete plot rectangle. Non-finite values are omitted.
[[nodiscard]] std::vector<HeatmapCell> BuildHeatmapCells(
    const MatrixData& matrix, const PlotArea& plotArea,
    const Color& lowColor, const Color& highColor,
    double spacing = 0.0);
