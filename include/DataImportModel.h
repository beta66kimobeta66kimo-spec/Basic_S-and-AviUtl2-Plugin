#pragma once

#include "DelimitedTextParser.h"
#include "XDataStorage.h"
#include "XYDataModel.h"
#include "TypedDataset.h"

#include <cstddef>
#include <optional>
#include <string>
#include <vector>
#include <functional>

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
    InvalidDataSeries,
    Cancelled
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

struct TypedImportResult
{
    DataModel::TypedDataset dataset;
    ImportError error;
    std::vector<std::size_t> missingValueCounts;
    std::vector<DataModel::DatasetValueType> inferredTypes;
    [[nodiscard]] bool Succeeded() const noexcept
    { return error.code == ImportErrorCode::None; }
};

enum class ImportColumnType
{
    Auto,
    Numeric,
    Categorical,
    Textual,
    Int64,
    Boolean
};

struct ImportProfile
{
    double inferenceMs=0, categoryMs=0, cellsAndStorageMs=0, validationMs=0;
};
struct TypedImportOptions
{
    HeaderMode headerMode = HeaderMode::NoHeader;
    std::optional<std::size_t> xColumn;
    std::optional<std::size_t> yColumn;
    std::vector<ImportColumnType> columnTypes;
    ImportProfile* profile=nullptr; // Optional local diagnostics; never persisted.
    std::function<bool()> cancelled;
    std::function<void(std::size_t,std::size_t)> progress;
};

// Conservative suggestion only. The caller still chooses HeaderMode.
[[nodiscard]] bool LooksLikeHeader(
    const ParsedTable& table,
    const ImportColumnSelection& selection) noexcept;

// Mixed-type counterpart used by complete Dataset import. A header is
// suggested when at least one physical column has a nonnumeric first token
// followed predominantly by finite numeric observations.
[[nodiscard]] bool LooksLikeTypedHeader(const ParsedTable& table) noexcept;

[[nodiscard]] ImportResult BuildNumericImportDataset(
    const ParsedTable& table,
    const ImportColumnSelection& selection,
    std::size_t destinationCapacity = XData::kCapacity);

// Lossless rectangular numeric import for Workflow Dataset resources. Every
// physical column is retained; the selected X/Y columns supply semantic roles
// and the remaining numeric columns remain value candidates.
[[nodiscard]] TypedImportResult BuildNumericTypedDataset(
    const ParsedTable& table, const ImportColumnSelection& selection,
    std::size_t destinationCapacity = 1'000'000u);

// Canonical mixed-type delimited import. Empty, NA and NULL (after trimming,
// ASCII case-insensitive) are missing values. Type inference is deterministic
// across the complete input: integral tokens use Int64, explicit true/false
// use Boolean, other finite numbers use Float64. Leading-zero and ISO-looking
// date/time tokens remain Text; small repeated label domains may be Category.
// Column names never force type. Explicit overrides reject incompatible data.
[[nodiscard]] TypedImportResult BuildTypedDataset(
    const ParsedTable& table, const TypedImportOptions& options,
    std::size_t destinationCapacity = 1'000'000u);

enum class DatasetReplacementCompatibility
{
    Compatible,
    InvalidDataset,
    ColumnCountChanged,
    ColumnIdentityChanged,
    ColumnTypeChanged
};

// Conservative identity-preserving replacement policy for an already-bound
// Workflow Data resource. Display-name equality is deliberately insufficient.
[[nodiscard]] DatasetReplacementCompatibility
CheckDatasetReplacementCompatibility(const DataModel::TypedDataset& current,
    const DataModel::TypedDataset& replacement) noexcept;
}
