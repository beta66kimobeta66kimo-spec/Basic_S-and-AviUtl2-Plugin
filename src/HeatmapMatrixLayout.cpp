#include "HeatmapMatrixLayout.h"

#include <cmath>
#include <limits>

namespace
{
HeatmapMatrixMaterialization Materialize(
    const std::vector<double>& sourceValues, std::size_t rows,
    std::size_t columns, double defaultValue, std::size_t maxCapacity)
{
    HeatmapMatrixMaterialization result;
    result.sourceValueCount = sourceValues.size();
    result.rows = rows;
    result.columns = columns;
    if (sourceValues.empty() || rows == 0 || columns == 0 ||
        rows > maxCapacity || columns > maxCapacity ||
        rows > (std::numeric_limits<std::size_t>::max)() / columns ||
        !std::isfinite(defaultValue))
        return result;
    result.capacity = rows * columns;
    if (result.capacity > maxCapacity || sourceValues.size() > result.capacity)
        return result;
    std::vector<double> values = sourceValues;
    result.paddingCount = result.capacity - values.size();
    values.resize(result.capacity, defaultValue);
    result.matrix = MatrixData(rows, columns, std::move(values));
    result.valid = result.matrix.IsValid();
    return result;
}
}

HeatmapMatrixMaterialization MaterializeHeatmapMatrixByColumns(
    const std::vector<double>& sourceValues, std::size_t columns,
    double defaultValue, std::size_t maxCapacity)
{
    if (sourceValues.empty() || columns == 0) return {};
    const std::size_t rows = sourceValues.size() / columns +
        (sourceValues.size() % columns != 0 ? 1 : 0);
    return Materialize(sourceValues, rows, columns, defaultValue, maxCapacity);
}

HeatmapMatrixMaterialization MaterializeHeatmapMatrixManual(
    const std::vector<double>& sourceValues, std::size_t rows,
    std::size_t columns, double defaultValue, std::size_t maxCapacity)
{
    return Materialize(sourceValues, rows, columns, defaultValue, maxCapacity);
}
