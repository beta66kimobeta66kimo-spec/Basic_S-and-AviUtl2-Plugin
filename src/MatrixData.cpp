#include "MatrixData.h"

#include <limits>
#include <utility>

MatrixData::MatrixData(std::size_t rows, std::size_t columns,
    std::vector<double> values)
    : rows_(rows), columns_(columns), values_(std::move(values))
{
}

bool MatrixData::IsValid() const noexcept
{
    if (rows_ == 0 || columns_ == 0 ||
        rows_ > (std::numeric_limits<std::size_t>::max)() / columns_)
    {
        return false;
    }
    return values_.size() == rows_ * columns_;
}

std::size_t MatrixData::Rows() const noexcept
{
    return rows_;
}

std::size_t MatrixData::Columns() const noexcept
{
    return columns_;
}

std::size_t MatrixData::ValueCount() const noexcept
{
    return values_.size();
}

std::optional<double> MatrixData::ValueAt(
    std::size_t row, std::size_t column) const noexcept
{
    if (!IsValid() || row >= rows_ || column >= columns_)
    {
        return std::nullopt;
    }
    return values_[row * columns_ + column];
}

const std::vector<double>& MatrixData::Values() const noexcept
{
    return values_;
}
