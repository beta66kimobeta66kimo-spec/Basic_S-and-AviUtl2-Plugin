#pragma once

#include "TypedDataset.h"

#include <charconv>
#include <algorithm>
#include <cstddef>
#include <string>
#include <string_view>

namespace DataModel
{
// Projection for floating-point consumers only. Never changes canonical cells.
// Integers outside the exact binary64 range must be reported as unsupported.
inline bool IsAnalyticalNumeric(DatasetValueType type) noexcept
{ return type==DatasetValueType::Numeric || type==DatasetValueType::Int64; }
// Eligibility only. A numeric code may still be explicitly selected as a group.
inline bool IsMeasureCandidate(const DatasetColumn& column) noexcept
{
    return IsAnalyticalNumeric(column.valueType) &&
        column.role!=DatasetColumnRole::RelationId && column.role!=DatasetColumnRole::BranchId;
}
inline std::optional<double> ExactNumericProjection(const DatasetCell& cell) noexcept
{
    if(cell.HasFiniteValue())return cell.value;
    if(const auto integer=cell.IntegerValue())
    {
        constexpr std::int64_t limit=9007199254740992LL;
        if(*integer>=-limit && *integer<=limit)return static_cast<double>(*integer);
    }
    return std::nullopt;
}
// Non-persistent suggestions. Never change a physical type or binding ID.
enum class SuggestedRole { Unknown, Identifier, Quantitative, Nominal, Ordinal, Binary, Temporal };
inline SuggestedRole SuggestRole(const DatasetColumn& column)
{
    const auto& name = column.displayName;
    if (column.role == DatasetColumnRole::RelationId ||
        column.role == DatasetColumnRole::BranchId || name == "id" ||
        name == "Id" || name.ends_with("ID") || name.ends_with("Id") ||
        name.ends_with("_id")) return SuggestedRole::Identifier;
    switch (column.valueType)
    {
    case DatasetValueType::Numeric:
    case DatasetValueType::Int64: return SuggestedRole::Quantitative;
    case DatasetValueType::Categorical: return SuggestedRole::Nominal;
    case DatasetValueType::Ordinal: return SuggestedRole::Ordinal;
    case DatasetValueType::Boolean: return SuggestedRole::Binary;
    case DatasetValueType::Temporal: return SuggestedRole::Temporal;
    default: return SuggestedRole::Unknown;
    }
}

inline const char* DatasetValueTypeName(DatasetValueType type) noexcept
{
    switch (type)
    {
    case DatasetValueType::Numeric: return "Number";
    case DatasetValueType::Int64: return "Int64";
    case DatasetValueType::Boolean: return "Boolean";
    case DatasetValueType::Categorical: return "Category";
    case DatasetValueType::Ordinal: return "Ordinal";
    case DatasetValueType::Temporal: return "Time";
    case DatasetValueType::Textual: return "Text";
    }
    return "Unknown";
}

struct DatasetPresentationTerms
{
    std::string missing = "<missing>";
    std::string absent = "<absent>";
    std::string undefined = "<undefined>";
    std::string positiveInfinity = "+inf";
    std::string negativeInfinity = "-inf";
    std::string invalid = "<invalid>";
};

// Presentation-only resolution. Stable category IDs remain authoritative in
// DatasetCell; users see the original category display name declared by the
// column. This helper never mutates canonical Dataset metadata or cell values.
inline std::string FormatDatasetCell(const DatasetColumn& column,
    const DatasetCell& cell, DatasetPresentationTerms terms = {})
{
    switch (cell.status)
    {
    case DatasetCellStatus::Missing: return std::string(terms.missing);
    case DatasetCellStatus::DoesNotExist: return std::string(terms.absent);
    case DatasetCellStatus::Undefined: return std::string(terms.undefined);
    case DatasetCellStatus::PositiveInfinity:
        return std::string(terms.positiveInfinity);
    case DatasetCellStatus::NegativeInfinity:
        return std::string(terms.negativeInfinity);
    case DatasetCellStatus::Finite: break;
    default: return std::string(terms.invalid);
    }
    if (cell.HasCategoryValue())
    {
        const auto category = std::find_if(column.categories.begin(),
            column.categories.end(), [&](const DatasetCategory& value)
            { return value.id == cell.textValue; });
        return category != column.categories.end() &&
                !category->displayName.empty()
            ? category->displayName : cell.textValue;
    }
    if (cell.HasTextValue()) return cell.textValue;
    if (const auto value=cell.IntegerValue()) return std::to_string(*value);
    if (const auto value=cell.BooleanValue()) return *value?"true":"false";
    if (cell.HasTemporalValue()) return std::to_string(cell.temporalValue);
    if (cell.HasFiniteValue())
    {
        char buffer[64]{};
        const auto formatted = std::to_chars(buffer, buffer + sizeof(buffer),
            cell.value, std::chars_format::general, 12);
        return formatted.ec == std::errc{}
            ? std::string(buffer, formatted.ptr) : "?";
    }
    return std::string(terms.invalid);
}

inline std::string FormatDatasetInspection(const TypedDataset& dataset,
    std::size_t maximumRows = 200)
{
    std::string result;
    for (std::size_t column = 0; column < dataset.columns.size(); ++column)
    {
        if (column != 0) result += "\t";
        const auto& metadata = dataset.columns[column];
        result += metadata.displayName.empty() ? metadata.id : metadata.displayName;
        result += " [";
        result += DatasetValueTypeName(metadata.valueType);
        result += "]";
    }
    result += "\r\n";
    const std::size_t rows = (std::min)(dataset.rows.size(), maximumRows);
    for (std::size_t rowIndex = 0; rowIndex < rows; ++rowIndex)
    {
        const auto& row = dataset.rows[rowIndex];
        for (std::size_t column = 0; column < dataset.columns.size(); ++column)
        {
            if (column != 0) result += "\t";
            if (column >= row.cells.size()) { result += "<absent>"; continue; }
            const auto& cell = row.cells[column];
            result += FormatDatasetCell(dataset.columns[column], cell);
        }
        result += "\r\n";
    }
    if (dataset.rows.size() > rows)
    {
        result += "... ";
        result += std::to_string(dataset.rows.size() - rows);
        result += " more rows";
    }
    return result;
}
}
