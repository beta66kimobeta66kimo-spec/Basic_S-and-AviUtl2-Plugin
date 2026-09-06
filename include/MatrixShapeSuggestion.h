#pragma once

#include <cstddef>
#include <compare>
#include <vector>

struct MatrixShapeSuggestion
{
    std::size_t rows = 0;
    std::size_t columns = 0;

    auto operator<=>(const MatrixShapeSuggestion&) const = default;
};

struct MatrixShapeEvaluation
{
    std::size_t sourceValues = 0;
    std::size_t rows = 0;
    std::size_t columns = 0;
    std::size_t capacity = 0;
    bool overflow = false;
    bool valid = false;
};

[[nodiscard]] std::vector<MatrixShapeSuggestion>
BuildMatrixShapeSuggestions(std::size_t valueCount);

[[nodiscard]] MatrixShapeEvaluation EvaluateMatrixShape(
    std::size_t valueCount, std::size_t rows, std::size_t columns) noexcept;

// UI-only selection helper. It updates proposed dimensions and deliberately
// performs no Matrix construction or Workflow commit.
[[nodiscard]] bool ApplyMatrixShapeSuggestion(
    const std::vector<MatrixShapeSuggestion>& suggestions,
    std::size_t index, std::size_t& rows, std::size_t& columns) noexcept;

// UI-only convenience actions. Both update proposed dimensions only and
// deliberately perform no Matrix construction or Workflow commit.
[[nodiscard]] bool OptimizeMatrixDimensions(
    const std::vector<MatrixShapeSuggestion>& suggestions,
    std::size_t& rows, std::size_t& columns) noexcept;
[[nodiscard]] bool SwapMatrixDimensions(
    std::size_t& rows, std::size_t& columns) noexcept;
