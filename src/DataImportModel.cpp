#include "DataImportModel.h"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <system_error>

namespace DataImport
{
namespace
{
enum class NumericStatus
{
    Valid,
    Empty,
    Invalid,
    NonFinite
};

std::string_view TrimAsciiWhitespace(std::string_view text) noexcept
{
    const auto whitespace = [](char character) {
        return character == ' ' || character == '\t' || character == '\r' ||
            character == '\n' || character == '\f' || character == '\v';
    };
    while (!text.empty() && whitespace(text.front())) text.remove_prefix(1);
    while (!text.empty() && whitespace(text.back())) text.remove_suffix(1);
    return text;
}

NumericStatus ParseStrictDouble(std::string_view field, double& value) noexcept
{
    field = TrimAsciiWhitespace(field);
    if (field.empty()) return NumericStatus::Empty;
    const char* begin = field.data();
    const char* end = begin + field.size();
    const auto parsed = std::from_chars(begin, end, value, std::chars_format::general);
    if (parsed.ec == std::errc::result_out_of_range) return NumericStatus::NonFinite;
    if (parsed.ec != std::errc{} || parsed.ptr != end) return NumericStatus::Invalid;
    return std::isfinite(value) ? NumericStatus::Valid : NumericStatus::NonFinite;
}

bool IsBlankLogicalRow(const std::vector<std::string>& row) noexcept
{
    return std::all_of(row.begin(), row.end(), [](const std::string& field) {
        return TrimAsciiWhitespace(field).empty();
    });
}

std::string SafeDiagnosticText(std::string_view text)
{
    constexpr std::size_t maximum = 256;
    return std::string(text.substr(0, (std::min)(text.size(), maximum)));
}

ImportResult Failure(ImportErrorCode code, std::size_t row,
    std::size_t column, std::string_view field = {})
{
    ImportResult result;
    result.error = {code, row, column, SafeDiagnosticText(field)};
    return result;
}

std::vector<std::size_t> SelectedColumns(const ImportColumnSelection& selection)
{
    std::vector<std::size_t> result{selection.yColumn};
    if (selection.xColumn && *selection.xColumn != selection.yColumn)
        result.push_back(*selection.xColumn);
    return result;
}

std::string FallbackColumnName(std::size_t index)
{
    return "Column " + std::to_string(index + 1);
}
}

bool LooksLikeHeader(const ParsedTable& table,
    const ImportColumnSelection& selection) noexcept
{
    if (table.rows.size() < 3 || selection.yColumn >= table.columnCount ||
        (selection.xColumn && *selection.xColumn >= table.columnCount)) return false;
    const auto columns = SelectedColumns(selection);
    const auto& first = table.rows.front();
    for (const std::size_t column : columns)
    {
        if (column >= first.size() || TrimAsciiWhitespace(first[column]).empty()) return false;
        double ignored = 0.0;
        if (ParseStrictDouble(first[column], ignored) == NumericStatus::Valid) return false;
    }

    std::size_t examined = 0;
    std::size_t numeric = 0;
    for (std::size_t rowIndex = 1; rowIndex < table.rows.size() && examined < 8; ++rowIndex)
    {
        const auto& row = table.rows[rowIndex];
        if (IsBlankLogicalRow(row)) continue;
        ++examined;
        bool allNumeric = true;
        for (const std::size_t column : columns)
        {
            double value = 0.0;
            if (column >= row.size() || ParseStrictDouble(row[column], value) != NumericStatus::Valid)
            {
                allNumeric = false;
                break;
            }
        }
        if (allNumeric) ++numeric;
    }
    return examined >= 2 && numeric * 4 >= examined * 3;
}

ImportResult BuildNumericImportDataset(const ParsedTable& table,
    const ImportColumnSelection& selection, std::size_t destinationCapacity)
{
    if (selection.yColumn >= table.columnCount ||
        (selection.xColumn && *selection.xColumn >= table.columnCount))
        return Failure(ImportErrorCode::InvalidColumnIndex, 0,
            (selection.xColumn && *selection.xColumn >= table.columnCount
                ? *selection.xColumn : selection.yColumn) + 1);

    ImportResult result;
    ImportDataset& dataset = result.dataset;
    dataset.headerMode = selection.headerMode;
    dataset.xMode = selection.xColumn ? XData::Mode::Explicit : XData::Mode::Ordinal;
    dataset.selectedXColumn = selection.xColumn;
    dataset.selectedYColumn = selection.yColumn;
    dataset.columnNames.reserve(table.columnCount);
    for (std::size_t column = 0; column < table.columnCount; ++column)
    {
        if (selection.headerMode == HeaderMode::FirstRowHeader && !table.rows.empty() &&
            column < table.rows.front().size())
            dataset.columnNames.push_back(table.rows.front()[column]);
        else
            dataset.columnNames.push_back(FallbackColumnName(column));
    }

    const std::size_t firstDataRow = selection.headerMode == HeaderMode::FirstRowHeader ? 1 : 0;
    for (std::size_t rowIndex = firstDataRow; rowIndex < table.rows.size(); ++rowIndex)
    {
        const auto& row = table.rows[rowIndex];
        if (IsBlankLogicalRow(row)) continue;
        const std::size_t sourceRow = rowIndex + 1;
        for (const std::size_t column : SelectedColumns(selection))
            if (column >= row.size())
                return Failure(ImportErrorCode::MissingSelectedColumn,
                    sourceRow, column + 1);

        const auto parseField = [&](std::size_t column, double& value) -> ImportResult {
            const NumericStatus status = ParseStrictDouble(row[column], value);
            if (status == NumericStatus::Valid) return {};
            const ImportErrorCode code = status == NumericStatus::Empty
                ? ImportErrorCode::EmptyNumericField
                : status == NumericStatus::NonFinite
                    ? ImportErrorCode::NonFiniteNumber
                    : ImportErrorCode::InvalidNumber;
            return Failure(code, sourceRow, column + 1, row[column]);
        };

        double y = 0.0;
        ImportResult parsed = parseField(selection.yColumn, y);
        if (!parsed.Succeeded()) return parsed;
        std::optional<double> x;
        if (selection.xColumn)
        {
            double value = 0.0;
            if (*selection.xColumn == selection.yColumn) value = y;
            else
            {
                parsed = parseField(*selection.xColumn, value);
                if (!parsed.Succeeded()) return parsed;
            }
            x = value;
        }
        if (dataset.rows.size() >= destinationCapacity)
            return Failure(ImportErrorCode::TooManyRows, sourceRow, 0);
        dataset.rows.push_back({x, y, sourceRow});
        dataset.yValues.push_back(y);
        if (x) dataset.xValues.push_back(*x);
        dataset.sourceRows.push_back(sourceRow);
    }

    if (dataset.rows.empty()) return Failure(ImportErrorCode::NoDataRows, 0, 0);
    const auto series = selection.xColumn
        ? DataModel::BuildXYDataSeries(dataset.xValues, dataset.yValues)
        : DataModel::BuildOrdinalDataSeries(dataset.yValues);
    if (!series) return Failure(ImportErrorCode::InvalidDataSeries, 0, 0);
    dataset.dataSeries = *series;
    return result;
}
}
