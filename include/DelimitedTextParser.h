#pragma once
#include <istream>

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>
#include <functional>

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
    FieldTooLong,
    Cancelled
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
    // Sparse by row. Only allocated when the file contains explicit "".
    std::vector<std::vector<bool>> quotedEmpty;
    bool ExplicitEmpty(size_t i,size_t j)const{
        return i<quotedEmpty.size()&&j<quotedEmpty[i].size()&&quotedEmpty[i][j];
    }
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
struct ParseControl {
    std::function<bool()> cancelled;
    std::function<void(std::size_t,std::size_t)> progress;
};

struct StreamProfile { double readMs{},parseMs{}; };
inline constexpr size_t datasetFileLimit=128u<<20;
[[nodiscard]] ParseResult ParseDatasetStream(std::istream&,size_t bytes,DelimiterMode,
    const ParseControl* control=nullptr,StreamProfile* profile=nullptr);
[[nodiscard]] DelimiterMode DetectDelimiter(std::string_view utf8Text) noexcept;

[[nodiscard]] ParseResult ParseDelimitedText(
    std::string_view utf8Text,
    DelimiterMode delimiterMode = DelimiterMode::Auto,
    const ParseLimits& limits = {}, const ParseControl* control=nullptr);
}
