#include "DelimitedTextParser.h"

#include <algorithm>
#include <cstdint>

namespace DataImport
{
namespace
{
constexpr unsigned char kUtf8Bom[] = {0xEF, 0xBB, 0xBF};

bool StartsWith(std::string_view text, const unsigned char* bytes, std::size_t size) noexcept
{
    if (text.size() < size) return false;
    for (std::size_t index = 0; index < size; ++index)
        if (static_cast<unsigned char>(text[index]) != bytes[index]) return false;
    return true;
}

bool ValidateUtf8(std::string_view text, std::size_t& invalidOffset) noexcept
{
    const auto continuation = [&](std::size_t index) {
        return index < text.size() &&
            (static_cast<unsigned char>(text[index]) & 0xC0u) == 0x80u;
    };
    for (std::size_t index = 0; index < text.size();)
    {
        const auto lead = static_cast<unsigned char>(text[index]);
        if (lead <= 0x7Fu) { ++index; continue; }
        if (lead >= 0xC2u && lead <= 0xDFu && continuation(index + 1)) { index += 2; continue; }
        if (lead == 0xE0u && index + 2 < text.size() &&
            static_cast<unsigned char>(text[index + 1]) >= 0xA0u &&
            static_cast<unsigned char>(text[index + 1]) <= 0xBFu && continuation(index + 2))
        { index += 3; continue; }
        if (((lead >= 0xE1u && lead <= 0xECu) || (lead >= 0xEEu && lead <= 0xEFu)) &&
            continuation(index + 1) && continuation(index + 2))
        { index += 3; continue; }
        if (lead == 0xEDu && index + 2 < text.size() &&
            static_cast<unsigned char>(text[index + 1]) >= 0x80u &&
            static_cast<unsigned char>(text[index + 1]) <= 0x9Fu && continuation(index + 2))
        { index += 3; continue; }
        if (lead == 0xF0u && index + 3 < text.size() &&
            static_cast<unsigned char>(text[index + 1]) >= 0x90u &&
            static_cast<unsigned char>(text[index + 1]) <= 0xBFu &&
            continuation(index + 2) && continuation(index + 3))
        { index += 4; continue; }
        if (lead >= 0xF1u && lead <= 0xF3u && continuation(index + 1) &&
            continuation(index + 2) && continuation(index + 3))
        { index += 4; continue; }
        if (lead == 0xF4u && index + 3 < text.size() &&
            static_cast<unsigned char>(text[index + 1]) >= 0x80u &&
            static_cast<unsigned char>(text[index + 1]) <= 0x8Fu &&
            continuation(index + 2) && continuation(index + 3))
        { index += 4; continue; }
        invalidOffset = index;
        return false;
    }
    return true;
}

ParseResult Failure(ParseErrorCode code, std::size_t offset,
    std::size_t row, std::size_t column)
{
    ParseResult result;
    result.error = {code, offset, row, column};
    return result;
}
}

DelimiterMode DetectDelimiter(std::string_view text) noexcept
{
    if (StartsWith(text, kUtf8Bom, std::size(kUtf8Bom))) text.remove_prefix(3);
    std::size_t commas = 0;
    std::size_t tabs = 0;
    std::size_t logicalRows = 0;
    bool quoted = false;
    for (std::size_t index = 0; index < text.size() && logicalRows < 8; ++index)
    {
        const char character = text[index];
        if (character == '"')
        {
            if (quoted && index + 1 < text.size() && text[index + 1] == '"') ++index;
            else quoted = !quoted;
            continue;
        }
        if (quoted) continue;
        if (character == ',') ++commas;
        else if (character == '\t') ++tabs;
        else if (character == '\r' || character == '\n')
        {
            ++logicalRows;
            if (character == '\r' && index + 1 < text.size() && text[index + 1] == '\n') ++index;
        }
    }
    return tabs > commas ? DelimiterMode::Tab : DelimiterMode::Comma;
}

ParseResult ParseDelimitedText(std::string_view text, DelimiterMode delimiterMode,
    const ParseLimits& limits)
{
    if (text.empty()) return Failure(ParseErrorCode::EmptyInput, 0, 1, 1);
    if (text.size() > limits.maximumInputBytes)
        return Failure(ParseErrorCode::InputTooLarge, limits.maximumInputBytes, 1, 1);

    constexpr unsigned char utf16Le[] = {0xFF, 0xFE};
    constexpr unsigned char utf16Be[] = {0xFE, 0xFF};
    if (StartsWith(text, utf16Le, std::size(utf16Le)) ||
        StartsWith(text, utf16Be, std::size(utf16Be)))
        return Failure(ParseErrorCode::UnsupportedEncoding, 0, 1, 1);

    std::size_t baseOffset = 0;
    if (StartsWith(text, kUtf8Bom, std::size(kUtf8Bom)))
    {
        text.remove_prefix(3);
        baseOffset = 3;
        if (text.empty()) return Failure(ParseErrorCode::EmptyInput, 3, 1, 1);
    }
    if (const std::size_t nul = text.find('\0'); nul != std::string_view::npos)
        return Failure(ParseErrorCode::EmbeddedNull, baseOffset + nul, 1, 1);
    std::size_t invalidUtf8 = 0;
    if (!ValidateUtf8(text, invalidUtf8))
        return Failure(ParseErrorCode::InvalidUtf8, baseOffset + invalidUtf8, 1, 1);

    if (delimiterMode == DelimiterMode::Auto) delimiterMode = DetectDelimiter(text);
    const char delimiter = delimiterMode == DelimiterMode::Tab ? '\t' : ',';

    ParseResult result;
    result.table.delimiter = delimiter;
    std::vector<std::string> row;
    std::string field;
    bool inQuotedField = false;
    bool afterClosingQuote = false;
    bool fieldWasQuoted = false;
    bool rowOpen = false;
    std::size_t totalFields = 0;
    std::size_t logicalRow = 1;
    std::size_t fieldColumn = 1;

    const auto fail = [&](ParseErrorCode code, std::size_t offset) {
        return Failure(code, baseOffset + offset, logicalRow, fieldColumn);
    };
    const auto append = [&](char character, std::size_t offset, ParseResult& errorResult) {
        if (field.size() >= limits.maximumFieldBytes)
        {
            errorResult = fail(ParseErrorCode::FieldTooLong, offset);
            return false;
        }
        field.push_back(character);
        return true;
    };
    const auto finishField = [&](std::size_t offset, ParseResult& errorResult) {
        if (++totalFields > limits.maximumFields)
        {
            errorResult = fail(ParseErrorCode::TooManyFields, offset);
            return false;
        }
        row.push_back(std::move(field));
        field.clear();
        fieldWasQuoted = false;
        afterClosingQuote = false;
        ++fieldColumn;
        return true;
    };
    const auto finishRow = [&](std::size_t offset, ParseResult& errorResult) {
        if (!finishField(offset, errorResult)) return false;
        if (result.table.rows.size() >= limits.maximumRows)
        {
            errorResult = fail(ParseErrorCode::TooManyRows, offset);
            return false;
        }
        result.table.columnCount = (std::max)(result.table.columnCount, row.size());
        result.table.rows.push_back(std::move(row));
        row.clear();
        rowOpen = false;
        ++logicalRow;
        fieldColumn = 1;
        return true;
    };

    for (std::size_t index = 0; index < text.size(); ++index)
    {
        const char character = text[index];
        ParseResult errorResult;
        if (inQuotedField)
        {
            if (character == '"')
            {
                if (index + 1 < text.size() && text[index + 1] == '"')
                {
                    if (!append('"', index, errorResult)) return errorResult;
                    ++index;
                }
                else
                {
                    inQuotedField = false;
                    afterClosingQuote = true;
                }
            }
            else
            {
                if (!append(character, index, errorResult)) return errorResult;
            }
            rowOpen = true;
            continue;
        }

        if (afterClosingQuote && character != delimiter && character != '\r' && character != '\n')
            return fail(ParseErrorCode::InvalidQuoteSequence, index);
        if (character == delimiter)
        {
            if (!finishField(index, errorResult)) return errorResult;
            rowOpen = true;
            continue;
        }
        if (character == '\r' || character == '\n')
        {
            if (!finishRow(index, errorResult)) return errorResult;
            if (character == '\r' && index + 1 < text.size() && text[index + 1] == '\n') ++index;
            continue;
        }
        if (character == '"')
        {
            if (!field.empty() || fieldWasQuoted)
                return fail(ParseErrorCode::InvalidQuoteSequence, index);
            fieldWasQuoted = true;
            inQuotedField = true;
            rowOpen = true;
            continue;
        }
        if (!append(character, index, errorResult)) return errorResult;
        rowOpen = true;
    }

    if (inQuotedField) return fail(ParseErrorCode::UnterminatedQuotedField, text.size());
    if (rowOpen || !row.empty() || !field.empty())
    {
        ParseResult errorResult;
        if (!finishRow(text.size(), errorResult)) return errorResult;
    }
    return result;
}
}
