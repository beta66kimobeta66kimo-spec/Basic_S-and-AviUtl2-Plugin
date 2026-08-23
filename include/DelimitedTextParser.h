#pragma once

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

namespace DataImport
{
enum class DelimiterMode
{
    Auto,
    Comma,
    Tab
};

enum class ParseErrorCode
{
    None,
    EmptyInput,
    UnsupportedEncoding,
    InvalidUtf8,
    EmbeddedNull,
    UnterminatedQuotedField,
    InvalidQuoteSequence,
    InputTooLarge,
    TooManyRows,
    TooManyFields,
    FieldTooLong
};

struct ParseLimits
{
    std::size_t maximumInputBytes = 16u * 1024u * 1024u;
    std::size_t maximumRows = 1'000'000u;
    std::size_t maximumFields = 4'000'000u;
    std::size_t maximumFieldBytes = 1u * 1024u * 1024u;
};

struct ParseError
{
    ParseErrorCode code = ParseErrorCode::None;
    std::size_t byteOffset = 0;
    std::size_t row = 0;
    std::size_t column = 0;
};

struct ParsedTable
{
    std::vector<std::vector<std::string>> rows;
    std::size_t columnCount = 0;
    char delimiter = ',';
};

struct ParseResult
{
    ParsedTable table;
    ParseError error;

    [[nodiscard]] bool Succeeded() const noexcept
    {
        return error.code == ParseErrorCode::None;
    }
};

[[nodiscard]] DelimiterMode DetectDelimiter(std::string_view utf8Text) noexcept;

[[nodiscard]] ParseResult ParseDelimitedText(
    std::string_view utf8Text,
    DelimiterMode delimiterMode = DelimiterMode::Auto,
    const ParseLimits& limits = {});
}
