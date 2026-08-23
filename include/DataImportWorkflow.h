#pragma once

#include "DataImportModel.h"

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

namespace DataImport
{
enum class FileReadError
{
    None,
    OpenFailed,
    FileTooLarge,
    ReadFailed
};

struct FileReadResult
{
    std::string bytes;
    FileReadError error = FileReadError::None;

    [[nodiscard]] bool Succeeded() const noexcept { return error == FileReadError::None; }
};

[[nodiscard]] FileReadResult ReadRawFileBytes(
    std::wstring_view path,
    std::size_t maximumBytes = ParseLimits{}.maximumInputBytes);

[[nodiscard]] std::vector<std::string> BuildColumnDisplayNames(
    const ParsedTable& table,
    HeaderMode headerMode,
    std::string_view fallbackPrefix = "Column");

[[nodiscard]] std::string FormatImportPreview(
    const ImportDataset& dataset,
    std::size_t maximumRows = 10);

[[nodiscard]] std::string FormatParseErrorEnglish(const ParseError& error);
[[nodiscard]] std::string FormatImportErrorEnglish(
    const ImportError& error,
    std::string_view columnName = {});
}
