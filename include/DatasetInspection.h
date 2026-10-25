#pragma once

#include "TypedDataset.h"

#include <charconv>
#include <cstddef>
#include <string>

namespace DataModel
{
inline const char* DatasetValueTypeName(DatasetValueType type) noexcept
{
    switch (type)
    {
    case DatasetValueType::Numeric: return "Number";
    case DatasetValueType::Categorical: return "Category";
    case DatasetValueType::Ordinal: return "Ordinal";
    case DatasetValueType::Temporal: return "Time";
    case DatasetValueType::Textual: return "Text";
    }
    return "Unknown";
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
            if (cell.status == DatasetCellStatus::Missing)
            { result += "<missing>"; continue; }
            if (cell.status == DatasetCellStatus::DoesNotExist)
            { result += "<absent>"; continue; }
            if (cell.status == DatasetCellStatus::Undefined)
            { result += "<undefined>"; continue; }
            if (cell.status == DatasetCellStatus::PositiveInfinity)
            { result += "+inf"; continue; }
            if (cell.status == DatasetCellStatus::NegativeInfinity)
            { result += "-inf"; continue; }
            if (cell.status != DatasetCellStatus::Finite)
            { result += "<invalid>"; continue; }
            if (cell.payloadKind == DatasetCellPayloadKind::Numeric)
            {
                char buffer[64]{};
                const auto formatted = std::to_chars(buffer,
                    buffer + sizeof(buffer), cell.value,
                    std::chars_format::general, 12);
                result += formatted.ec == std::errc{}
                    ? std::string(buffer, formatted.ptr) : "?";
            }
            else if (cell.payloadKind == DatasetCellPayloadKind::Temporal)
                result += std::to_string(cell.temporalValue);
            else result += cell.textValue;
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
