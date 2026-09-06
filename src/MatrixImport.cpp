#include "MatrixImport.h"

#include <cerrno>
#include <cmath>
#include <cstdlib>
#include <limits>

MatrixImportResult BuildMatrixImport(const DataImport::ParsedTable& table,
    std::optional<std::pair<std::size_t, std::size_t>> shape) noexcept
{
    if (table.rows.empty()) return {{}, MatrixImportError::Empty};
    const std::size_t columns = table.rows.front().size();
    if (columns == 0) return {{}, MatrixImportError::Empty};
    for (const auto& row : table.rows)
        if (row.size() != columns) return {{}, MatrixImportError::Ragged};
    std::vector<double> values;
    values.reserve(table.rows.size() * columns);
    for (const auto& row : table.rows)
        for (const auto& field : row)
        {
            if (field.empty()) return {{}, MatrixImportError::InvalidNumber};
            char* end = nullptr;
            errno = 0;
            const double value = std::strtod(field.c_str(), &end);
            if (end != field.c_str() + field.size() || errno == ERANGE)
                return {{}, MatrixImportError::InvalidNumber};
            if (!std::isfinite(value)) return {{}, MatrixImportError::NonFinite};
            values.push_back(value);
        }
    std::size_t rows = table.rows.size();
    std::size_t outputColumns = columns;
    if (rows == 1 || columns == 1)
    {
        if (!shape) return {{}, MatrixImportError::ShapeRequired};
        rows = shape->first;
        outputColumns = shape->second;
        if (rows == 0 || outputColumns == 0 ||
            rows > (std::numeric_limits<std::size_t>::max)() / outputColumns ||
            rows * outputColumns != values.size())
            return {{}, MatrixImportError::InvalidShape};
    }
    MatrixData matrix(rows, outputColumns, std::move(values));
    return matrix.IsValid() ? MatrixImportResult{std::move(matrix), MatrixImportError::None}
        : MatrixImportResult{{}, MatrixImportError::InvalidShape};
}
