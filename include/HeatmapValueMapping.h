#pragma once

#include <optional>

#include "Color.h"
#include "MatrixData.h"

struct HeatmapRange
{
    double minimum = 0.0;
    double maximum = 0.0;
    bool valid = false;
    bool hasSpan = false;
};

// Non-finite matrix entries are ignored. A structurally valid matrix with no
// finite values has an invalid range and therefore produces no drawable cells.
[[nodiscard]] HeatmapRange CalculateHeatmapRange(
    const MatrixData& matrix) noexcept;

// Equal finite ranges map deterministically to the gradient midpoint.
[[nodiscard]] std::optional<double> NormalizeHeatmapValue(
    const HeatmapRange& range, double value) noexcept;

// Interpolates the project's existing normalized RGBA Color channels.
[[nodiscard]] Color InterpolateHeatmapColor(
    const Color& low, const Color& high, double normalizedValue) noexcept;
