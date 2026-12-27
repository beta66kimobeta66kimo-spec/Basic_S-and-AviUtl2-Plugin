#include "DataImportModel.h"
#include "PackedImport.h"
#include "DatasetInspection.h"

#include <cstdlib>
#include <sstream>
#include <fstream>
#include <filesystem>
#include <chrono>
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
    Require(LooksLikeTypedHeader(Parse(
        "ID,Group,Before,After\nP01,Treatment,150,140\nP02,Control,145,138")),
        "complete Dataset header detection considers all physical columns");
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

void TestTypedMultiColumnImport()
{
    const auto result = BuildNumericTypedDataset(Parse(
        "Year,Product_A,Product_B,Product_C\n"
        "2020,10,8,12\n2021,12,9,14\n2022,15,11,16"),
        {0, 1, HeaderMode::FirstRowHeader});
    Require(result.Succeeded() && result.dataset.IsValid(),
        "rectangular numeric import produces a canonical TypedDataset");
    Require(result.dataset.columns.size() == 4 && result.dataset.rows.size() == 3,
        "all physical columns and rows are retained");
    Require(result.dataset.columns[0].role ==
            DataModel::DatasetColumnRole::IndependentVariable &&
        result.dataset.columns[1].role ==
            DataModel::DatasetColumnRole::DependentVariable &&
        result.dataset.columns[2].role == DataModel::DatasetColumnRole::Value,
        "X/Y selections assign roles without discarding additional values");
    Require(result.dataset.rows[2].cells[3].value == 16.0 &&
        result.dataset.originalObservationCount == 3,
        "typed import preserves values and observation cardinality");
    const auto invalid = BuildNumericTypedDataset(Parse(
        "Year,A,B\n2020,1,text"), {0, 1, HeaderMode::FirstRowHeader});
    Require(!invalid.Succeeded() && invalid.error.column == 3,
        "nonnumeric physical columns fail explicitly instead of flattening");
}

void TestMixedTypedDatasetImport()
{
    constexpr std::string_view bloodPressure =
        "ID,Group,Before,After\r\n"
        "P01,Treatment,150,140\r\nP02,Treatment,145,138\r\n"
        "P03,Treatment,160,148\r\nP04,Treatment,155,145\r\n"
        "P05,Treatment,148,140\r\nP06,Control,142,140\r\n"
        "P07,Control,150,149\r\nP08,Control,146,145\r\n"
        "P09,Control,155,153\r\nP10,Control,148,148\r\n";
    TypedImportOptions options;
    options.headerMode = HeaderMode::FirstRowHeader;
    options.yColumn = 2;
    const auto result = BuildTypedDataset(Parse(bloodPressure), options);
    Require(result.Succeeded() && result.dataset.IsValid(),
        "mixed blood-pressure fixture builds a valid canonical Dataset");
    Require(result.dataset.rows.size() == 10 && result.dataset.columns.size() == 4,
        "mixed import preserves all ten rows and four columns");
    Require(result.dataset.columns[0].valueType ==
            DataModel::DatasetValueType::Textual &&
        result.dataset.columns[1].valueType ==
            DataModel::DatasetValueType::Categorical &&
        result.dataset.columns[2].valueType ==
            DataModel::DatasetValueType::Int64 &&
        result.dataset.columns[3].valueType ==
            DataModel::DatasetValueType::Int64,
        "full-column inference separates identifier, category and measures");
    Require(result.dataset.rows[0].cells[0].textValue == "P01" &&
        result.dataset.rows[5].cells[1].HasCategoryValue() &&
        result.dataset.rows[9].cells[3].IntegerValue() == 148,
        "mixed payloads preserve source values and ordering");
    Require(DataModel::FormatDatasetCell(result.dataset.columns[1],
            result.dataset.rows[0].cells[1]) == "Treatment" &&
        DataModel::FormatDatasetCell(result.dataset.columns[1],
            result.dataset.rows[5].cells[1]) == "Control" &&
        result.dataset.rows[0].cells[1].textValue == "category.1",
        "presentation resolves original category labels without replacing stable IDs");
    const auto inspection = DataModel::FormatDatasetInspection(result.dataset);
    Require(inspection.find("Treatment") != std::string::npos &&
        inspection.find("category.1") == std::string::npos,
        "shared Dataset inspection never leaks internal category IDs");

    const auto clinical = BuildTypedDataset(Parse(
        "PatientID,Group,Age,BMI,Glucose,SystolicBP,ExerciseHours\n"
        "P01,A,45,22.5,90,120,4\nP02,B,52,27.1,110,135,2\n"
        "P03,A,38,21.8,88,118,5"), {HeaderMode::FirstRowHeader});
    Require(clinical.Succeeded() && clinical.dataset.columns.size() == 7 &&
        clinical.dataset.columns[0].displayName == "PatientID" &&
        clinical.dataset.columns[5].displayName == "SystolicBP" &&
        clinical.dataset.columns[6].displayName == "ExerciseHours",
        "PR116 clinical fixture preserves complete original CSV headers");

    const auto patients = BuildTypedDataset(Parse(
        "ID,Age,Group\nP01,45,A\nP02,52,B\nP03,38,A"),
        {HeaderMode::FirstRowHeader});
    const auto measurements = BuildTypedDataset(Parse(
        "ID,Date,Value\nP01,2026-01-01,10\nP01,2026-01-02,11\n"
        "P02,2026-01-01,12\nP03,2026-01-01,13"),
        {HeaderMode::FirstRowHeader});
    Require(patients.Succeeded() && measurements.Succeeded() &&
        patients.dataset.columns[0].displayName == "ID" &&
        patients.dataset.columns[1].displayName == "Age" &&
        patients.dataset.columns[2].displayName == "Group" &&
        measurements.dataset.columns[0].displayName == "ID" &&
        measurements.dataset.columns[1].displayName == "Date" &&
        measurements.dataset.columns[2].displayName == "Value",
        "Patients and Measurements headers remain complete UTF-8 strings");
    Require(patients.dataset.columns[0].valueType ==
            DataModel::DatasetValueType::Textual &&
        measurements.dataset.columns[0].valueType ==
            DataModel::DatasetValueType::Textual,
        "unique and repeated textual ID columns share textual physical type");

    const std::string multilingualCsv =
        "\xE7\x97\x85\xE6\x82\xA3\xE7\xB7\xA8\xE8\x99\x9F"
        ",Age \xE5\xB9\xB4\xE9\xBD\xA1,Age \xE5\xB9\xB4\xE9\xBD\xA1"
        "\nP01,45,46\nP02,52,53";
    const auto multilingual = BuildTypedDataset(Parse(multilingualCsv),
        {HeaderMode::FirstRowHeader});
    Require(multilingual.Succeeded() &&
        multilingual.dataset.columns[0].displayName ==
            "\xE7\x97\x85\xE6\x82\xA3\xE7\xB7\xA8\xE8\x99\x9F" &&
        multilingual.dataset.columns[1].displayName ==
            "Age \xE5\xB9\xB4\xE9\xBD\xA1" &&
        multilingual.dataset.columns[2].displayName ==
            "Age \xE5\xB9\xB4\xE9\xBD\xA1" &&
        multilingual.dataset.columns[1].id != multilingual.dataset.columns[2].id,
        "Traditional Chinese, mixed-language, and duplicate display names are lossless while IDs stay distinct");
    Require(DataModel::FormatDatasetCell(clinical.dataset.columns[1],
            clinical.dataset.rows[0].cells[1]) == "A" &&
        DataModel::FormatDatasetCell(clinical.dataset.columns[1],
            clinical.dataset.rows[1].cells[1]) == "B",
        "PR116 clinical fixture presents A/B instead of internal category IDs");

    const auto missing = BuildTypedDataset(Parse(
        "ID,Group,Value,Zero\n001,A,NA,0\n002,A,NULL,0\n003,B,,0"), options);
    Require(missing.Succeeded() &&
        missing.dataset.columns[0].valueType ==
            DataModel::DatasetValueType::Textual &&
        missing.missingValueCounts[2] == 3 &&
        missing.dataset.rows[0].cells[3].IntegerValue().has_value() &&
        missing.dataset.rows[0].cells[3].IntegerValue() == 0,
        "leading-zero IDs stay text and missing tokens remain distinct from zero");

    TypedImportOptions forced;
    forced.headerMode = HeaderMode::FirstRowHeader;
    forced.columnTypes = {ImportColumnType::Numeric, ImportColumnType::Auto,
        ImportColumnType::Auto, ImportColumnType::Auto};
    const auto invalidOverride = BuildTypedDataset(Parse(bloodPressure), forced);
    Require(invalidOverride.error.code == ImportErrorCode::InvalidNumber &&
        invalidOverride.error.row == 2 && invalidOverride.error.column == 1,
        "incompatible explicit numeric override fails with source location");

    const auto quoted = BuildTypedDataset(Parse(
        "Name,Note,Value\n\"Doe, Jane\",\"said \"\"ok\"\"\",1\nA,x,2"),
        {HeaderMode::FirstRowHeader});
    Require(quoted.Succeeded() &&
        quoted.dataset.rows[0].cells[0].textValue == "Doe, Jane" &&
        quoted.dataset.rows[0].cells[1].textValue == "said \"ok\"",
        "quoted commas and escaped quotation marks survive typed import");

    const auto ragged = BuildTypedDataset(Parse("A,B\n1,2\n3"),
        {HeaderMode::FirstRowHeader});
    Require(!ragged.Succeeded() && ragged.error.row == 3,
        "malformed row width fails instead of silently filling or truncating");

    const auto blankRow = BuildTypedDataset(Parse(
        "Value,Group\n1,A\n,\n2,A"), {HeaderMode::FirstRowHeader});
    Require(blankRow.Succeeded() && blankRow.dataset.rows.size() == 3 &&
        blankRow.dataset.rows[1].cells[0].status ==
            DataModel::DatasetCellStatus::Missing &&
        blankRow.dataset.rows[1].cells[1].status ==
            DataModel::DatasetCellStatus::Missing,
        "an all-missing logical record is preserved rather than silently deleted");

    auto replacement = result.dataset;
    replacement.rows[0].cells[2] = DataModel::DatasetCell::Integer(151);
    Require(CheckDatasetReplacementCompatibility(result.dataset, replacement) ==
            DatasetReplacementCompatibility::Compatible,
        "same stable column identities and types permit transactional replacement");
    replacement.columns[0].displayName = "Renamed ID";
    Require(CheckDatasetReplacementCompatibility(result.dataset, replacement) ==
            DatasetReplacementCompatibility::Compatible,
        "display names are presentation metadata rather than replacement identity");
    replacement.columns[0].id = "unrelated.id";
    Require(CheckDatasetReplacementCompatibility(result.dataset, replacement) ==
            DatasetReplacementCompatibility::ColumnIdentityChanged,
        "matching shape/display cannot substitute for stable column identity");
    replacement = result.dataset;
    replacement.columns[0].valueType = DataModel::DatasetValueType::Numeric;
    Require(CheckDatasetReplacementCompatibility(result.dataset, replacement) ==
            DatasetReplacementCompatibility::InvalidDataset ||
        CheckDatasetReplacementCompatibility(result.dataset, replacement) ==
            DatasetReplacementCompatibility::ColumnTypeChanged,
        "incompatible replacement type is rejected without mutation");
}
}

int main(int argc,char** argv)
{
    if(argc==2){
        std::ifstream file(std::filesystem::path(argv[1]),std::ios::ate|std::ios::binary);
        Require(bool(file),"Benchmark file");
        size_t bytes=size_t(file.tellg());file.seekg(0);
        auto parsed=ParseDatasetStream(file,bytes,DelimiterMode::Auto);
        Require(parsed.Succeeded(),"Stream parse");
        auto built=BuildTypedDataset(parsed.table,{HeaderMode::FirstRowHeader});
        const auto& data=built.dataset;
        Require(built.Succeeded()&&data.rows.size()==100000,"Count");
        uint32_t seed=17;
        for(size_t i=0;i<data.rows.size();++i){
            auto& row=data.rows[i];Require(row.stableId==i+1,"Row ID");
            if(data.columns.size()==32){
                for(auto& cell:row.cells){
                    seed=seed*1664525u+1013904223u;
                    Require(cell.IntegerValue()==seed,"LCG integer mismatch");
                }
            }else{
                auto label=std::to_string(i);
                auto width=(bytes-16)/100000+(i<(bytes-16)%100000);
                Require(row.cells[0].textValue==std::string(8-label.size(),'0')+label&&
                    row.cells[2].IntegerValue()==9007199254740993LL+i&&
                    row.cells[1].textValue=="x"+std::string(6-label.size(),'0')+label+std::string(width-35,'a'),"Mixed row");
            }
        }
        std::cout<<bytes<<","<<data.rows.size()<<","<<data.columns.size()<<",exact"<<std::endl;
        return 0;
    }
    {
        std::string text="\xef\xbb\xbfid\tlabel\tvalue\r\n001\t\""+std::string(262120,'a')+"\"\"\xe4\xb8\xad\r\n\xe6\x96\x87\"\t9007199254740993\r\n002\t\"\"\t1\r\n003\t\t2";
        std::istringstream file(text);
        auto parsed=ParseDatasetStream(file,text.size(),DelimiterMode::Auto);
        Require(parsed.Succeeded()&&parsed.table.rows==Parse(text,DelimiterMode::Tab).rows,"Chunked TSV quoted CRLF");
        TypedImportOptions opt;opt.headerMode=HeaderMode::FirstRowHeader;
        auto out=BuildTypedDataset(parsed.table,opt);
        Require(out.Succeeded()&&out.dataset.rows[0].cells[2].IntegerValue()==9007199254740993LL&&
            out.dataset.rows[0].cells[0].textValue=="001"&&out.missingValueCounts[1]==1&&
            out.dataset.rows[1].cells[1].status!=DataModel::DatasetCellStatus::Missing,"Explicit empty vs missing");
        PackedImport compact;
        std::istringstream packedInput(text);
        Require(ParsePacked(packedInput,text.size(),DelimiterMode::Auto,compact).Succeeded(),"packed TSV");
        auto typed=BuildPacked(compact,opt);
        Require(typed.Succeeded()&&typed.dataset.rows[0].cells[1].textValue==out.dataset.rows[0].cells[1].textValue&&
            typed.dataset.rows[0].cells[2].IntegerValue()==9007199254740993LL&&typed.missingValueCounts==out.missingValueCounts,
            "packed quoted chunk boundary and exact integer");
        std::istringstream again(text);
        bool stop=false;
        ParseControl ctl{[&]{return stop;},[&](auto,auto){stop=true;}};
        auto aborted=ParseDatasetStream(again,text.size(),DelimiterMode::Auto,&ctl);
        Require(aborted.error.code==ParseErrorCode::Cancelled&&aborted.table.rows.empty(),"Discard on cancellation");
    }
    {
        TypedImportOptions options;
        options.columnTypes={ImportColumnType::Int64,ImportColumnType::Boolean};
        const auto exact=BuildTypedDataset(Parse("9007199254740993,true\n-9223372036854775808,false"),options);
        Require(exact.dataset.IsValid(),"exact integer/boolean import is valid");
        Require(exact.dataset.rows[0].cells[0].IntegerValue()==9007199254740993LL,
            "integer import never rounds through double");
        Require(exact.dataset.rows[1].cells[0].IntegerValue()==(std::numeric_limits<std::int64_t>::min)(),
            "minimum signed integer survives import");
        Require(exact.dataset.rows[1].cells[1].BooleanValue()==false,"false is valid, not missing");
        const auto overflow=BuildTypedDataset(Parse("9223372036854775808,true"),options);
        Require(!overflow.Succeeded(),"overflow rejected");
        const auto inferred=BuildTypedDataset(Parse("9007199254740993\n9007199254740995"),{});
        Require(inferred.Succeeded() && inferred.dataset.rows[1].cells[0].IntegerValue()==9007199254740995LL,
            "auto inference preserves large integers");
        const auto mixed=BuildTypedDataset(Parse("9007199254740993\n1.5"),{});
        Require(mixed.Succeeded() && mixed.dataset.rows[0].cells[0].HasTextValue(),
            "mixed large integer/decimal stays lossless text");
    }
    {
        const auto table=Parse("ID,Leading,Age,Fraction,Flag,Date,Group\n1,001,20,1.5,TRUE,2025-06-20,A\n2,001,NA,2.5,false,2025-06-20,A\n3,002,30,3.5,NULL,2025-06-21,B");
        TypedImportOptions options;options.headerMode=HeaderMode::FirstRowHeader;
        const auto inferred=BuildTypedDataset(table,options);Require(inferred.Succeeded(),"new inference fixture imports");
        using T=DataModel::DatasetValueType;
        const std::vector<T> expected{T::Int64,T::Textual,T::Int64,T::Numeric,T::Boolean,T::Textual,T::Categorical};
        for(std::size_t i=0;i<expected.size();++i)Require(inferred.dataset.columns[i].valueType==expected[i],"content-based exact inference");
        Require(inferred.dataset.rows[0].cells[1].textValue=="001","repeated leading-zero IDs stay text");
        Require(inferred.dataset.rows[1].cells[2].status==DataModel::DatasetCellStatus::Missing,"missing remains distinct from zero");
        Require(inferred.dataset.rows[1].cells[4].BooleanValue()==false,"false remains valid");
        auto renamed=table;renamed.rows[0][3]="PatientID";
        Require(BuildTypedDataset(renamed,options).dataset.columns[3].valueType==T::Numeric,"header cannot force conversion");
        options.cancelled=[]{return true;};
        Require(BuildTypedDataset(table,options).error.code==ImportErrorCode::Cancelled,"cancel fails closed");
        DataImport::ParseControl stop;stop.cancelled=[]{return true;};
        Require(DataImport::ParseDelimitedText("a,b\n1,2",DelimiterMode::Auto,{},&stop).error.code==ParseErrorCode::Cancelled,"parse cancellation is explicit");
        ParsedTable many;many.columnCount=1;
        for(int row=0;row<1024;++row)many.rows.push_back({std::to_string(row)});
        bool requested=false;TypedImportOptions interrupted;
        interrupted.cancelled=[&]{return requested;};
        interrupted.progress=[&](std::size_t done,std::size_t){if(done>=256)requested=true;};
        const auto aborted=BuildTypedDataset(many,interrupted);
        Require(aborted.error.code==ImportErrorCode::Cancelled && aborted.dataset.rows.empty(),"in-flight cancellation does not publish partially constructed rows");
        Require(many.rows.size()==1024 && many.rows.back()[0]=="1023","cancellation does not mutate parsed input");
        std::string largeCsv;for(int row=0;row<1024;++row)largeCsv+="123456789,abcdefgh\n";
        bool stopParse=false;ParseControl parsing;
        parsing.cancelled=[&]{return stopParse;};
        parsing.progress=[&](std::size_t done,std::size_t){if(done>=4096)stopParse=true;};
        const auto parseAborted=ParseDelimitedText(largeCsv,DelimiterMode::Comma,{},&parsing);
        Require(parseAborted.error.code==ParseErrorCode::Cancelled && parseAborted.table.rows.empty(),"in-flight parser cancellation discards partial table");
    }
    {
        std::string input="id,flag,label,real\n";
        for(int i=0;i<513;++i) input+=std::to_string(18014398509482128LL+i)+",true,G1,1.5\n";
        PackedImport p;std::istringstream stream(input);
        auto probe=ParsePacked(stream,input.size(),DelimiterMode::Auto,p);
        Require(probe.Succeeded()&&probe.table.rows.size()==32&&p.rows.size()==514,"bounded header");
        TypedImportOptions o;o.headerMode=HeaderMode::FirstRowHeader;
        auto r=BuildPacked(p,o);
        Require(r.Succeeded()&&r.dataset.rows[0].cells[0].IntegerValue()==18014398509482128LL&&
                r.dataset.rows[1].cells[0].IntegerValue()==18014398509482129LL,"RowID and nonrepresentable neighbour");
        bool stop=false;o.progress=[&](size_t n,size_t){stop=n>=256;};o.cancelled=[&]{return stop;};
        auto cancelled=BuildPacked(p,o);
        Require(!cancelled.Succeeded()&&cancelled.dataset.rows.empty(),"atomic typed cancellation");
        std::istringstream broken("1,\"abc");
        Require(!ParsePacked(broken,6,DelimiterMode::Auto,p).Succeeded()&&p.rows.size()==514,"failed parse preserves destination");
    }
    TestHeaderAndModes();
    TestHeaderSuggestion();
    TestNumericContract();
    TestRowsAndErrors();
    TestExplicitXContracts();
    TestCapacity();
    TestRuntimeClosureImportMapping();
    TestTypedMultiColumnImport();
    TestMixedTypedDatasetImport();
    std::cout << "DataImportModelTests: PASS\n";
    return EXIT_SUCCESS;
}
