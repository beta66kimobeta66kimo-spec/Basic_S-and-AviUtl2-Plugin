#include "MatrixShapeSuggestion.h"

#include <algorithm>
#include <limits>

namespace
{
std::size_t Difference(const MatrixShapeSuggestion& shape) noexcept
{
    return shape.rows > shape.columns
        ? shape.rows - shape.columns : shape.columns - shape.rows;
}
}

std::vector<MatrixShapeSuggestion> BuildMatrixShapeSuggestions(
    std::size_t valueCount)
{
    std::vector<MatrixShapeSuggestion> result;
    if (valueCount == 0) return result;
    for (std::size_t divisor = 1; divisor <= valueCount / divisor; ++divisor)
    {
        if (valueCount % divisor != 0) continue;
        const std::size_t quotient = valueCount / divisor;
        result.push_back({divisor, quotient});
        if (divisor != quotient) result.push_back({quotient, divisor});
    }
    std::sort(result.begin(), result.end(),
        [](const MatrixShapeSuggestion& left,
            const MatrixShapeSuggestion& right) noexcept
        {
            const std::size_t leftDifference = Difference(left);
            const std::size_t rightDifference = Difference(right);
            if (leftDifference != rightDifference)
                return leftDifference < rightDifference;
            if (left.rows != right.rows) return left.rows < right.rows;
            return left.columns < right.columns;
        });
    return result;
}

MatrixShapeEvaluation EvaluateMatrixShape(std::size_t valueCount,
    std::size_t rows, std::size_t columns) noexcept
{
    MatrixShapeEvaluation result{valueCount, rows, columns};
    if (rows == 0 || columns == 0) return result;
    if (rows > (std::numeric_limits<std::size_t>::max)() / columns)
    {
        result.overflow = true;
        return result;
    }
    result.capacity = rows * columns;
    result.valid = result.capacity == valueCount;
    return result;
}

bool ApplyMatrixShapeSuggestion(
    const std::vector<MatrixShapeSuggestion>& suggestions,
    std::size_t index, std::size_t& rows, std::size_t& columns) noexcept
{
    if (index >= suggestions.size()) return false;
    rows = suggestions[index].rows;
    columns = suggestions[index].columns;
    return true;
}

bool OptimizeMatrixDimensions(
    const std::vector<MatrixShapeSuggestion>& suggestions,
    std::size_t& rows, std::size_t& columns) noexcept
{
    if (suggestions.empty()) return false;
    const auto preferred = std::find_if(suggestions.begin(), suggestions.end(),
        [](const MatrixShapeSuggestion& shape) noexcept
        {
            return shape.rows <= shape.columns;
        });
    if (preferred == suggestions.end()) return false;
    rows = preferred->rows;
    columns = preferred->columns;
    return true;
}

bool SwapMatrixDimensions(std::size_t& rows, std::size_t& columns) noexcept
{
    if (rows == 0 || columns == 0) return false;
    std::swap(rows, columns);
    return true;
}
