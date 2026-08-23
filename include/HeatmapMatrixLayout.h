#pragma once

#include <cstddef>
#include <vector>

#include "MatrixData.h"

struct HeatmapMatrixMaterialization
{
    bool valid = false;
    std::size_t sourceValueCount = 0;
    std::size_t rows = 0;
    std::size_t columns = 0;
    std::size_t capacity = 0;
    std::size_t paddingCount = 0;
    MatrixData matrix;
};

// Imported Dynamic Data remains immutable. Columns is the layout anchor and
// rows is the smallest value whose capacity can contain every source value.
// Empty input and capacities above maxCapacity fail without manufacturing a
// pathological matrix.
[[nodiscard]] HeatmapMatrixMaterialization MaterializeHeatmapMatrixByColumns(
    const std::vector<double>& sourceValues, std::size_t columns,
    double defaultValue, std::size_t maxCapacity = 100);

// Manual materialization is kept as a pure contract for Host-side safety and
// tests. It pads a sufficient matrix and rejects insufficient capacity.
[[nodiscard]] HeatmapMatrixMaterialization MaterializeHeatmapMatrixManual(
    const std::vector<double>& sourceValues, std::size_t rows,
    std::size_t columns, double defaultValue,
    std::size_t maxCapacity = 100);
