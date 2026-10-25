#include "DatasetChartRecommendation.h"

#include <algorithm>
#include <cstdlib>
#include <iostream>

namespace
{
using namespace DataModel;

void Require(bool condition, const char* message)
{
    if (condition) return;
    std::cerr << "FAILED: " << message << '\n';
    std::exit(1);
}

DatasetColumn Column(std::string id, DatasetColumnRole role,
    DatasetValueType type)
{
    DatasetColumn result;
    result.id = id;
    result.displayName = id;
    result.role = role;
    result.valueType = type;
    if (type == DatasetValueType::Categorical ||
        type == DatasetValueType::Ordinal)
        result.categories = {{"a", "Alpha"}, {"b", "Beta"}};
    return result;
}

TypedDataset NumericDataset()
{
    TypedDataset result;
    result.sourceId = "numeric";
    result.columns = {
        Column("x", DatasetColumnRole::IndependentVariable,
            DatasetValueType::Numeric),
        Column("y", DatasetColumnRole::DependentVariable,
            DatasetValueType::Numeric)};
    result.rows = {
        {1, {DatasetCell::Finite(0.0), DatasetCell::Finite(10.0)}},
        {2, {DatasetCell::Finite(1.0), DatasetCell::Finite(20.0)}},
        {3, {DatasetCell::Finite(2.0), DatasetCell::Finite(30.0)}}};
    Require(result.IsValid(), "numeric fixture valid");
    return result;
}

TypedDataset CategoricalOnlyDataset()
{
    TypedDataset result;
    result.sourceId = "categorical";
    result.columns = {Column("category", DatasetColumnRole::Value,
        DatasetValueType::Categorical)};
    result.rows = {{1, {DatasetCell::Category("a")}},
        {2, {DatasetCell::Category("b")}}};
    Require(result.IsValid(), "categorical fixture valid");
    return result;
}

TypedDataset MixedDataset(DatasetValueType categoryType =
    DatasetValueType::Categorical)
{
    TypedDataset result;
    result.sourceId = "mixed";
    result.columns = {
        Column("category", DatasetColumnRole::Value, categoryType),
        Column("value", DatasetColumnRole::DependentVariable,
            DatasetValueType::Numeric)};
    result.rows = {
        {1, {DatasetCell::Category("a"), DatasetCell::Finite(3.0)}},
        {2, {DatasetCell::Category("b"), DatasetCell::Finite(7.0)}}};
    Require(result.IsValid(), "mixed fixture valid");
    return result;
}

TypedDataset TemporalDataset()
{
    TypedDataset result;
    result.sourceId = "temporal";
    result.columns = {
        Column("time", DatasetColumnRole::IndependentVariable,
            DatasetValueType::Temporal),
        Column("value", DatasetColumnRole::DependentVariable,
            DatasetValueType::Numeric)};
    result.columns[0].temporalKind = DatasetTemporalKind::DateDaysSinceUnixEpoch;
    result.rows = {
        {1, {DatasetCell::Temporal(20000), DatasetCell::Finite(3.0)}},
        {2, {DatasetCell::Temporal(20001), DatasetCell::Finite(4.0)}}};
    Require(result.IsValid(), "temporal fixture valid");
    return result;
}

const ChartRecommendation& Find(const std::vector<ChartRecommendation>& values,
    RecommendationChartKind chart)
{
    const auto found = std::find_if(values.begin(), values.end(),
        [chart](const auto& value) { return value.chart == chart; });
    Require(found != values.end(), "expected recommendation exists");
    return *found;
}

bool HasReason(const ChartRecommendation& value, RecommendationReasonCode reason)
{
    return std::find(value.reasonCodes.begin(), value.reasonCodes.end(), reason) !=
        value.reasonCodes.end();
}

void TestRecognitionProfiles()
{
    const auto numeric = RecognizeDataset(NumericDataset());
    Require(numeric.valid && numeric.rowCount == 3 && numeric.columnCount == 2 &&
        numeric.numericColumnCount == 2 && numeric.finiteNumericCellCount == 6 &&
        numeric.hasSourceProvenance,
        "numeric structure and source provenance recognized");

    const auto categorical = RecognizeDataset(CategoricalOnlyDataset());
    Require(categorical.categoricalColumnCount == 1 &&
        categorical.numericColumnCount == 0 &&
        categorical.hasGroupingOpportunity,
        "categorical grouping opportunity recognized without numeric coercion");

    const auto ordinal = RecognizeDataset(MixedDataset(DatasetValueType::Ordinal));
    Require(ordinal.ordinalColumnCount == 1 &&
        ordinal.categoryColumnIds.front() == "category",
        "ordinal metadata remains distinct and ordered");
    const auto ordinalRecommendations = RecommendCharts(
        MixedDataset(DatasetValueType::Ordinal));
    Require(HasReason(Find(ordinalRecommendations,
            RecommendationChartKind::Bar),
        RecommendationReasonCode::OrdinalOrderPreserved),
        "recommendations explicitly preserve ordinal order");

    const auto temporal = RecognizeDataset(TemporalDataset());
    Require(temporal.temporalColumnCount == 1 &&
        temporal.temporalColumnIds.front() == "time",
        "temporal columns remain typed");

    auto derived = MixedDataset();
    derived.origin = DatasetOrigin::Derived;
    derived.lineage = {{"raw.dataset", "derive.values"}};
    Require(derived.IsValid() && RecognizeDataset(derived).origin ==
            DatasetOrigin::Derived && RecognizeDataset(derived).hasSourceProvenance,
        "origin and lineage provenance are recognized without inference");
}

void TestCompatibilityClassesAndMappings()
{
    const auto numericDataset = NumericDataset();
    const auto numeric = RecommendCharts(numericDataset);
    Require(numeric.size() == 12,
        "only currently available chart identities are recommended");
    Require(Find(numeric, RecommendationChartKind::Line).compatibility ==
            DatasetCompatibility::Direct &&
        Find(numeric, RecommendationChartKind::Scatter).compatibility ==
            DatasetCompatibility::Direct,
        "semantic X/Y roles form deterministic direct mappings");
    Require(Find(numeric, RecommendationChartKind::Heatmap).compatibility ==
            DatasetCompatibility::Transformable &&
        Find(numeric, RecommendationChartKind::NormalDistribution)
            .requiredTransformation ==
                DatasetTransformation::NormalParameterEstimation &&
        Find(numeric, RecommendationChartKind::KernelDensity)
            .requiredTransformation == DatasetTransformation::KernelDensityEstimation,
        "matrix projection and statistical estimation are never called Direct");

    DatasetChartMapping explicitMapping{DatasetChartMappingMode::Explicit,
        "x", "y", {}};
    const auto explicitlyMapped = RecommendCharts(numericDataset, explicitMapping);
    Require(HasReason(Find(explicitlyMapped, RecommendationChartKind::Line),
            RecommendationReasonCode::ExistingMappingValid),
        "valid existing mapping is recognized");
    explicitMapping.xColumnId = "missing";
    const auto invalidMapping = RecommendCharts(numericDataset, explicitMapping);
    Require(Find(invalidMapping, RecommendationChartKind::Line).compatibility ==
            DatasetCompatibility::Mappable &&
        HasReason(Find(invalidMapping, RecommendationChartKind::Line),
            RecommendationReasonCode::ExistingMappingInvalid),
        "invalid mapping does not become Direct");

    const auto categorical = RecommendCharts(CategoricalOnlyDataset());
    Require(std::all_of(categorical.begin(), categorical.end(),
        [](const auto& value)
        { return value.compatibility == DatasetCompatibility::Incompatible; }),
        "category IDs are never treated as continuous numeric values");

    const auto mixed = RecommendCharts(MixedDataset());
    Require(Find(mixed, RecommendationChartKind::Bar).compatibility ==
            DatasetCompatibility::Mappable &&
        Find(mixed, RecommendationChartKind::Pie).compatibility ==
            DatasetCompatibility::Mappable &&
        Find(mixed, RecommendationChartKind::Rose).compatibility ==
            DatasetCompatibility::Mappable,
        "mixed category/value data requests explicit semantic mapping");

    const auto temporal = RecommendCharts(TemporalDataset());
    const auto& temporalLine = Find(temporal, RecommendationChartKind::Line);
    Require(temporalLine.compatibility == DatasetCompatibility::Incompatible &&
        temporalLine.requiredTransformation ==
            DatasetTransformation::TemporalAxisProjection &&
        HasReason(temporalLine,
            RecommendationReasonCode::TemporalSemanticsPreserved) &&
        HasReason(temporalLine,
            RecommendationReasonCode::UnsupportedTransformation),
        "temporal X fails closed until a semantics-preserving projection exists");
}

void TestMissingValuesMultipleVariablesAndPurity()
{
    auto dataset = NumericDataset();
    DatasetCell missing;
    missing.status = DatasetCellStatus::Missing;
    dataset.rows.push_back({4, {DatasetCell::Finite(3.0), missing}});
    DatasetCell infinity;
    infinity.status = DatasetCellStatus::PositiveInfinity;
    dataset.rows.push_back({5, {DatasetCell::Finite(4.0), infinity}});
    Require(dataset.IsValid(), "missing-value fixture valid");
    const auto before = dataset;
    const auto recommendations = RecommendCharts(dataset);
    Require(dataset == before, "recommendation never mutates canonical Dataset");
    Require(HasReason(Find(recommendations, RecommendationChartKind::Line),
        RecommendationReasonCode::MissingValuesPresent),
        "missing values are reported explicitly");
    Require(HasReason(Find(recommendations, RecommendationChartKind::Line),
        RecommendationReasonCode::NonFiniteValuesPresent),
        "non-finite status is reported without serializing an infinity value");

    auto multiple = NumericDataset();
    multiple.columns.push_back(Column("z", DatasetColumnRole::Value,
        DatasetValueType::Numeric));
    for (std::size_t index = 0; index < multiple.rows.size(); ++index)
        multiple.rows[index].cells.push_back(DatasetCell::Finite(
            100.0 + static_cast<double>(index)));
    Require(multiple.IsValid(), "multiple numeric fixture valid");
    const auto profile = RecognizeDataset(multiple);
    const auto values = RecommendCharts(multiple);
    Require(profile.numericColumnCount == 3 &&
        Find(values, RecommendationChartKind::Heatmap).suggestedMappings.size() == 3,
        "multiple numeric variables are recognized without flattening");
}

void TestCatalogAndDeterministicOrdering()
{
    const auto catalog = ChartRequirementCatalog();
    Require(std::any_of(catalog.begin(), catalog.end(), [](const auto& value)
        { return value.chart == RecommendationChartKind::Histogram &&
            value.availability == ChartAvailability::Available; }),
        "histogram is exposed through the implemented binning transform");
    const auto first = RecommendCharts(NumericDataset());
    const auto second = RecommendCharts(NumericDataset());
    Require(first.size() == second.size(), "candidate counts deterministic");
    for (std::size_t index = 0; index < first.size(); ++index)
        Require(first[index].chart == second[index].chart &&
            first[index].compatibility == second[index].compatibility &&
            first[index].suggestedMappings == second[index].suggestedMappings &&
            first[index].reasonCodes == second[index].reasonCodes,
            "candidate ordering and explanations are deterministic");
    const auto& histogram = Find(first, RecommendationChartKind::Histogram);
    Require(histogram.compatibility == DatasetCompatibility::Transformable &&
        histogram.requiredTransformation == DatasetTransformation::HistogramBinning,
        "histogram recommendation preserves explicit binning semantics");
    Require(std::any_of(first.begin(), first.end(), [](const auto& value)
        { return value.chart == RecommendationChartKind::GroupedBar; }) &&
        std::any_of(first.begin(), first.end(), [](const auto& value)
        { return value.chart == RecommendationChartKind::StackedBar; }),
        "grouped and stacked Bar recommendations are available");

    auto invalid = NumericDataset();
    invalid.rows[1].stableId = invalid.rows[0].stableId;
    const auto invalidRecommendations = RecommendCharts(invalid);
    Require(std::all_of(invalidRecommendations.begin(),
            invalidRecommendations.end(), [](const auto& value)
        { return value.compatibility == DatasetCompatibility::Incompatible &&
            HasReason(value, RecommendationReasonCode::InvalidDataset); }),
        "invalid Dataset fails closed for every available chart");
}

void TestCandidateMappingIsDetachedUntilApply()
{
    auto dataset = MixedDataset();
    dataset.columns.push_back(Column("second", DatasetColumnRole::Value,
        DatasetValueType::Numeric));
    for (auto& row : dataset.rows)
        row.cells.push_back(DatasetCell::Finite(9.0));
    DatasetChartMapping canonical;
    canonical.mode = DatasetChartMappingMode::Auto;
    const auto before = canonical;
    const std::vector<SuggestedColumnBinding> suggestions{
        {RecommendationVariableRole::Category, "category"},
        {RecommendationVariableRole::Value, "value"},
        {RecommendationVariableRole::Value, "second"}};
    const auto candidate = BuildDatasetChartMappingCandidate(
        dataset, canonical, suggestions);
    Require(candidate.IsValid() && canonical == before,
        "recommendation candidate does not mutate canonical mapping");
    Require(candidate.mapping.yColumnId == "value" &&
        candidate.mapping.additionalValueColumnIds ==
            std::vector<std::string>{"second"} &&
        candidate.mapping.categoryColumnId == "category",
        "suggested bindings preserve stable ordered column identities");

    const std::vector<SuggestedColumnBinding> invalid{
        {RecommendationVariableRole::Time, "category"}};
    const auto rejected = BuildDatasetChartMappingCandidate(
        dataset, canonical, invalid);
    Require(!rejected.IsValid() && canonical == before,
        "invalid candidate fails without changing canonical mapping");
}
}

int main()
{
    TestRecognitionProfiles();
    TestCompatibilityClassesAndMappings();
    TestMissingValuesMultipleVariablesAndPurity();
    TestCatalogAndDeterministicOrdering();
    TestCandidateMappingIsDetachedUntilApply();
    std::cout << "DatasetChartRecommendationTests passed\n";
}
