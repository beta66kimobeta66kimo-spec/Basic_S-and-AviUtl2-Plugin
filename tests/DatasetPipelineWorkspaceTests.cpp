#include "DatasetPipelineWorkspace.h"
#include "DelimitedTextParser.h"

#include <cassert>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>

#undef assert
#define assert(expression) Require((expression), #expression)

namespace
{
using namespace DataModel;
constexpr char kNote[] = "\xE5\x82\x99\xE8\xA8\xBB";
constexpr char kQuotedWord[] = "\xE5\xBC\x95\xE7\x94\xA8";

void Require(bool condition, const char* expression)
{
    if (!condition) throw std::runtime_error(expression);
}

TypedDataset Fixture()
{
    TypedDataset dataset;
    dataset.sourceId = "sales";
    dataset.columns = {
        {"year", "Year", DatasetColumnRole::IndependentVariable,
            DatasetValueType::Numeric},
        {"sales", "Sales", DatasetColumnRole::DependentVariable,
            DatasetValueType::Numeric},
        {"note", kNote, DatasetColumnRole::Value,
            DatasetValueType::Textual}};
    dataset.rows = {
        {11, {DatasetCell::Finite(2024), DatasetCell::Finite(120),
            DatasetCell::Text("a,b")}},
        {12, {DatasetCell::Finite(2024), DatasetCell::Finite(95),
            DatasetCell::Text(std::string{"\""} + kQuotedWord + "\"")}},
        {13, {DatasetCell::Finite(2024), DatasetCell::Finite(80),
            DatasetCell::Text("line1\nline2")}},
        {14, {DatasetCell::Finite(2025), DatasetCell::Finite(150),
            DatasetCell::Text("")}},
        {15, {DatasetCell::Finite(2025), DatasetCell::Finite(110),
            DatasetCell::Missing()}}};
    return dataset;
}

void TestStageResolutionComparisonAndHistory()
{
    const auto dataset = Fixture();
    DatasetOperationSpecification operation{"center.sales",
        DerivedColumnOperationKind::MeanCenter, {"sales"}, 0.0,
        MissingValuePolicy::Exclude, "sales.centered", "Centered Sales",
        std::nullopt};
    DatasetFilterSpecification filter{"sales",
        DatasetFilterComparison::GreaterOrEqual, DatasetCell::Finite(95)};
    DatasetGroupingSpecification grouping{"year", "sales",
        DatasetAggregationKind::Mean, false};
    DatasetChartMapping mapping;
    mapping.mode = DatasetChartMappingMode::Explicit;
    mapping.source = DatasetChartSource::GroupedAggregated;
    mapping.xColumnId = "year";
    mapping.yColumnId = "analysis.aggregate.2.sales";

    const auto derived = ResolveDatasetPipelineStage(dataset, filter, grouping,
        {operation}, mapping, DatasetPipelineStageKind::Derived);
    assert(derived.IsReady() && derived.dataset.columns.size() == 4 &&
        derived.dataset.rows.size() == 5);
    const auto filtered = ResolveDatasetPipelineStage(dataset, filter, grouping,
        {operation}, mapping, DatasetPipelineStageKind::Filtered);
    assert(filtered.IsReady() && filtered.dataset.rows.size() == 4);
    const auto grouped = ResolveDatasetPipelineStage(dataset, filter, grouping,
        {operation}, mapping, DatasetPipelineStageKind::GroupedAggregated);
    assert(grouped.IsReady() && grouped.dataset.rows.size() == 2 &&
        grouped.provenance[0].sourceRowIds.size() == 2 &&
        std::fabs(grouped.dataset.rows[0].cells[1].value - 107.5) < 1e-12 &&
        std::fabs(grouped.dataset.rows[1].cells[1].value - 130.0) < 1e-12);

    const auto originalDerived = CompareDatasetPipelineStages(dataset, filter,
        grouping, {operation}, mapping, DatasetPipelineStageKind::Original,
        DatasetPipelineStageKind::Derived);
    assert(originalDerived.IsReady() && originalDerived.beforeRows == 5 &&
        originalDerived.afterRows == 5 &&
        originalDerived.addedColumnIds ==
            std::vector<std::string>{"sales.centered"} &&
        originalDerived.matchedRows == 5);
    const auto originalFiltered = CompareDatasetPipelineStages(dataset, filter,
        grouping, {operation}, mapping, DatasetPipelineStageKind::Original,
        DatasetPipelineStageKind::Filtered);
    assert(originalFiltered.IsReady() && originalFiltered.matchedRows == 4 &&
        originalFiltered.removedRows == 1);
    const auto filteredGrouped = CompareDatasetPipelineStages(dataset, filter,
        grouping, {operation}, mapping, DatasetPipelineStageKind::Filtered,
        DatasetPipelineStageKind::GroupedAggregated);
    assert(filteredGrouped.IsReady() &&
        filteredGrouped.oneToOneComparisonUnavailable &&
        filteredGrouped.aggregateLevelComparison &&
        !filteredGrouped.diagnostic.empty());

    const auto history = BuildDatasetAnalysisOperations(dataset, filter,
        grouping, {operation}, mapping);
    assert(history.size() == 6);
    assert(history[0].kind == DatasetAnalysisOperationKind::Source);
    assert(history[1].kind == DatasetAnalysisOperationKind::Derived &&
        history[1].inputColumnIds == std::vector<std::string>{"sales"} &&
        history[1].outputColumnIds ==
            std::vector<std::string>{"sales.centered"});
    assert(history[2].kind == DatasetAnalysisOperationKind::Filter &&
        history[3].kind == DatasetAnalysisOperationKind::Group &&
        history[4].kind == DatasetAnalysisOperationKind::Aggregate &&
        history[5].kind == DatasetAnalysisOperationKind::ChartMapping);

    auto invalid = operation;
    invalid.inputColumnIds = {"missing"};
    const auto invalidHistory = BuildDatasetAnalysisOperations(dataset, filter,
        grouping, {invalid}, mapping);
    assert(!invalidHistory[1].valid && !invalidHistory[1].diagnostic.empty());

    const auto groupedMapping = CompareDatasetPipelineStages(dataset, filter,
        grouping, {operation}, mapping,
        DatasetPipelineStageKind::GroupedAggregated,
        DatasetPipelineStageKind::ChartMapping);
    assert(groupedMapping.IsReady() && groupedMapping.aggregateLevelComparison &&
        !groupedMapping.oneToOneComparisonUnavailable &&
        groupedMapping.matchedRows == 2 && groupedMapping.changedCells.empty() &&
        groupedMapping.beforeAggregateRows.size() == 2 &&
        groupedMapping.beforeAggregateRows[0].sourceObservationCount == 2 &&
        groupedMapping.afterAggregateRows.size() == 2);

    DatasetChartMapping originalMapping = mapping;
    originalMapping.source = DatasetChartSource::Original;
    originalMapping.xColumnId = "year";
    originalMapping.yColumnId = "sales";
    const auto inactiveHistory = BuildDatasetAnalysisOperations(dataset,
        filter, grouping, {operation}, originalMapping);
    assert(!inactiveHistory[1].active && !inactiveHistory[2].active &&
        !inactiveHistory[3].active && !inactiveHistory[4].active &&
        inactiveHistory.back().active);

    const auto before = dataset;
    (void)CompareDatasetPipelineStages(dataset, filter, grouping, {operation},
        mapping, DatasetPipelineStageKind::Original,
        DatasetPipelineStageKind::Filtered, 0);
    assert(dataset == before);
}

void TestDelimitedSerializationAndSafeWrite()
{
    auto dataset = Fixture();
    dataset.columns.push_back({"state", "State", DatasetColumnRole::Value,
        DatasetValueType::Textual});
    dataset.columns.push_back({"zero", "Zero", DatasetColumnRole::Value,
        DatasetValueType::Numeric});
    for (std::size_t row = 0; row < dataset.rows.size(); ++row)
    {
        DatasetCell value;
        if (row == 0) value = DatasetCell::Missing();
        else if (row == 1) value.status = DatasetCellStatus::DoesNotExist;
        else if (row == 2) value = DatasetCell::Text("value");
        else if (row == 3) value = DatasetCell::Text("");
        else value = DatasetCell::Text("0");
        dataset.rows[row].cells.push_back(value);
        auto numeric = DatasetCell::Finite(0.0);
        if (row == 1) numeric.status = DatasetCellStatus::Undefined;
        dataset.rows[row].cells.push_back(numeric);
    }
    DatasetDelimitedExportOptions csv;
    std::string bytes;
    const auto encoded = SerializeDatasetDelimited(dataset, csv, bytes);
    assert(encoded.IsSuccess());
    assert(bytes.rfind(std::string{"Year,Sales,"} + kNote +
        ",State,Zero\r\n", 0) == 0);
    assert(bytes.find("\"a,b\"") != std::string::npos);
    assert(bytes.find(std::string{"\"\"\""} + kQuotedWord + "\"\"\"") !=
        std::string::npos);
    assert(bytes.find("\"line1\nline2\"") != std::string::npos);
    assert(bytes.find("<missing>") != std::string::npos &&
        bytes.find("<undefined>") != std::string::npos &&
        bytes.find("<absent>") != std::string::npos);
    assert(bytes.find(",\"\",0\r\n") != std::string::npos);
    const auto parsed = DataImport::ParseDelimitedText(bytes,
        DataImport::DelimiterMode::Comma);
    assert(parsed.Succeeded() && parsed.table.rows.size() == 6 &&
        parsed.table.rows[1][2] == "a,b" &&
        parsed.table.rows[3][2] == "line1\nline2");

    DatasetDelimitedExportOptions tsv;
    tsv.format = DatasetDelimitedFormat::Tsv;
    tsv.includeUtf8Bom = true;
    assert(SerializeDatasetDelimited(dataset, tsv, bytes).IsSuccess() &&
        bytes.size() > 3 && static_cast<unsigned char>(bytes[0]) == 0xEF &&
        bytes.find('\t') != std::string::npos);

    const auto directory = std::filesystem::temp_directory_path() /
        "BasicS_PR105_pipeline_tests";
    std::error_code error;
    std::filesystem::create_directories(directory, error);
    const auto destination = directory / "analysis.csv";
    std::filesystem::remove(destination, error);
    assert(WriteDatasetDelimitedFile(dataset, csv, destination, false).
        IsSuccess());
    std::ifstream input(destination, std::ios::binary);
    std::string written((std::istreambuf_iterator<char>(input)), {});
    input.close();
    assert(written.find("Year,Sales") == 0);
    assert(WriteDatasetDelimitedFile(dataset, csv, destination, false).status ==
        DatasetDelimitedExportStatus::DestinationExists);
    assert(WriteDatasetDelimitedFile(dataset, tsv, destination, true).
        IsSuccess());
    for (const auto& entry : std::filesystem::directory_iterator(directory))
        assert(entry.path() == destination);
    std::filesystem::remove(destination, error);
    std::filesystem::remove(directory, error);
}

void TestGroupedExportAndFailureContracts()
{
    const auto dataset = Fixture();
    DatasetGroupingSpecification meanGrouping{"year", "sales",
        DatasetAggregationKind::Mean, false};
    DatasetChartMapping mapping;
    mapping.mode = DatasetChartMappingMode::Explicit;
    mapping.source = DatasetChartSource::GroupedAggregated;
    mapping.xColumnId = "year";
    mapping.yColumnId = "analysis.aggregate.2.sales";
    const auto mean = ResolveDatasetPipelineStage(dataset, std::nullopt,
        meanGrouping, {}, mapping,
        DatasetPipelineStageKind::GroupedAggregated);
    assert(mean.IsReady() && mean.dataset.rows.size() == 2 &&
        std::fabs(mean.dataset.rows[0].cells[1].value -
            (295.0 / 3.0)) < 1e-12 &&
        std::fabs(mean.dataset.rows[1].cells[1].value - 130.0) < 1e-12 &&
        mean.provenance[0].sourceRowIds ==
            std::vector<std::uint64_t>({11, 12, 13}));
    std::string bytes;
    DatasetDelimitedExportOptions options;
    assert(SerializeDatasetDelimited(mean.dataset, options, bytes).IsSuccess());
    assert(bytes.find("98.333333333333329") != std::string::npos &&
        bytes.find("130") != std::string::npos);

    DatasetGroupingSpecification sumGrouping = meanGrouping;
    sumGrouping.aggregation = DatasetAggregationKind::Sum;
    mapping.yColumnId = "analysis.aggregate.1.sales";
    const auto sum = ResolveDatasetPipelineStage(dataset, std::nullopt,
        sumGrouping, {}, mapping,
        DatasetPipelineStageKind::GroupedAggregated);
    assert(sum.IsReady() && sum.dataset.rows[0].cells[1].value == 295.0 &&
        sum.dataset.rows[1].cells[1].value == 260.0);

    auto invalidOptions = options;
    invalidOptions.undefinedToken = invalidOptions.missingToken;
    assert(SerializeDatasetDelimited(dataset, invalidOptions, bytes).status ==
        DatasetDelimitedExportStatus::InvalidOptions);
    assert(WriteDatasetDelimitedFile(dataset, options,
        std::filesystem::temp_directory_path(), true).status ==
        DatasetDelimitedExportStatus::IoError);

    DatasetChartMapping invalidMapping = mapping;
    invalidMapping.yColumnId = "missing";
    const auto invalid = ResolveDatasetPipelineStage(dataset, std::nullopt,
        sumGrouping, {}, invalidMapping,
        DatasetPipelineStageKind::ChartMapping);
    assert(!invalid.IsReady() && !invalid.diagnostic.empty());
}
}

int main()
{
    try
    {
        TestStageResolutionComparisonAndHistory();
        TestDelimitedSerializationAndSafeWrite();
        TestGroupedExportAndFailureContracts();
        {
            DataModel::TypedDataset exact;
            exact.columns={{"integer","Integer",DataModel::DatasetColumnRole::Value,DataModel::DatasetValueType::Int64},
                {"flag","Flag",DataModel::DatasetColumnRole::Value,DataModel::DatasetValueType::Boolean}};
            exact.rows={{1,{DataModel::DatasetCell::Integer(9007199254740993LL),DataModel::DatasetCell::Boolean(false)}}};
            std::string bytes;
            assert(DataModel::SerializeDatasetDelimited(exact,{},bytes).IsSuccess());
            assert(bytes.find("9007199254740993,false")!=std::string::npos);
            DataModel::DatasetDelimitedExportOptions clipboard;
            clipboard.format=DataModel::DatasetDelimitedFormat::Tsv;clipboard.includeHeaders=false;
            assert(DataModel::SerializeDatasetDelimited(exact,clipboard,bytes).IsSuccess());
            assert(bytes=="9007199254740993\tfalse\r\n");
            exact.rows[0].cells[0]=DataModel::DatasetCell::Invalid("raw");
            const auto refused=DataModel::SerializeDatasetDelimited(exact,{},bytes);
            assert(!refused.IsSuccess() && !refused.diagnostic.empty() && bytes.empty());
        }
        std::cout << "DatasetPipelineWorkspaceTests passed\n";
    }
    catch (const std::exception& error)
    {
        std::cerr << "DatasetPipelineWorkspaceTests failed: " << error.what()
            << '\n';
        return 1;
    }
}
