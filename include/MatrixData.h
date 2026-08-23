#pragma once

#include <cstddef>
#include <optional>
#include <vector>

// Renderer-, UI-, Host-, and storage-independent row-major numeric matrix.
// Labels and numeric axis metadata may be layered on later without changing
// the validity or indexing contract of this core value container.
class MatrixData
{
public:
    MatrixData() = default;
    MatrixData(std::size_t rows, std::size_t columns,
        std::vector<double> values);

    [[nodiscard]] bool IsValid() const noexcept;
    [[nodiscard]] std::size_t Rows() const noexcept;
    [[nodiscard]] std::size_t Columns() const noexcept;
    [[nodiscard]] std::size_t ValueCount() const noexcept;
    [[nodiscard]] std::optional<double> ValueAt(
        std::size_t row, std::size_t column) const noexcept;
    [[nodiscard]] const std::vector<double>& Values() const noexcept;

private:
    std::size_t rows_ = 0;
    std::size_t columns_ = 0;
    std::vector<double> values_;
};
