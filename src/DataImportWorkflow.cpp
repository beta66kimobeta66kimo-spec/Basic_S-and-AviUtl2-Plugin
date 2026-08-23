#include "DataImportWorkflow.h"

#include <windows.h>

#include <algorithm>
#include <charconv>
#include <limits>

namespace DataImport
{
namespace
{
std::string FormatDouble(double value)
{
    char buffer[64]{};
    const auto result = std::to_chars(buffer, buffer + sizeof(buffer), value,
        std::chars_format::general, 6);
    return result.ec == std::errc{} ? std::string(buffer, result.ptr) : std::string("?");
}

std::string LocationPrefix(std::size_t row, std::size_t column,
    std::string_view columnName = {})
{
    std::string result;
    if (row != 0) result += "Row " + std::to_string(row);
    if (column != 0)
    {
        if (!result.empty()) result += ", ";
        result += "column ";
        result += columnName.empty() ? std::to_string(column) : std::string(columnName);
    }
    if (!result.empty()) result += ": ";
    return result;
}
}

FileReadResult ReadRawFileBytes(std::wstring_view path, std::size_t maximumBytes)
{
    const std::wstring ownedPath(path);
    const HANDLE file = CreateFileW(ownedPath.c_str(), GENERIC_READ, FILE_SHARE_READ,
        nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL | FILE_FLAG_SEQUENTIAL_SCAN, nullptr);
    if (file == INVALID_HANDLE_VALUE) return {{}, FileReadError::OpenFailed};

    LARGE_INTEGER size{};
    if (!GetFileSizeEx(file, &size) || size.QuadPart < 0)
    {
        CloseHandle(file);
        return {{}, FileReadError::ReadFailed};
    }
    if (static_cast<unsigned long long>(size.QuadPart) > maximumBytes ||
        static_cast<unsigned long long>(size.QuadPart) >
            static_cast<unsigned long long>((std::numeric_limits<std::size_t>::max)()))
    {
        CloseHandle(file);
        return {{}, FileReadError::FileTooLarge};
    }

    FileReadResult result;
    result.bytes.resize(static_cast<std::size_t>(size.QuadPart));
    std::size_t total = 0;
    while (total < result.bytes.size())
    {
        const DWORD request = static_cast<DWORD>((std::min)(
            result.bytes.size() - total, static_cast<std::size_t>(1u << 20)));
        DWORD read = 0;
        if (!ReadFile(file, result.bytes.data() + total, request, &read, nullptr) || read == 0)
        {
            CloseHandle(file);
            return {{}, FileReadError::ReadFailed};
        }
        total += read;
    }
    CloseHandle(file);
    return result;
}

std::vector<std::string> BuildColumnDisplayNames(const ParsedTable& table,
    HeaderMode headerMode, std::string_view fallbackPrefix)
{
    std::vector<std::string> names;
    names.reserve(table.columnCount);
    for (std::size_t column = 0; column < table.columnCount; ++column)
    {
        if (headerMode == HeaderMode::FirstRowHeader && !table.rows.empty() &&
            column < table.rows.front().size() && !table.rows.front()[column].empty())
            names.push_back(table.rows.front()[column]);
        else
            names.push_back(std::string(fallbackPrefix) + " " + std::to_string(column + 1));
    }
    return names;
}

std::string FormatImportPreview(const ImportDataset& dataset, std::size_t maximumRows)
{
    std::string result = dataset.xMode == XData::Mode::Explicit ? "X | Y\r\n" : "Index | Y\r\n";
    const std::size_t count = (std::min)(dataset.rows.size(), maximumRows);
    for (std::size_t index = 0; index < count; ++index)
    {
        const auto& row = dataset.rows[index];
        result += row.x ? FormatDouble(*row.x) : std::to_string(index);
        result += " | ";
        result += FormatDouble(row.y);
        result += "\r\n";
    }
    if (dataset.rows.size() > count) result += "...";
    return result;
}

std::string FormatParseErrorEnglish(const ParseError& error)
{
    std::string message;
    switch (error.code)
    {
    case ParseErrorCode::EmptyInput: message = "The file is empty."; break;
    case ParseErrorCode::UnsupportedEncoding:
    case ParseErrorCode::InvalidUtf8:
        message = "Unsupported text encoding. Please save the file as UTF-8."; break;
    case ParseErrorCode::EmbeddedNull: message = "The file contains an embedded NUL byte."; break;
    case ParseErrorCode::UnterminatedQuotedField: message = "Unterminated quoted field."; break;
    case ParseErrorCode::InvalidQuoteSequence: message = "Invalid quote sequence."; break;
    case ParseErrorCode::InputTooLarge: message = "The file is too large."; break;
    case ParseErrorCode::TooManyRows: message = "The file has too many rows."; break;
    case ParseErrorCode::TooManyFields: message = "The file has too many fields."; break;
    case ParseErrorCode::FieldTooLong: message = "A field is too long."; break;
    default: message = "Unable to parse the file."; break;
    }
    return LocationPrefix(error.row, error.column) + message;
}

std::string FormatImportErrorEnglish(const ImportError& error, std::string_view columnName)
{
    std::string message;
    switch (error.code)
    {
    case ImportErrorCode::InvalidColumnIndex: message = "Invalid column selection."; break;
    case ImportErrorCode::MissingSelectedColumn: message = "Selected column is missing."; break;
    case ImportErrorCode::EmptyNumericField: message = "Numeric field is empty."; break;
    case ImportErrorCode::InvalidNumber: message = "Invalid number"; break;
    case ImportErrorCode::NonFiniteNumber: message = "Number must be finite"; break;
    case ImportErrorCode::NoDataRows: message = "No data rows."; break;
    case ImportErrorCode::TooManyRows: message = "Maximum 100 rows."; break;
    case ImportErrorCode::InvalidDataSeries: message = "Unable to build the numeric dataset."; break;
    default: message = "Invalid import data."; break;
    }
    if (!error.fieldText.empty()) message += " \"" + error.fieldText + "\"";
    return LocationPrefix(error.row, error.column, columnName) + message;
}
}
