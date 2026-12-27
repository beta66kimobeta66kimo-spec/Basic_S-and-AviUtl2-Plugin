#include "DataImportModel.h"
#include "PackedImport.h"
#include <chrono>

#include <algorithm>
#include <charconv>
#include <cmath>
#include <set>
#include <unordered_map>
#include <unordered_set>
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

bool EqualsAsciiInsensitive(std::string_view left,
    std::string_view right) noexcept
{
    if (left.size() != right.size()) return false;
    for (std::size_t index = 0; index < left.size(); ++index)
    {
        const auto lower = [](char value) noexcept {
            return value >= 'A' && value <= 'Z'
                ? static_cast<char>(value - 'A' + 'a') : value;
        };
        if (lower(left[index]) != lower(right[index])) return false;
    }
    return true;
}

bool IsMissingToken(std::string_view value) noexcept
{
    value = TrimAsciiWhitespace(value);
    return value.empty() || EqualsAsciiInsensitive(value, "NA") ||
        EqualsAsciiInsensitive(value, "NULL");
}

bool HasIdentifierLeadingZero(std::string_view value) noexcept
{
    value = TrimAsciiWhitespace(value);
    if (value.size() < 2) return false;
    std::size_t index = value.front() == '+' || value.front() == '-' ? 1 : 0;
    if (index + 1 >= value.size() || value[index] != '0') return false;
    return value[index + 1] >= '0' && value[index + 1] <= '9';
}

template<class Table>
DataModel::DatasetValueType InferColumnType(const Table& table,
    std::size_t column, std::size_t firstRow,const TypedImportOptions& options)
{
    bool allNumeric=true,allInt64=true,allBoolean=true,leadingZero=false,exactInteger=false,dateLike=false,identifierLike=false;
    std::size_t present=0;
    for(std::size_t row=firstRow;row<table.rows.size();++row) {
        if(row%1024==0&&options.cancelled&&options.cancelled())return DataModel::DatasetValueType::Textual;
        if(table.ExplicitEmpty(row,column))return DataModel::DatasetValueType::Textual;
        if(column>=table.rows[row].size())continue;
        const auto field=TrimAsciiWhitespace(table.rows[row][column]);if(IsMissingToken(field))continue;
        ++present;leadingZero|=HasIdentifierLeadingZero(field);
        allBoolean=allBoolean && (EqualsAsciiInsensitive(field,"true") || EqualsAsciiInsensitive(field,"false"));
        std::int64_t integer=0;const auto parsed=std::from_chars(field.data(),field.data()+field.size(),integer);
        const bool integerToken=parsed.ptr==field.data()+field.size();
        allInt64=allInt64 && integerToken && parsed.ec==std::errc{};
        exactInteger|=integerToken && (parsed.ec==std::errc::result_out_of_range || integer>9007199254740992LL || integer<-9007199254740992LL);
        double value=0;const auto numeric=ParseStrictDouble(field,value);
        allNumeric=allNumeric && (numeric==NumericStatus::Valid || numeric==NumericStatus::NonFinite);
        if(numeric==NumericStatus::Invalid)identifierLike|=std::any_of(field.begin(),field.end(),[](char c){return c>='0' && c<='9';});
        // Preserve ISO-looking dates/timestamps as text until calendar/timezone import is specified.
        dateLike|=field.size()>=10 && field[4]=='-' && field[7]=='-';
    }
    if(leadingZero)return DataModel::DatasetValueType::Textual;
    if(present && allBoolean)return DataModel::DatasetValueType::Boolean;
    if(present && allInt64)return DataModel::DatasetValueType::Int64;
    if(exactInteger)return DataModel::DatasetValueType::Textual;
    if(present && allNumeric)return DataModel::DatasetValueType::Numeric;
    if(dateLike || identifierLike)return DataModel::DatasetValueType::Textual;
    std::unordered_set<std::string_view> unique;
    for(std::size_t row=firstRow;row<table.rows.size();++row)if(column<table.rows[row].size()) {
        const auto field=std::string_view(table.rows[row][column]);
        if(row%1024==0&&options.cancelled&&options.cancelled())return DataModel::DatasetValueType::Textual;
        if(!IsMissingToken(field))unique.insert(field);
        if(unique.size()>10000)return DataModel::DatasetValueType::Textual;
    }
    // Small repeated label domains only; names never force the physical type.
    if(present>1 && unique.size()<present && unique.size()<=(std::max)(std::size_t(16),present/2))return DataModel::DatasetValueType::Categorical;
    return DataModel::DatasetValueType::Textual;
}

std::string CategoryId(std::size_t ordinal)
{
    return "category." + std::to_string(ordinal + 1);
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

bool LooksLikeTypedHeader(const ParsedTable& table) noexcept
{
    if (table.rows.size() < 3 || table.columnCount == 0) return false;
    const auto& first = table.rows.front();
    for (std::size_t column = 0; column < table.columnCount; ++column)
    {
        if (column >= first.size() ||
            TrimAsciiWhitespace(first[column]).empty()) continue;
        double ignored = 0.0;
        if (ParseStrictDouble(first[column], ignored) == NumericStatus::Valid)
            continue;
        std::size_t present = 0, numeric = 0;
        for (std::size_t row = 1; row < table.rows.size(); ++row)
        {
            if (column >= table.rows[row].size() ||
                IsMissingToken(table.rows[row][column])) continue;
            ++present;
            if (ParseStrictDouble(table.rows[row][column], ignored) ==
                NumericStatus::Valid) ++numeric;
        }
        if (present >= 2 && numeric * 4 >= present * 3) return true;
    }
    return false;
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

TypedImportResult BuildNumericTypedDataset(const ParsedTable& table,
    const ImportColumnSelection& selection, std::size_t destinationCapacity)
{
    TypedImportResult result;
    if (table.columnCount == 0 || selection.yColumn >= table.columnCount ||
        (selection.xColumn && *selection.xColumn >= table.columnCount))
    {
        result.error = {ImportErrorCode::InvalidColumnIndex, 0, 0, {}};
        return result;
    }
    auto& dataset = result.dataset;
    dataset.sourceId = "delimited-import";
    dataset.origin = DataModel::DatasetOrigin::Raw;
    dataset.columns.reserve(table.columnCount);
    for (std::size_t column = 0; column < table.columnCount; ++column)
    {
        std::string name = selection.headerMode == HeaderMode::FirstRowHeader &&
                !table.rows.empty() && column < table.rows.front().size() &&
                !TrimAsciiWhitespace(table.rows.front()[column]).empty()
            ? std::string(table.rows.front()[column]) : FallbackColumnName(column);
        const auto role = selection.xColumn && *selection.xColumn == column
            ? DataModel::DatasetColumnRole::IndependentVariable
            : selection.yColumn == column
                ? DataModel::DatasetColumnRole::DependentVariable
                : DataModel::DatasetColumnRole::Value;
        dataset.columns.push_back({"column." + std::to_string(column + 1),
            std::move(name), role, DataModel::DatasetValueType::Numeric});
    }
    const std::size_t first = selection.headerMode == HeaderMode::FirstRowHeader
        ? 1 : 0;
    for (std::size_t rowIndex = first; rowIndex < table.rows.size(); ++rowIndex)
    {
        const auto& source = table.rows[rowIndex];
        if (IsBlankLogicalRow(source)) continue;
        if (dataset.rows.size() >= destinationCapacity)
        { result.error = {ImportErrorCode::TooManyRows, rowIndex + 1, 0, {}}; return result; }
        DataModel::DatasetRow row;
        row.stableId = static_cast<std::uint64_t>(dataset.rows.size() + 1);
        row.cells.reserve(table.columnCount);
        for (std::size_t column = 0; column < table.columnCount; ++column)
        {
            if (column >= source.size())
            { result.error = {ImportErrorCode::MissingSelectedColumn,
                rowIndex + 1, column + 1, {}}; return result; }
            double value = 0.0;
            const NumericStatus status = ParseStrictDouble(source[column], value);
            if (status != NumericStatus::Valid)
            {
                result.error = {status == NumericStatus::Empty
                        ? ImportErrorCode::EmptyNumericField
                        : status == NumericStatus::NonFinite
                            ? ImportErrorCode::NonFiniteNumber
                            : ImportErrorCode::InvalidNumber,
                    rowIndex + 1, column + 1,
                    SafeDiagnosticText(source[column])};
                return result;
            }
            row.cells.push_back(DataModel::DatasetCell::Finite(value));
        }
        dataset.rows.push_back(std::move(row));
    }
    if (dataset.rows.empty())
    { result.error = {ImportErrorCode::NoDataRows, 0, 0, {}}; return result; }
    dataset.originalObservationCount = dataset.rows.size();
    if (!dataset.IsValid()) result.error = {
        ImportErrorCode::InvalidDataSeries, 0, 0, {}};
    return result;
}

template<class Table>
static TypedImportResult BuildRows(const Table& table,
    const TypedImportOptions& options, std::size_t destinationCapacity)
{
    using Clock=std::chrono::steady_clock;
    auto checkpoint=Clock::now();
    const auto elapsed=[&]{const auto now=Clock::now();const auto ms=std::chrono::duration<double,std::milli>(now-checkpoint).count();checkpoint=now;return ms;};
    if(options.profile)*options.profile={};
    TypedImportResult result;
    if (table.columnCount == 0 ||
        (options.xColumn && *options.xColumn >= table.columnCount) ||
        (options.yColumn && *options.yColumn >= table.columnCount) ||
        (!options.columnTypes.empty() &&
            options.columnTypes.size() != table.columnCount))
    {
        result.error = {ImportErrorCode::InvalidColumnIndex, 0, 0, {}};
        return result;
    }
    const std::size_t first = options.headerMode == HeaderMode::FirstRowHeader
        ? 1 : 0;
    if (first >= table.rows.size())
    {
        result.error = {ImportErrorCode::NoDataRows, 0, 0, {}};
        return result;
    }

    result.inferredTypes.reserve(table.columnCount);
    result.missingValueCounts.assign(table.columnCount, 0);
    auto& dataset = result.dataset;
    dataset.sourceId = "delimited-import";
    dataset.origin = DataModel::DatasetOrigin::Raw;
    dataset.columns.reserve(table.columnCount);
    for (std::size_t column = 0; column < table.columnCount; ++column)
    {
        if(options.cancelled && options.cancelled()){result.error.code=ImportErrorCode::Cancelled;return result;}
        const auto inferred = InferColumnType(table, column, first,options);
        result.inferredTypes.push_back(inferred);
        const ImportColumnType requested = options.columnTypes.empty()
            ? ImportColumnType::Auto : options.columnTypes[column];
        const auto type = requested == ImportColumnType::Int64
            ? DataModel::DatasetValueType::Int64
            : requested == ImportColumnType::Boolean
            ? DataModel::DatasetValueType::Boolean
            : requested == ImportColumnType::Numeric
            ? DataModel::DatasetValueType::Numeric
            : requested == ImportColumnType::Categorical
                ? DataModel::DatasetValueType::Categorical
                : requested == ImportColumnType::Textual
                    ? DataModel::DatasetValueType::Textual : inferred;
        // Copy the complete UTF-8 field. Column identity remains the stable
        // ordinal ID below; duplicate display names are intentionally legal.
        std::string name = options.headerMode == HeaderMode::FirstRowHeader &&
                column < table.rows.front().size() &&
                !TrimAsciiWhitespace(table.rows.front()[column]).empty()
            ? std::string(table.rows.front()[column]) : FallbackColumnName(column);
        const auto role = options.xColumn && *options.xColumn == column
            ? DataModel::DatasetColumnRole::IndependentVariable
            : options.yColumn && *options.yColumn == column
                ? DataModel::DatasetColumnRole::DependentVariable
                : DataModel::DatasetColumnRole::Value;
        dataset.columns.push_back({"column." + std::to_string(column + 1),
            std::move(name), role, type});
    }

    if(options.profile)options.profile->inferenceMs=elapsed();
    // Build stable category domains before cells so missing values never
    // manufacture categories and row order remains the source order.
    std::vector<std::unordered_map<std::string, std::string>> categories(
        table.columnCount);
    for (std::size_t column = 0; column < table.columnCount; ++column)
    {
        if(options.cancelled && options.cancelled()){result.error.code=ImportErrorCode::Cancelled;return result;}
        if (dataset.columns[column].valueType !=
            DataModel::DatasetValueType::Categorical) continue;
        std::set<std::string> seen;
        for (std::size_t row = first; row < table.rows.size(); ++row)
        {
            if (column >= table.rows[row].size()) continue;
            const std::string value(table.rows[row][column]);
            if(row%1024==0&&options.cancelled&&options.cancelled()){result.dataset={};result.error.code=ImportErrorCode::Cancelled;return result;}
            if (IsMissingToken(value) || !seen.insert(value).second) continue;
            if(seen.size()>10000){result.dataset={};result.error={ImportErrorCode::InvalidDataSeries,row+1,column+1,"Category limit 10000. Use text."};return result;}
            const auto id=CategoryId(categories[column].size());
            categories[column].emplace(value,id);
            dataset.columns[column].categories.push_back({id,value});
        }
        if (dataset.columns[column].categories.empty())
        {
            result.error = {ImportErrorCode::InvalidDataSeries, 0,
                column + 1, {}};
            return result;
        }
    }

    dataset.rows.reserve(table.rows.size()-first);
    if(options.profile)options.profile->categoryMs=elapsed();
    for (std::size_t rowIndex = first; rowIndex < table.rows.size(); ++rowIndex)
    {
        if((rowIndex-first)%256==0) {
            if(options.cancelled && options.cancelled()){result.dataset={};result.error.code=ImportErrorCode::Cancelled;return result;}
            if(options.progress)options.progress(rowIndex-first,table.rows.size()-first);
        }
        const auto& source = table.rows[rowIndex];
        if (source.size() != table.columnCount)
        {
            result.error = {ImportErrorCode::MissingSelectedColumn,
                rowIndex + 1, source.size() + 1, {}};
            return result;
        }
        if (dataset.rows.size() >= destinationCapacity)
        {
            result.error = {ImportErrorCode::TooManyRows,
                rowIndex + 1, 0, {}};
            return result;
        }
        DataModel::DatasetRow row;
        row.stableId = static_cast<std::uint64_t>(dataset.rows.size() + 1);
        row.cells.reserve(table.columnCount);
        for (std::size_t column = 0; column < table.columnCount; ++column)
        {
            const std::string_view trimmed = TrimAsciiWhitespace(source[column]);
            if(table.ExplicitEmpty(rowIndex,column)){
                if(dataset.columns[column].valueType!=DataModel::DatasetValueType::Textual){
                    result.dataset={};result.error={ImportErrorCode::InvalidDataSeries,rowIndex+1,column+1,"Quoted empty string requires text"};return result;
                }
                row.cells.push_back(DataModel::DatasetCell::Text(""));continue;
            }
            if (IsMissingToken(trimmed))
            {
                row.cells.push_back(DataModel::DatasetCell::Missing());
                ++result.missingValueCounts[column];
                continue;
            }
            switch (dataset.columns[column].valueType)
            {
            case DataModel::DatasetValueType::Int64:
            {
                std::int64_t value=0;
                const auto parsed=std::from_chars(trimmed.data(),trimmed.data()+trimmed.size(),value);
                if(parsed.ec!=std::errc{} || parsed.ptr!=trimmed.data()+trimmed.size())
                {
                    result.error={ImportErrorCode::InvalidNumber,rowIndex+1,column+1,
                        SafeDiagnosticText(source[column])};return result;
                }
                row.cells.push_back(DataModel::DatasetCell::Integer(value));break;
            }
            case DataModel::DatasetValueType::Boolean:
                if(EqualsAsciiInsensitive(trimmed,"true") || trimmed=="1")
                    row.cells.push_back(DataModel::DatasetCell::Boolean(true));
                else if(EqualsAsciiInsensitive(trimmed,"false") || trimmed=="0")
                    row.cells.push_back(DataModel::DatasetCell::Boolean(false));
                else
                {
                    result.error={ImportErrorCode::InvalidDataSeries,rowIndex+1,column+1,
                        SafeDiagnosticText(source[column])};return result;
                }
                break;
            case DataModel::DatasetValueType::Numeric:
            {
                std::int64_t exact=0;
                const auto integer=std::from_chars(trimmed.data(),trimmed.data()+trimmed.size(),exact);
                if(integer.ptr==trimmed.data()+trimmed.size() &&
                    (integer.ec==std::errc::result_out_of_range || exact>9007199254740992LL ||
                     exact<-9007199254740992LL))
                {
                    result.error={ImportErrorCode::InvalidNumber,rowIndex+1,column+1,
                        SafeDiagnosticText(source[column])};return result;
                }
                double value = 0.0;
                const NumericStatus status = ParseStrictDouble(trimmed, value);
                if (status != NumericStatus::Valid)
                {
                    result.error = {status == NumericStatus::NonFinite
                            ? ImportErrorCode::NonFiniteNumber
                            : ImportErrorCode::InvalidNumber,
                        rowIndex + 1, column + 1,
                        SafeDiagnosticText(source[column])};
                    return result;
                }
                row.cells.push_back(DataModel::DatasetCell::Finite(value));
                break;
            }
            case DataModel::DatasetValueType::Categorical:
            {
                const auto found = categories[column].find(std::string(source[column]));
                if (found == categories[column].end())
                {
                    result.error = {ImportErrorCode::InvalidDataSeries,
                        rowIndex + 1, column + 1,
                        SafeDiagnosticText(source[column])};
                    return result;
                }
                row.cells.push_back(DataModel::DatasetCell::Category(found->second));
                break;
            }
            case DataModel::DatasetValueType::Textual:
                row.cells.push_back(DataModel::DatasetCell::Text(
                    std::string(source[column])));
                break;
            default:
                result.error = {ImportErrorCode::InvalidDataSeries,
                    rowIndex + 1, column + 1, {}};
                return result;
            }
        }
        dataset.rows.push_back(std::move(row));
    }
    if(options.profile)options.profile->cellsAndStorageMs=elapsed();
    if (dataset.rows.empty())
    {
        result.error = {ImportErrorCode::NoDataRows, 0, 0, {}};
        return result;
    }
    if(options.cancelled && options.cancelled()){result.dataset={};result.error.code=ImportErrorCode::Cancelled;return result;}
    dataset.originalObservationCount = dataset.rows.size();
    if (!dataset.IsValid()) result.error = {
        ImportErrorCode::InvalidDataSeries, 0, 0, {}};
    if(options.profile)options.profile->validationMs=elapsed();
    return result;
}

TypedImportResult BuildTypedDataset(const ParsedTable& table,const TypedImportOptions& options,size_t capacity){
    return BuildRows(table,options,capacity);
}
TypedImportResult BuildPacked(const PackedImport& table,const TypedImportOptions& options){
    // Reject ragged input before an O(rows * widest row) inference pass.
    for(size_t i=0;i<table.rows.size();++i){
        if(i==0&&options.headerMode==HeaderMode::FirstRowHeader)continue;
        if(table.rows[i].size()!=table.columnCount){
            TypedImportResult error;
            error.error={ImportErrorCode::MissingSelectedColumn,i+1,table.rows[i].size()+1,{}};
            return error;
        }
    }
    auto result=BuildRows(table,options,1000000);
    if(!result.Succeeded())result.dataset={};
    return result;
}

DatasetReplacementCompatibility CheckDatasetReplacementCompatibility(
    const DataModel::TypedDataset& current,
    const DataModel::TypedDataset& replacement) noexcept
{
    if (!current.IsValid() || !replacement.IsValid())
        return DatasetReplacementCompatibility::InvalidDataset;
    if (current.columns.size() != replacement.columns.size())
        return DatasetReplacementCompatibility::ColumnCountChanged;
    for (std::size_t index = 0; index < current.columns.size(); ++index)
    {
        if (current.columns[index].id != replacement.columns[index].id)
            return DatasetReplacementCompatibility::ColumnIdentityChanged;
        if (current.columns[index].valueType != replacement.columns[index].valueType)
            return DatasetReplacementCompatibility::ColumnTypeChanged;
    }
    return DatasetReplacementCompatibility::Compatible;
}
}
