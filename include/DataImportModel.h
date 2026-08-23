#pragma once

#include "DelimitedTextParser.h"
#include "XDataStorage.h"
#include "XYDataModel.h"

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace DataImport
{
enum class HeaderMode
{
    NoHeader,
    FirstRowHeader
};

struct ImportColumnSelection
{
    std::optional<std::size_t> xColumn;
    std::size_t yColumn = 0;
    HeaderMode headerMode = HeaderMode::NoHeader;
};

struct ImportNumericRow
{
    std::optional<double> x;
    double y = 0.0;
    std::size_t sourceRow = 0; // Human-readable, 1-based logical row.
};

struct ImportDataset
{
    HeaderMode headerMode = HeaderMode::NoHeader;
    XData::Mode xMode = XData::Mode::Ordinal;
    std::optional<std::size_t> selectedXColumn;
    std::size_t selectedYColumn = 0;
    std::vector<std::string> columnNames;
    std::vector<ImportNumericRow> rows;
    std::vector<double> xValues;
    std::vector<double> yValues;
    std::vector<std::size_t> sourceRows;
    DataModel::DataSeries dataSeries;
};

enum class ImportErrorCode
{
    None,
    InvalidColumnIndex,
    MissingSelectedColumn,
    EmptyNumericField,
    InvalidNumber,
    NonFiniteNumber,
    NoDataRows,
    TooManyRows,
    InvalidDataSeries
};

struct ImportError
{
    ImportErrorCode code = ImportErrorCode::None;
    std::size_t row = 0;
    std::size_t column = 0;
    std::string fieldText;
};

struct ImportResult
{
    ImportDataset dataset;
    ImportError error;

    [[nodiscard]] bool Succeeded() const noexcept
    {
        return error.code == ImportErrorCode::None;
    }
};

// Conservative suggestion only. The caller still chooses HeaderMode.
[[nodiscard]] bool LooksLikeHeader(
    const ParsedTable& table,
    const ImportColumnSelection& selection) noexcept;

[[nodiscard]] ImportResult BuildNumericImportDataset(
    const ParsedTable& table,
    const ImportColumnSelection& selection,
    std::size_t destinationCapacity = XData::kCapacity);
}
