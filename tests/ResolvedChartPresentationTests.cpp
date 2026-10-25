#include "ResolvedChartPresentation.h"
#include "DatasetPipelineInspection.h"

#include <cstdlib>
#include <cmath>
#include <iostream>

namespace
{
using namespace DataModel;
void Require(bool value, const char* message)
{
    if (value) return;
    std::cerr << "FAILED: " << message << '\n'; std::exit(1);
}

TypedDataset Fixture(bool ordinal = false)
{
    TypedDataset result;
    result.sourceId = "dataset.one";
    result.columns = {
        {"category", "Quarter", DatasetColumnRole::Value,
            ordinal ? DatasetValueType::Ordinal : DatasetValueType::Categorical,
            std::nullopt, {{"q1", "Q1"}, {"q2", "Q2"}, {"q3", "Q3"}}},
        {"sales", "Sales", DatasetColumnRole::DependentVariable,
            DatasetValueType::Numeric, std::string{"USD"}},
        {"cost", "Cost", DatasetColumnRole::Value,
            DatasetValueType::Numeric, std::string{"USD"}}};
    result.rows = {
        {10, {DatasetCell::Category("q1"), DatasetCell::Finite(0.0),
            DatasetCell::Finite(4.0)}},
        {11, {DatasetCell::Category("q3"), DatasetCell::Finite(8.0),
            DatasetCell::Missing()}},
        {12, {DatasetCell::Missing(), DatasetCell::Finite(2.0),
            DatasetCell::Finite(3.0)}}};
    Require(result.IsValid(), "fixture valid"); return result;
}

DatasetChartMapping Mapping()
{
    DatasetChartMapping result;
    result.mode = DatasetChartMappingMode::Explicit;
    result.yColumnId = "sales";
    result.additionalValueColumnIds = {"cost"};
    result.categoryColumnId = "category";
    return result;
}

void TestAlignmentIdentityAndMissingStates()
{
    const auto dataset = Fixture(true);
    const auto before = dataset;
    const auto presentation = ResolveChartPresentation(
        dataset, Mapping(), std::string{"resource.a"});
    Require(presentation.IsReady() && dataset == before,
        "resolution is pure");
    Require(presentation.series.size() == 2 &&
        presentation.series[0].sourceColumnId == "sales" &&
        presentation.series[1].sourceColumnId == "cost",
        "value selection order defines series order");
    Require(presentation.categories.size() == 3 &&
        presentation.categories[0].sourceCategoryId == "q1" &&
        presentation.categories[2].ordinalIndex == 2,
        "ordinal identity and order preserved");
    Require(presentation.series[0].alignedValues[0].status ==
            ResolvedChartValueStatus::Finite &&
        presentation.series[0].alignedValues[0].value == 0.0,
        "zero distinct from missing");
    Require(presentation.series[0].alignedValues[1].status ==
            ResolvedChartValueStatus::MissingObservation &&
        presentation.series[1].alignedValues[2].status ==
            ResolvedChartValueStatus::MissingValue,
        "missing observation and missing value distinct");
    Require(presentation.series[0].missingCategoryRowIds ==
            std::vector<std::uint64_t>{12} &&
        presentation.series[0].sourceResourceId == "resource.a" &&
        presentation.series[0].displayName == "Sales" &&
        presentation.series[0].unit == "USD",
        "identity and metadata preserved");
    Require(ResolveChartPresentation(dataset, Mapping(),
        std::string{"resource.a"}) == presentation,
        "reconstruction deterministic");

    auto independent = dataset; independent.sourceId = "dataset.two";
    const auto other = ResolveChartPresentation(independent, Mapping());
    Require(other.categories[0].displayLabel ==
            presentation.categories[0].displayLabel &&
        other.categories[0].stableIdentity !=
            presentation.categories[0].stableIdentity,
        "labels do not establish cross-Dataset identity");

    auto customMapping = Mapping();
    customMapping.legendMode = DatasetSemanticPresentationMode::Custom;
    customMapping.seriesLabelOverrides = {
        {"sales", "Revenue"}, {"cost", "Expense"}};
    const auto custom = ResolveChartPresentation(dataset, customMapping);
    Require(custom.IsReady() && custom.series[0].displayName == "Revenue" &&
        custom.series[1].displayName == "Expense",
        "custom legend names remain keyed by stable value-column identity");
    customMapping.seriesLabelOverrides.pop_back();
    Require(ResolveChartPresentation(dataset, customMapping).status ==
        ResolvedChartPresentationStatus::InvalidMapping,
        "incomplete custom legend settings fail closed");
}

void TestDuplicatesFailWithoutAggregation()
{
    auto dataset = Fixture();
    dataset.rows.push_back({13, {DatasetCell::Category("q1"),
        DatasetCell::Finite(5.0), DatasetCell::Finite(6.0)}});
    Require(dataset.IsValid(), "duplicate fixture structurally valid");
    const auto result = ResolveChartPresentation(dataset, Mapping());
    Require(result.status ==
            ResolvedChartPresentationStatus::DuplicateCategoryObservation &&
        result.series.empty(), "duplicates require explicit aggregation");
}

void TestLegacySingleSeriesParity()
{
    TypedDataset dataset;
    dataset.sourceId = "legacy.numeric";
    dataset.columns = {{"x", "X", DatasetColumnRole::IndependentVariable},
        {"y", "Y", DatasetColumnRole::DependentVariable}};
    dataset.rows = {{1, {DatasetCell::Finite(1), DatasetCell::Finite(4)}},
        {2, {DatasetCell::Finite(2), DatasetCell::Finite(5)}}};
    const auto mapping = ResolveAutomaticChartMapping(dataset);
    Require(mapping.has_value(), "legacy mapping resolves");
    const auto legacy = AdaptDatasetForChart(dataset, *mapping);
    const auto presentation = ResolveChartPresentation(dataset, *mapping);
    Require(legacy.IsReady() && presentation.IsReady() &&
        presentation.series.size() == 1 &&
        presentation.series[0].alignedValues.size() ==
            legacy.data->finitePointCount &&
        presentation.series[0].alignedValues[1].value ==
            legacy.data->segments[0].data.points[1].y,
        "legacy values and order preserved");
    auto unsupportedFormal = *mapping;
    unsupportedFormal.barLayoutMode = DatasetBarLayoutMode::Stacked;
    Require(AdaptDatasetForChart(dataset, unsupportedFormal).status ==
            DatasetChartAdaptationStatus::UnsupportedSemanticMapping,
        "legacy Formal transport rejects stacked Dataset presentation");
    unsupportedFormal.barLayoutMode = DatasetBarLayoutMode::Grouped;
    unsupportedFormal.histogramMode = DatasetHistogramMode::Frequency;
    Require(AdaptDatasetForChart(dataset, unsupportedFormal).status ==
            DatasetChartAdaptationStatus::UnsupportedSemanticMapping,
        "legacy Formal transport rejects histogram presentation explicitly");
}

void TestGroupingPartitionsDeterministically()
{
    TypedDataset dataset;
    dataset.sourceId = "grouped";
    dataset.columns = {
        {"category", "Quarter", DatasetColumnRole::Value,
            DatasetValueType::Ordinal, std::nullopt, {{"q1", "Q1"}, {"q2", "Q2"}}},
        {"group", "Region", DatasetColumnRole::Value,
            DatasetValueType::Categorical, std::nullopt, {{"east", "East"}, {"west", "West"}}},
        {"sales", "Sales", DatasetColumnRole::DependentVariable,
            DatasetValueType::Numeric, std::string{"USD"}}};
    dataset.rows = {
        {1, {DatasetCell::Category("q1"), DatasetCell::Category("west"), DatasetCell::Finite(3)}},
        {2, {DatasetCell::Category("q1"), DatasetCell::Category("east"), DatasetCell::Finite(1)}},
        {3, {DatasetCell::Category("q2"), DatasetCell::Category("east"), DatasetCell::Finite(2)}},
        {4, {DatasetCell::Category("q2"), DatasetCell::Missing(), DatasetCell::Finite(9)}}};
    DatasetChartMapping mapping;
    mapping.mode = DatasetChartMappingMode::Explicit;
    mapping.yColumnId = "sales";
    mapping.categoryColumnId = "category";
    mapping.seriesColumnId = "group";
    const auto result = ResolveChartPresentation(dataset, mapping);
    Require(result.IsReady() && result.series.size() == 2,
        "group partitioning resolves");
    Require(result.series[0].partitionValueId == "east" &&
        result.series[1].partitionValueId == "west",
        "declared category order defines series order");
    Require(result.series[0].alignedValues[1].value == 2 &&
        result.series[1].alignedValues[1].status ==
            ResolvedChartValueStatus::MissingObservation,
        "series remain independently aligned");
    Require(result.missingPartitionRowIds == std::vector<std::uint64_t>{4},
        "missing partition rows are reported once, not once per output series");
    Require(result.yUnitsCompatible && result.yAxisUnit == "USD" &&
        result.xAxisDisplayName == "Quarter",
        "compatible units and semantic axis metadata are derived");

    dataset.columns.push_back({"margin", "Margin", DatasetColumnRole::Value,
        DatasetValueType::Numeric, std::string{"percent"}});
    for (auto& row : dataset.rows) row.cells.push_back(DatasetCell::Finite(10));
    mapping.additionalValueColumnIds = {"margin"};
    const auto mixedUnits = ResolveChartPresentation(dataset, mapping);
    Require(mixedUnits.IsReady() && mixedUnits.series.size() == 4 &&
        !mixedUnits.yUnitsCompatible && !mixedUnits.yAxisUnit,
        "incompatible units are explicit and never mislabeled on one axis");

    Require(AdaptDatasetForChart(dataset, mapping).status ==
            DatasetChartAdaptationStatus::UnsupportedMultipleValueColumns,
        "legacy Formal flat transport explicitly rejects multiple values");
    mapping.additionalValueColumnIds.clear();
    Require(AdaptDatasetForChart(dataset, mapping).status ==
            DatasetChartAdaptationStatus::UnsupportedSemanticMapping,
        "legacy Formal flat transport explicitly rejects series/category semantics");
}

void TestParallelPresentationViews()
{
    const auto source = ResolveChartPresentation(Fixture(true), Mapping(),
        std::string{"resource.a"});
    Require(source.IsReady() && source.series.size() == 2,
        "parallel view fixture resolves");

    DatasetParallelPresentationSelection combined;
    Require(ResolveParallelChartPresentation(source, combined) == source,
        "combined view preserves the shared resolved presentation");

    DatasetParallelPresentationSelection comparison;
    comparison.mode = DatasetParallelPresentationMode::Comparison;
    Require(ResolveParallelChartPresentation(source, comparison) == source,
        "comparison view preserves deterministic series ordering");

    DatasetParallelPresentationSelection tabbed;
    tabbed.mode = DatasetParallelPresentationMode::Tabbed;
    tabbed.activeSeriesIdentity = source.series[1].stableSeriesIdentity;
    const auto selected = ResolveParallelChartPresentation(source, tabbed);
    Require(selected.IsReady() && selected.series.size() == 1 &&
        selected.series.front().stableSeriesIdentity ==
            source.series[1].stableSeriesIdentity &&
        selected.yAxisDisplayName == source.series[1].displayName,
        "tabbed view selects one stable series without mutating source");
    Require(source.series.size() == 2,
        "parallel presentation remains a pure derived view");

    tabbed.activeSeriesIdentity = "stale.series";
    Require(ResolveParallelChartPresentation(source, tabbed).status ==
            ResolvedChartPresentationStatus::InvalidMapping,
        "stale tab identity fails closed");
}

TypedDataset HistogramFixture()
{
    TypedDataset result;
    result.sourceId = "histogram";
    result.columns = {{"value", "Observation",
        DatasetColumnRole::DependentVariable, DatasetValueType::Numeric,
        std::string{"ms"}}};
    DatasetCell undefined;
    undefined.status = DatasetCellStatus::Undefined;
    result.rows = {
        {1, {DatasetCell::Finite(0.0)}},
        {2, {DatasetCell::Finite(0.5)}},
        {3, {DatasetCell::Finite(1.0)}},
        {4, {DatasetCell::Finite(3.0)}},
        {5, {DatasetCell::Finite(4.0)}},
        {6, {DatasetCell::Missing()}},
        {7, {undefined}}};
    Require(result.IsValid(), "histogram fixture valid");
    return result;
}

void TestHistogramSemantics()
{
    DatasetChartMapping mapping;
    mapping.mode = DatasetChartMappingMode::Explicit;
    mapping.yColumnId = "value";
    mapping.histogramMode = DatasetHistogramMode::Frequency;
    mapping.histogramEdges = {0.0, 1.0, 2.0, 4.0};
    const auto dataset = HistogramFixture();
    const auto frequency = ResolveChartPresentation(dataset, mapping);
    Require(frequency.IsReady() && frequency.categories.size() == 3 &&
        frequency.series.size() == 1,
        "histogram resolves to one explicit bin series");
    Require(frequency.series[0].alignedValues[0].value == 2.0 &&
        frequency.series[0].alignedValues[1].value == 1.0 &&
        frequency.series[0].alignedValues[2].value == 2.0,
        "histogram uses left-closed right-open bins with final bin closed");
    Require(frequency.series[0].alignedValues[0].sourceRowIds ==
            std::vector<std::uint64_t>({1, 2}) &&
        frequency.series[0].alignedValues[2].sourceRowIds ==
            std::vector<std::uint64_t>({4, 5}),
        "histogram preserves contributing observation identities");
    Require(frequency.xAxisDisplayName == "Observation" &&
        frequency.xAxisUnit == "ms" &&
        frequency.yAxisDisplayName == "Frequency",
        "histogram semantic axis metadata is explicit");

    mapping.histogramMode = DatasetHistogramMode::RelativeFrequency;
    const auto relative = ResolveChartPresentation(dataset, mapping);
    Require(relative.IsReady() &&
        std::abs(relative.series[0].alignedValues[0].value - 0.4) < 1e-12 &&
        std::abs(relative.series[0].alignedValues[1].value - 0.2) < 1e-12,
        "relative frequency divides by finite observation count");

    mapping.histogramMode = DatasetHistogramMode::Density;
    const auto density = ResolveChartPresentation(dataset, mapping);
    Require(density.IsReady() &&
        std::abs(density.series[0].alignedValues[0].value - 0.4) < 1e-12 &&
        std::abs(density.series[0].alignedValues[2].value - 0.2) < 1e-12,
        "density normalizes by observation count and unequal bin width");
    double integral = 0.0;
    for (std::size_t index = 0; index < 3; ++index)
        integral += density.series[0].alignedValues[index].value *
            (mapping.histogramEdges[index + 1] - mapping.histogramEdges[index]);
    Require(std::abs(integral - 1.0) < 1e-12,
        "density integrates to one");

    mapping.histogramEdges = {0.25, 1.0};
    Require(ResolveChartPresentation(dataset, mapping).status ==
            ResolvedChartPresentationStatus::InvalidMapping,
        "explicit edges cannot silently discard observations");
    mapping.histogramEdges = {0.0, 1.0, 1.0};
    Require(ResolveChartPresentation(dataset, mapping).status ==
            ResolvedChartPresentationStatus::InvalidMapping,
        "non-increasing edges fail closed");
    mapping.histogramEdges.clear(); mapping.histogramBinCount = 0;
    Require(ResolveChartPresentation(dataset, mapping).status ==
            ResolvedChartPresentationStatus::InvalidMapping,
        "invalid bin count fails before materialization");

    auto constant = dataset;
    constant.rows = {{1, {DatasetCell::Finite(2.0)}},
        {2, {DatasetCell::Finite(2.0)}}};
    mapping.histogramBinCount = 4;
    const auto constantResult = ResolveChartPresentation(constant, mapping);
    Require(constantResult.IsReady() && constantResult.categories.size() == 4,
        "constant observations receive a deterministic finite auto range");
    Require(ResolveChartPresentation(constant, mapping) == constantResult,
        "histogram reconstruction is deterministic");
    auto empty = dataset;
    empty.rows = {{1, {DatasetCell::Missing()}}};
    Require(empty.IsValid() && ResolveChartPresentation(empty, mapping).status ==
            ResolvedChartPresentationStatus::NoValueColumns,
        "histogram with no finite observations fails explicitly");
}

void TestDataTimeIsDistinctFromAnimationTime()
{
    TypedDataset dataset;
    dataset.sourceId = "temporal.contract";
    dataset.columns = {
        {"when", "When", DatasetColumnRole::IndependentVariable,
            DatasetValueType::Temporal},
        {"value", "Value", DatasetColumnRole::DependentVariable,
            DatasetValueType::Numeric}};
    dataset.rows = {
        {1, {DatasetCell::Temporal(100), DatasetCell::Finite(2.0)}},
        {2, {DatasetCell::Temporal(200), DatasetCell::Finite(4.0)}}};
    Require(dataset.IsValid(), "temporal fixture valid");
    DatasetChartMapping mapping;
    mapping.mode = DatasetChartMappingMode::Explicit;
    mapping.yColumnId = "value";
    mapping.timeColumnId = "when";
    const auto before = dataset;
    const auto result = ResolveChartPresentation(dataset, mapping);
    Require(result.status ==
            ResolvedChartPresentationStatus::UnsupportedTemporalMapping &&
        !result.diagnostic.empty() && dataset == before,
        "Data-Time fails explicitly until a typed temporal-axis projection exists");

    mapping.timeColumnId.clear();
    mapping.xColumnId = "when";
    Require(ResolveChartPresentation(dataset, mapping).status ==
            ResolvedChartPresentationStatus::InvalidMapping,
        "temporal values are not silently coerced into arbitrary numeric X");
}

void TestAxisDimensionIsNotAValueSeries()
{
    TypedDataset dataset;
    dataset.sourceId = "products.by.year";
    dataset.columns = {
        {"year", "Year", DatasetColumnRole::IndependentVariable,
            DatasetValueType::Numeric},
        {"product.a", "Product_A", DatasetColumnRole::DependentVariable,
            DatasetValueType::Numeric},
        {"product.b", "Product_B", DatasetColumnRole::Value,
            DatasetValueType::Numeric},
        {"product.c", "Product_C", DatasetColumnRole::Value,
            DatasetValueType::Numeric}};
    dataset.rows = {
        {1, {DatasetCell::Finite(2020), DatasetCell::Finite(120),
            DatasetCell::Finite(80), DatasetCell::Finite(60)}},
        {2, {DatasetCell::Finite(2021), DatasetCell::Finite(135),
            DatasetCell::Finite(95), DatasetCell::Finite(75)}},
        {3, {DatasetCell::Finite(2022), DatasetCell::Finite(150),
            DatasetCell::Finite(110), DatasetCell::Finite(90)}}};
    Require(dataset.IsValid(), "year/product fixture valid");

    DatasetChartMapping mapping;
    mapping.mode = DatasetChartMappingMode::Explicit;
    mapping.xColumnId = "year";
    mapping.yColumnId = "product.b";
    mapping.additionalValueColumnIds = {"product.a", "product.c"};
    const auto presentation = ResolveChartPresentation(dataset, mapping);
    Require(presentation.IsReady() && presentation.series.size() == 3,
        "reported explicit mapping produces exactly three value series");
    Require(presentation.series[0].sourceColumnId == "product.b" &&
        presentation.series[0].displayName == "Product_B" &&
        presentation.series[1].sourceColumnId == "product.a" &&
        presentation.series[1].displayName == "Product_A" &&
        presentation.series[2].sourceColumnId == "product.c" &&
        presentation.series[2].displayName == "Product_C",
        "primary and additional series retain explicit stable-ID order");
    Require(presentation.categories.size() == 3 &&
        presentation.categories[0].numericX == 2020 &&
        presentation.categories[2].numericX == 2022 &&
        presentation.series[0].alignedValues[1].value == 95 &&
        presentation.series[1].alignedValues[1].value == 135 &&
        presentation.series[2].alignedValues[1].value == 75,
        "Year supplies X positions while product columns supply Y values");

    mapping.additionalValueColumnIds.clear();
    const auto primaryOnly = ResolveChartPresentation(dataset, mapping);
    Require(primaryOnly.IsReady() && primaryOnly.series.size() == 1 &&
        primaryOnly.series.front().sourceColumnId == "product.b",
        "explicit mapping never selects remaining numeric columns implicitly");

    mapping.additionalValueColumnIds = {"product.b"};
    Require(ResolveChartPresentation(dataset, mapping).status ==
            ResolvedChartPresentationStatus::InvalidMapping,
        "primary value cannot be duplicated as an additional series");
    mapping.additionalValueColumnIds = {"year", "product.b"};
    const auto dimensionAsValue = ResolveChartPresentation(dataset, mapping);
    Require(dimensionAsValue.status ==
            ResolvedChartPresentationStatus::InvalidMapping &&
        dimensionAsValue.diagnostic ==
            "The X/category dimension cannot also be a Y/value series.",
        "axis dimension reuse fails closed with an explicit diagnostic");

    const auto validation = ValidateDatasetChartMapping(dataset, mapping);
    Require(validation.status ==
            DatasetChartMappingValidationStatus::ConflictingRoleSelection &&
        validation.conflictingColumnId == "year" &&
        validation.conflictingColumnDisplayName == "Year" &&
        validation.conflictingRoles.size() == 2 &&
        !validation.resolutionHint.empty(),
        "mapping conflict exposes column, incompatible roles and resolution");
}

void TestPipelineInspectionIsBoundedAndDerived()
{
    TypedDataset dataset;
    dataset.sourceId = "products.pipeline";
    dataset.columns = {
        {"year", "Year", DatasetColumnRole::IndependentVariable,
            DatasetValueType::Numeric},
        {"sales", "Sales", DatasetColumnRole::DependentVariable,
            DatasetValueType::Numeric},
        {"cost", "Cost", DatasetColumnRole::Value,
            DatasetValueType::Numeric}};
    dataset.rows = {
        {1, {DatasetCell::Finite(2020), DatasetCell::Finite(120),
            DatasetCell::Finite(80)}},
        {2, {DatasetCell::Finite(2021), DatasetCell::Finite(135),
            DatasetCell::Finite(95)}},
        {3, {DatasetCell::Finite(2022), DatasetCell::Finite(150),
            DatasetCell::Finite(110)}}};
    DatasetOperationSpecification operation;
    operation.operationId = "derive.margin";
    operation.kind = DerivedColumnOperationKind::SubtractColumns;
    operation.inputColumnIds = {"sales", "cost"};
    operation.outputColumnId = "margin";
    operation.outputDisplayName = "Margin";
    DatasetFilterSpecification filter;
    filter.columnId = "sales";
    filter.comparison = DatasetFilterComparison::Greater;
    filter.operand = DatasetCell::Finite(120);
    DatasetGroupingSpecification grouping;
    grouping.dimensionColumnId = "year";
    grouping.valueColumnId = "sales";
    grouping.aggregation = DatasetAggregationKind::Mean;
    DatasetChartMapping mapping;
    mapping.mode = DatasetChartMappingMode::Explicit;
    mapping.source = DatasetChartSource::Derived;
    mapping.xColumnId = "year";
    mapping.yColumnId = "sales";
    mapping.additionalValueColumnIds = {"cost"};

    const auto inspection = InspectDatasetPipeline(dataset, filter, grouping,
        {operation}, mapping, 2, 3);
    Require(inspection.datasetIdentity == "products.pipeline" &&
        inspection.stages.size() == 5 &&
        inspection.mappingValidation.IsValid(),
        "pipeline inspection identifies Dataset and valid mapping");
    Require(inspection.stages[0].status == DatasetPipelineStageStatus::Ready &&
        inspection.stages[1].status == DatasetPipelineStageStatus::Ready &&
        inspection.stages[2].status == DatasetPipelineStageStatus::Ready &&
        inspection.stages[3].status == DatasetPipelineStageStatus::Ready,
        "configured pipeline stages resolve through shared analysis authority");
    Require(inspection.stages[0].preview.rows.size() == 2 &&
        inspection.stages[0].preview.rowsTruncated &&
        inspection.stages[1].outputColumnCount == 4 &&
        inspection.stages[2].outputRowCount == 2 &&
        inspection.stages[3].outputRowCount == 2 &&
        !inspection.stages[3].preview.rows.empty() &&
        !inspection.stages[3].preview.rows[0].sourceRowIds.empty(),
        "bounded previews retain exact stage dimensions and transformations");
    const auto sales = std::find_if(inspection.columns.begin(),
        inspection.columns.end(), [](const auto& column)
        { return column.columnId == "sales"; });
    Require(sales != inspection.columns.end() &&
        std::find(sales->chartRoles.begin(), sales->chartRoles.end(),
            DatasetChartMappingRole::Y) != sales->chartRoles.end() &&
        std::find(sales->analysisRoles.begin(), sales->analysisRoles.end(),
            DatasetAnalysisRole::FilterPredicate) != sales->analysisRoles.end(),
        "semantic view separates physical storage, analysis and chart roles");
    Require(dataset.rows.size() == 3 && dataset.columns.size() == 3,
        "inspection never mutates canonical Dataset");
}
}

int main()
{
    TestAlignmentIdentityAndMissingStates();
    TestDuplicatesFailWithoutAggregation();
    TestLegacySingleSeriesParity();
    TestGroupingPartitionsDeterministically();
    TestParallelPresentationViews();
    TestHistogramSemantics();
    TestDataTimeIsDistinctFromAnimationTime();
    TestAxisDimensionIsNotAValueSeries();
    TestPipelineInspectionIsBoundedAndDerived();
    std::cout << "ResolvedChartPresentationTests passed\n";
}
