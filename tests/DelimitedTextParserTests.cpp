#include "DelimitedTextParser.h"

#include <cstdlib>
#include <iostream>
#include <string>
#include <string_view>

namespace
{
using DataImport::DelimiterMode;
using DataImport::ParseDelimitedText;
using DataImport::ParseErrorCode;

void Require(bool condition, std::string_view message)
{
    if (!condition)
    {
        std::cerr << "FAILED: " << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

void RequireCell(const DataImport::ParseResult& result, std::size_t row,
    std::size_t column, std::string_view expected, std::string_view message)
{
    Require(result.Succeeded() && row < result.table.rows.size() &&
        column < result.table.rows[row].size() &&
        result.table.rows[row][column] == expected, message);
}

void TestCsvAndTsvBasics()
{
    const auto csv = ParseDelimitedText("a,b,c\n1,2,3", DelimiterMode::Comma);
    Require(csv.Succeeded() && csv.table.rows.size() == 2 && csv.table.columnCount == 3,
        "simple CSV parses");
    RequireCell(csv, 1, 2, "3", "simple CSV values are preserved");

    const auto tsv = ParseDelimitedText("a\tb\r\n1\t2", DelimiterMode::Tab);
    Require(tsv.Succeeded() && tsv.table.delimiter == '\t' && tsv.table.rows.size() == 2,
        "simple CRLF TSV parses through the shared parser");
    RequireCell(tsv, 1, 1, "2", "TSV values are preserved");

    const auto edges = ParseDelimitedText(",1,,3,", DelimiterMode::Comma);
    Require(edges.Succeeded() && edges.table.rows[0].size() == 5,
        "leading, middle, and trailing empty fields retain their columns");
    RequireCell(edges, 0, 0, "", "leading empty field is retained");
    RequireCell(edges, 0, 2, "", "middle empty field is retained");
    RequireCell(edges, 0, 4, "", "trailing empty field is retained");

    const auto ragged = ParseDelimitedText("a,b,c\n1,2\n3,4,5,6", DelimiterMode::Comma);
    Require(ragged.Succeeded() && ragged.table.rows[0].size() == 3 &&
        ragged.table.rows[1].size() == 2 && ragged.table.rows[2].size() == 4 &&
        ragged.table.columnCount == 4, "ragged rows retain their actual widths");
}

void TestQuotedFields()
{
    const auto result = ParseDelimitedText(
        "\"name\",\"value\"\n\"A, B\",10\n\"hello \"\"world\"\"\",20",
        DelimiterMode::Comma);
    RequireCell(result, 1, 0, "A, B", "quoted comma remains in one field");
    RequireCell(result, 2, 0, "hello \"world\"", "escaped quote is decoded");

    const auto quotedTab = ParseDelimitedText("\"a\tb\"\t2", DelimiterMode::Tab);
    RequireCell(quotedTab, 0, 0, "a\tb", "quoted tab remains field content");

    const auto multiline = ParseDelimitedText("\"a\r\nb\",2\n3,4", DelimiterMode::Comma);
    Require(multiline.Succeeded() && multiline.table.rows.size() == 2,
        "quoted CRLF does not end the logical row");
    RequireCell(multiline, 0, 0, "a\r\nb", "multiline quoted content is preserved exactly");

    const auto spaces = ParseDelimitedText("\"  abc  \" ,x", DelimiterMode::Comma);
    Require(!spaces.Succeeded() && spaces.error.code == ParseErrorCode::InvalidQuoteSequence,
        "characters after a closing quote are rejected rather than silently trimmed");
    const auto preserved = ParseDelimitedText("\"  abc  \"", DelimiterMode::Comma);
    RequireCell(preserved, 0, 0, "  abc  ", "quoted whitespace is preserved");
}

void TestRowsAndEdgeInputs()
{
    const auto blankRows = ParseDelimitedText("\n\n", DelimiterMode::Comma);
    Require(blankRows.Succeeded() && blankRows.table.rows.size() == 2 &&
        blankRows.table.rows[0].size() == 1 && blankRows.table.rows[0][0].empty(),
        "each physical empty row is one logical row with one empty field");
    const auto trailingNewline = ParseDelimitedText("a,b\n", DelimiterMode::Comma);
    Require(trailingNewline.Succeeded() && trailingNewline.table.rows.size() == 1,
        "trailing newline creates no phantom row");
    const auto quotedEmpty = ParseDelimitedText("\"\"", DelimiterMode::Comma);
    RequireCell(quotedEmpty, 0, 0, "", "quoted empty string is one empty field");
    const auto commaOnly = ParseDelimitedText(",", DelimiterMode::Comma);
    Require(commaOnly.Succeeded() && commaOnly.table.rows[0].size() == 2,
        "only comma yields two empty fields");
    const auto tabOnly = ParseDelimitedText("\t", DelimiterMode::Tab);
    Require(tabOnly.Succeeded() && tabOnly.table.rows[0].size() == 2,
        "only tab yields two empty fields");
    Require(ParseDelimitedText("", DelimiterMode::Comma).error.code == ParseErrorCode::EmptyInput,
        "empty input has an explicit error");
    Require(ParseDelimitedText("\"", DelimiterMode::Comma).error.code == ParseErrorCode::UnterminatedQuotedField,
        "only quote is unterminated");
    RequireCell(ParseDelimitedText("\"\"\"\"", DelimiterMode::Comma), 0, 0, "\"",
        "four quote sequence represents one escaped quote");
    RequireCell(ParseDelimitedText("\"a\rb\",c", DelimiterMode::Comma), 0, 0, "a\rb",
        "bare CR inside a quote is preserved");
}

void TestEncodingAndErrors()
{
    const std::string bom = std::string("\xEF\xBB\xBF") + "\xE8\xBA\xAB\xE9\xAB\x98,\xE9\xAB\x94\xE9\x87\x8D\n160,50\n170,65";
    const auto utf8 = ParseDelimitedText(bom, DelimiterMode::Comma);
    RequireCell(utf8, 0, 0, "\xE8\xBA\xAB\xE9\xAB\x98", "UTF-8 BOM is removed from the first Chinese header");
    Require(utf8.table.rows.size() == 3, "UTF-8 Chinese CSV parses");

    const auto unterminated = ParseDelimitedText("a,\"b\nc", DelimiterMode::Comma);
    Require(unterminated.error.code == ParseErrorCode::UnterminatedQuotedField &&
        unterminated.error.row == 1 && unterminated.error.column == 2,
        "unterminated quote reports logical row and field");
    const auto invalidQuote = ParseDelimitedText("ab\"cd,2", DelimiterMode::Comma);
    Require(invalidQuote.error.code == ParseErrorCode::InvalidQuoteSequence &&
        invalidQuote.error.byteOffset == 2, "invalid quote reports its byte offset");

    const std::string withNull("a,b\0c", 5);
    Require(ParseDelimitedText(withNull).error.code == ParseErrorCode::EmbeddedNull,
        "embedded NUL is rejected without truncation");
    const std::string utf16Le("\xFF\xFE" "a\0", 4);
    const std::string utf16Be("\xFE\xFF\0a", 4);
    Require(ParseDelimitedText(utf16Le).error.code == ParseErrorCode::UnsupportedEncoding &&
        ParseDelimitedText(utf16Be).error.code == ParseErrorCode::UnsupportedEncoding,
        "UTF-16 LE and BE BOMs are rejected explicitly");
    Require(ParseDelimitedText(std::string("\xC0\xAF", 2)).error.code == ParseErrorCode::InvalidUtf8,
        "invalid UTF-8 is reported");
}

void TestDetectionAndLimits()
{
    Require(DataImport::DetectDelimiter("a,b,c\n1,2,3") == DelimiterMode::Comma,
        "comma-major input detects CSV");
    Require(DataImport::DetectDelimiter("a\tb\tc\n1\t2\t3") == DelimiterMode::Tab,
        "tab-major input detects TSV");
    Require(DataImport::DetectDelimiter("\"a,b\"\tc") == DelimiterMode::Tab,
        "delimiter detection ignores quoted commas");
    Require(DataImport::DetectDelimiter("plain") == DelimiterMode::Comma,
        "ambiguous input deterministically defaults to CSV");

    DataImport::ParseLimits limits;
    limits.maximumInputBytes = 3;
    Require(ParseDelimitedText("abcd", DelimiterMode::Comma, limits).error.code == ParseErrorCode::InputTooLarge,
        "input byte limit is enforced");
    limits = {};
    limits.maximumRows = 1;
    Require(ParseDelimitedText("a\nb", DelimiterMode::Comma, limits).error.code == ParseErrorCode::TooManyRows,
        "row limit is enforced");
    limits = {};
    limits.maximumFields = 2;
    Require(ParseDelimitedText("a,b,c", DelimiterMode::Comma, limits).error.code == ParseErrorCode::TooManyFields,
        "total field limit is enforced");
    limits = {};
    limits.maximumFieldBytes = 2;
    Require(ParseDelimitedText("abc", DelimiterMode::Comma, limits).error.code == ParseErrorCode::FieldTooLong,
        "field byte limit is enforced");
}
}

int main()
{
    TestCsvAndTsvBasics();
    TestQuotedFields();
    TestRowsAndEdgeInputs();
    TestEncodingAndErrors();
    TestDetectionAndLimits();
    std::cout << "DelimitedTextParserTests: PASS\n";
    return EXIT_SUCCESS;
}
