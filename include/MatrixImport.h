#pragma once

#include "DelimitedTextParser.h"
#include "MatrixData.h"

#include <optional>

enum class MatrixImportError
{
    None,
    Empty,
    Ragged,
    InvalidNumber,
    NonFinite,
    ShapeRequired,
    InvalidShape
};

struct MatrixImportResult
{
    MatrixData matrix;
    MatrixImportError error = MatrixImportError::None;
    [[nodiscard]] bool Succeeded() const noexcept
    { return error == MatrixImportError::None && matrix.IsValid(); }
};

[[nodiscard]] MatrixImportResult BuildMatrixImport(
    const DataImport::ParsedTable& table,
    std::optional<std::pair<std::size_t, std::size_t>> oneDimensionalShape =
        std::nullopt) noexcept;
