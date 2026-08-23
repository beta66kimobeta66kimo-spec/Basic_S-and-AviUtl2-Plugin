#include "DataImportModel.h"

#include <cstdlib>
#include <iostream>
#include <string>
#include <string_view>

namespace
{
using namespace DataImport;

void Require(bool condition, std::string_view message)
{
    if (!condition)
    {
        std::cerr << "FAILED: " << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

ParsedTable Parse(std::string_view text, DelimiterMode mode = DelimiterMode::Comma)
{
    const auto parsed = ParseDelimitedText(text, mode);
    Require(parsed.Succeeded(), "test fixture parses");
    return parsed.table;
}

void TestHeaderAndModes()
{
    ImportColumnSelection yOnly{std::nullopt, 0, HeaderMode::FirstRowHeader};
    const auto ordinal = BuildNumericImportDataset(Parse("Height\n160\n170\n180"), yOnly);
    Require(ordinal.Succeeded() && ordinal.dataset.xMode == XData::Mode::Ordinal &&
        ordinal.dataset.yValues == std::vector<double>({160, 170, 180}) &&
        ordinal.dataset.dataSeries.points[2].x == 2.0,
        "header plus Y-only creates ordinal data");
    Require(ordinal.dataset.columnNames[0] == "Height" && ordinal.dataset.sourceRows[0] == 2,
        "header and 1-based source rows are retained");

    const auto emptyHeader = BuildNumericImportDataset(
        Parse(",Y\n1,2\n3,4"), {0, 1, HeaderMode::FirstRowHeader});
    Require(emptyHeader.Succeeded() && emptyHeader.dataset.columnNames[0].empty() &&
        emptyHeader.dataset.columnNames[1] == "Y",
        "FirstRowHeader preserves header fields exactly, including an empty name");

    ImportColumnSelection xy{0, 1, HeaderMode::FirstRowHeader};
    const auto explicitData = BuildNumericImportDataset(Parse("Height,Weight\n160,50\n170,65"), xy);
    Require(explicitData.Succeeded() && explicitData.dataset.xMode == XData::Mode::Explicit &&
        explicitData.dataset.xValues == std::vector<double>({160, 170}) &&
        explicitData.dataset.yValues == std::vector<double>({50, 65}) &&
        explicitData.dataset.dataSeries.points[1].x == 170,
        "header plus explicit X/Y preserves typed pairs");

    ImportColumnSelection noHeader{std::nullopt, 1, HeaderMode::NoHeader};
    const auto fallbackNames = BuildNumericImportDataset(Parse("10,20\n30,40"), noHeader);
    Require(fallbackNames.Succeeded() && fallbackNames.dataset.columnNames[0] == "Column 1" &&
        fallbackNames.dataset.columnNames[1] == "Column 2" && fallbackNames.dataset.sourceRows[0] == 1,
        "no-header mode generates display-only fallback names");

    const auto chinese = BuildNumericImportDataset(
        Parse("\xE6\x99\x82\xE9\x96\x93,\xE6\x95\xB8\xE5\x80\xBC\n1,2\n2,3"), xy);
    Require(chinese.Succeeded() && chinese.dataset.columnNames[0] == "\xE6\x99\x82\xE9\x96\x93" &&
        chinese.dataset.columnNames[1] == "\xE6\x95\xB8\xE5\x80\xBC",
        "UTF-8 Chinese headers are preserved");
}

void TestHeaderSuggestion()
{
    ImportColumnSelection xy{0, 1, HeaderMode::NoHeader};
    Require(LooksLikeHeader(Parse("Time,Value\n1,10\n2,20\n3,30"), xy),
        "nonnumeric selected headers followed by numeric rows suggest a header");
    Require(!LooksLikeHeader(Parse("1,10\n2,20\n3,30"), xy),
        "numeric first row is not suggested as a header");
    Require(!LooksLikeHeader(Parse("Name,Value\na,10\nb,20"), xy),
        "mixed categorical selected data keeps the conservative no-header suggestion");
}

void TestNumericContract()
{
    ImportColumnSelection yOnly{std::nullopt, 0, HeaderMode::NoHeader};
    const auto numeric = BuildNumericImportDataset(
        Parse("123\n-123\n1.5\n.5\n5.\n1e3\n -2.5E-4 "), yOnly);
    Require(numeric.Succeeded() && numeric.dataset.yValues.size() == 7 &&
        numeric.dataset.yValues[3] == 0.5 && numeric.dataset.yValues[5] == 1000.0 &&
        numeric.dataset.yValues[6] == -2.5e-4,
        "strict parser accepts decimal, exponent, and surrounding ASCII whitespace");

    for (const std::string_view invalid : {"12abc", "\"1,234\""})
    {
        const auto result = BuildNumericImportDataset(Parse(invalid), yOnly);
        Require(result.error.code == ImportErrorCode::InvalidNumber,
            "partially consumed and thousands-separated values are invalid");
    }
    for (const std::string_view nonfinite : {"NaN", "Inf", "-Infinity", "1e9999"})
    {
        const auto result = BuildNumericImportDataset(Parse(nonfinite), yOnly);
        Require(result.error.code == ImportErrorCode::NonFiniteNumber,
            "NaN, infinity, and overflow are non-finite errors");
    }
}

void TestRowsAndErrors()
{
    ImportColumnSelection xy{0, 1, HeaderMode::FirstRowHeader};
    const auto extraAndBlank = BuildNumericImportDataset(
        Parse("Name,X,Y,Note\na,0,10,z\n   ,  ,  ,  \nb,2,30,q"),
        {1, 2, HeaderMode::FirstRowHeader});
    Require(extraAndBlank.Succeeded() && extraAndBlank.dataset.rows.size() == 2 &&
        extraAndBlank.dataset.sourceRows[1] == 4,
        "unused columns are allowed and wholly blank logical rows are ignored");

    const auto empty = BuildNumericImportDataset(Parse("X,Y\n1,"), xy);
    Require(empty.error.code == ImportErrorCode::EmptyNumericField && empty.error.row == 2 &&
        empty.error.column == 2, "empty selected field reports source row and column");
    const auto invalid = BuildNumericImportDataset(Parse("X,Y\n1,abc"), xy);
    Require(invalid.error.code == ImportErrorCode::InvalidNumber && invalid.error.row == 2 &&
        invalid.error.column == 2 && invalid.error.fieldText == "abc",
        "invalid number retains safe diagnostic text and source location");
    const auto missing = BuildNumericImportDataset(Parse("X,Y\n1"), xy);
    Require(missing.error.code == ImportErrorCode::MissingSelectedColumn &&
        missing.error.row == 2 && missing.error.column == 2,
        "ragged row missing the selected column is explicit");
    Require(BuildNumericImportDataset(Parse("X,Y"), xy).error.code == ImportErrorCode::NoDataRows,
        "header-only table has no data rows");
    Require(BuildNumericImportDataset(Parse("1,2"), {std::nullopt, 2, HeaderMode::NoHeader}).error.code ==
        ImportErrorCode::InvalidColumnIndex, "out-of-range selected column is explicit");
}

void TestExplicitXContracts()
{
    const auto explicitData = BuildNumericImportDataset(
        Parse("2,20\n2,30\n-4,40\n0,50"), {0, 1, HeaderMode::NoHeader});
    Require(explicitData.Succeeded() && explicitData.dataset.xValues ==
        std::vector<double>({2, 2, -4, 0}), "duplicate, unsorted, negative, and zero X preserve row order");

    const auto sameColumn = BuildNumericImportDataset(
        Parse("1\n2\n3"), {0, 0, HeaderMode::NoHeader});
    Require(sameColumn.Succeeded() && sameColumn.dataset.xValues == sameColumn.dataset.yValues &&
        sameColumn.dataset.dataSeries.points[2].x == sameColumn.dataset.dataSeries.points[2].y,
        "the same source column may map to both X and Y");
}

void TestCapacity()
{
    std::string hundred;
    for (int value = 0; value < 100; ++value)
    {
        if (!hundred.empty()) hundred.push_back('\n');
        hundred += std::to_string(value);
    }
    ImportColumnSelection selection{std::nullopt, 0, HeaderMode::NoHeader};
    Require(BuildNumericImportDataset(Parse(hundred), selection).Succeeded(),
        "exactly 100 rows fit the destination capacity");
    const auto tooMany = BuildNumericImportDataset(Parse(hundred + "\n100"), selection);
    Require(tooMany.error.code == ImportErrorCode::TooManyRows && tooMany.error.row == 101,
        "row 101 is rejected without truncation");
}

void TestRuntimeClosureImportMapping()
{
    const auto yOnly = BuildNumericImportDataset(
        Parse("Value\n10\n20\n30\n40\n50"),
        {std::nullopt, 0, HeaderMode::FirstRowHeader});
    Require(yOnly.Succeeded() && yOnly.dataset.xMode == XData::Mode::Ordinal &&
        yOnly.dataset.xValues.empty() && yOnly.dataset.dataSeries.points.size() == 5,
        "Y-only import selects Ordinal mode without manufacturing explicit X storage");
    for (std::size_t index = 0; index < yOnly.dataset.dataSeries.points.size(); ++index)
        Require(yOnly.dataset.dataSeries.points[index].x == static_cast<double>(index),
            "Y-only import builds the shared ordinal DataSeries");

    const auto explicitData = BuildNumericImportDataset(
        Parse("X,Y\n0,10\n1,20\n2,30\n10,40\n25,50"),
        {0, 1, HeaderMode::FirstRowHeader});
    Require(explicitData.Succeeded() && explicitData.dataset.xMode == XData::Mode::Explicit &&
        explicitData.dataset.xValues == std::vector<double>({0, 1, 2, 10, 25}) &&
        explicitData.dataset.yValues == std::vector<double>({10, 20, 30, 40, 50}),
        "X/Y import preserves exact numeric columns in Explicit mode");

    const auto unsorted = BuildNumericImportDataset(
        Parse("X,Y\n0,10\n10,20\n5,30"),
        {0, 1, HeaderMode::FirstRowHeader});
    Require(unsorted.Succeeded() && unsorted.dataset.xValues ==
        std::vector<double>({0, 10, 5}) && unsorted.dataset.dataSeries.points[1].x == 10.0 &&
        unsorted.dataset.dataSeries.points[2].x == 5.0,
        "import never sorts, normalizes, or deduplicates explicit X");

    std::string fortyNine = "X,Y";
    for (int index = 0; index < 49; ++index)
        fortyNine += "\n" + std::to_string(index * 0.125) + "," + std::to_string(index + 1);
    const auto large = BuildNumericImportDataset(
        Parse(fortyNine), {0, 1, HeaderMode::FirstRowHeader});
    Require(large.Succeeded() && large.dataset.rows.size() == 49 &&
        large.dataset.xValues.size() == 49 && large.dataset.yValues.size() == 49 &&
        large.dataset.dataSeries.points.size() == 49,
        "49-row import is preserved beyond the legacy five-value surface");
}
}

int main()
{
    TestHeaderAndModes();
    TestHeaderSuggestion();
    TestNumericContract();
    TestRowsAndErrors();
    TestExplicitXContracts();
    TestCapacity();
    TestRuntimeClosureImportMapping();
    std::cout << "DataImportModelTests: PASS\n";
    return EXIT_SUCCESS;
}
