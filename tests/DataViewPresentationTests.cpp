#include "DataViewPresentation.h"

#include <algorithm>
#include <cassert>
#include <cmath>
#include <iostream>

namespace
{
DataModel::TypedDataset Fixture()
{
    using namespace DataModel;
    TypedDataset dataset;
    dataset.sourceId = "sales";
    dataset.columns = {
        {"year", "Year", DatasetColumnRole::Value, DatasetValueType::Numeric},
        {"region", "Region", DatasetColumnRole::IndependentVariable, DatasetValueType::Numeric},
        {"sales", "Sales", DatasetColumnRole::DependentVariable, DatasetValueType::Numeric}};
    dataset.rows = {
        {11, {DatasetCell::Finite(2024), DatasetCell::Finite(1), DatasetCell::Finite(120)}},
        {12, {DatasetCell::Finite(2024), DatasetCell::Finite(2), DatasetCell::Finite(95)}},
        {13, {DatasetCell::Finite(2024), DatasetCell::Finite(3), DatasetCell::Finite(80)}},
        {14, {DatasetCell::Finite(2025), DatasetCell::Finite(1), DatasetCell::Finite(150)}},
        {15, {DatasetCell::Finite(2025), DatasetCell::Finite(2), DatasetCell::Finite(110)}}};
    return dataset;
}
}

int main()
{
    using namespace DataModel;
    const auto dataset = Fixture();
    assert(dataset.IsValid());
    DatasetChartMapping mapping;
    mapping.mode = DatasetChartMappingMode::Explicit;
    mapping.xColumnId = "region";
    mapping.yColumnId = "sales";
    mapping.parallelPresentationMode = DatasetParallelPresentationMode::Tabbed;
    mapping.tabType = DatasetTabType::DataView;
    mapping.dataViewDimensionColumnId = "year";
    const auto views = ResolveDataViewPartitions(dataset, mapping);
    assert(views.IsReady() && views.partitions.size() == 2);
    assert(views.partitions[0].displayLabel == "2024" &&
        views.partitions[0].sourceRowIds == std::vector<std::uint64_t>({11,12,13}));
    assert(views.partitions[1].displayLabel == "2025" &&
        views.partitions[1].sourceRowIds == std::vector<std::uint64_t>({14,15}));
    mapping.activeDataViewIdentity = views.partitions[0].stableIdentity;
    const auto first = ResolveDatasetChartView(dataset, mapping);
    assert(first.IsReady() && first.categories.size() == 3 &&
        first.series.size() == 1);
    assert(first.series.front().alignedValues[0].sourceRowId == 11 &&
        first.series.front().alignedValues[2].sourceRowId == 13);
    mapping.activeDataViewIdentity = views.partitions[1].stableIdentity;
    const auto second = ResolveDatasetChartView(dataset, mapping);
    assert(second.IsReady() && second.categories.size() == 2);
    assert(dataset == Fixture());

    // Selecting Year as both the view dimension and numeric X must not merge
    // the three observations in the 2024 view. Numeric X coordinates may
    // repeat while stable row identity remains distinct.
    mapping.activeDataViewIdentity = views.partitions[0].stableIdentity;
    mapping.xColumnId = "year";
    const auto repeatedX = ResolveDatasetChartView(dataset, mapping);
    assert(repeatedX.IsReady() && repeatedX.categories.size() == 3 &&
        repeatedX.series.size() == 1);
    assert(repeatedX.categories[0].numericX == 2024.0 &&
        repeatedX.categories[1].numericX == 2024.0 &&
        repeatedX.categories[0].stableIdentity !=
            repeatedX.categories[1].stableIdentity);

    // Histogram consumes only the selected primary value observations after
    // Data View partitioning. X duplicates and additional value selections
    // must not turn a valid distribution into a blank/unsupported preview.
    mapping.additionalValueColumnIds = {"region"};
    mapping.histogramMode = DatasetHistogramMode::Frequency;
    mapping.histogramEdges = {75.0, 100.0, 125.0};
    const auto frequency = ResolveDatasetChartView(dataset, mapping);
    assert(frequency.IsReady() && frequency.series.size() == 1 &&
        frequency.series[0].sourceColumnId == "sales" &&
        frequency.series[0].alignedValues.size() == 2);
    assert(frequency.series[0].alignedValues[0].value == 2.0 &&
        frequency.series[0].alignedValues[1].value == 1.0);
    mapping.histogramMode = DatasetHistogramMode::RelativeFrequency;
    const auto relative = ResolveDatasetChartView(dataset, mapping);
    assert(relative.IsReady());
    assert(relative.series[0].alignedValues[0].value +
        relative.series[0].alignedValues[1].value == 1.0);
    mapping.histogramMode = DatasetHistogramMode::Density;
    const auto density = ResolveDatasetChartView(dataset, mapping);
    assert(density.IsReady());
    double densityIntegral = 0.0;
    for (std::size_t index = 0; index < density.series[0].alignedValues.size();
         ++index)
        densityIntegral += density.series[0].alignedValues[index].value *
            (mapping.histogramEdges[index + 1] - mapping.histogramEdges[index]);
    assert(std::abs(densityIntegral - 1.0) < 1e-12);
    mapping.histogramMode = DatasetHistogramMode::None;
    mapping.histogramEdges.clear();
    mapping.additionalValueColumnIds.clear();

    auto missing = dataset;
    missing.rows.push_back({16, {DatasetCell::Missing(),
        DatasetCell::Finite(4), DatasetCell::Finite(0)}});
    assert(missing.IsValid());
    mapping.dataViewMissingKeyPolicy = DatasetMissingKeyPolicy::SeparateTab;
    const auto missingViews = ResolveDataViewPartitions(missing, mapping);
    assert(missingViews.IsReady() && missingViews.partitions.size() == 3 &&
        missingViews.partitions.back().missing &&
        missingViews.partitions.back().sourceRowIds ==
            std::vector<std::uint64_t>({16}));

    auto textual = dataset;
    textual.columns[0].valueType = DatasetValueType::Textual;
    for (std::size_t i = 0; i < textual.rows.size(); ++i)
        textual.rows[i].cells[0] = DatasetCell::Text(i < 3 ? "A" : "B");
    assert(textual.IsValid());
    mapping.activeDataViewIdentity.clear();
    const auto textViews = ResolveDataViewPartitions(textual, mapping);
    assert(textViews.IsReady() && textViews.partitions.size() == 2 &&
        textViews.partitions[0].sourceRowIds.size() == 3);

    auto categorical = dataset;
    categorical.columns[0].valueType = DatasetValueType::Ordinal;
    categorical.columns[0].categories = {{"north", "North"},
        {"south", "South"}};
    for (std::size_t index = 0; index < categorical.rows.size(); ++index)
        categorical.rows[index].cells[0] = DatasetCell::Category(
            index % 2 == 0 ? "south" : "north");
    mapping.dataViewOrdering = DatasetViewOrdering::KeyAscending;
    const auto categoricalViews = ResolveDataViewPartitions(categorical, mapping);
    assert(categoricalViews.IsReady() &&
        categoricalViews.partitions.front().displayLabel == "North" &&
        categoricalViews.partitions.back().displayLabel == "South");

    auto temporal = dataset;
    temporal.columns[0].valueType = DatasetValueType::Temporal;
    for (std::size_t index = 0; index < temporal.rows.size(); ++index)
        temporal.rows[index].cells[0] = DatasetCell::Temporal(
            index < 3 ? 100 : 200);
    const auto temporalViews = ResolveDataViewPartitions(temporal, mapping);
    assert(temporalViews.IsReady() && temporalViews.partitions.size() == 2 &&
        temporalViews.partitions.front().sourceRowIds.size() == 3);

    auto zeroAndMissing = dataset;
    zeroAndMissing.rows[0].cells[0] = DatasetCell::Finite(0.0);
    zeroAndMissing.rows[1].cells[0] = DatasetCell::Missing();
    mapping.dataViewMissingKeyPolicy = DatasetMissingKeyPolicy::SeparateTab;
    const auto distinctMissing = ResolveDataViewPartitions(zeroAndMissing, mapping);
    assert(distinctMissing.IsReady());
    assert(std::any_of(distinctMissing.partitions.begin(),
        distinctMissing.partitions.end(), [](const auto& partition)
        { return partition.displayLabel == "0" && !partition.missing; }));
    assert(std::any_of(distinctMissing.partitions.begin(),
        distinctMissing.partitions.end(), [](const auto& partition)
        { return partition.missing; }));

    auto highCardinality = dataset;
    highCardinality.rows.clear();
    for (std::uint64_t index = 0; index < 256; ++index)
        highCardinality.rows.push_back({1000 + index,
            {DatasetCell::Finite(static_cast<double>(index)),
             DatasetCell::Finite(static_cast<double>(index)),
             DatasetCell::Finite(1.0)}});
    mapping.dataViewMissingKeyPolicy = DatasetMissingKeyPolicy::Exclude;
    const auto manyViews = ResolveDataViewPartitions(highCardinality, mapping);
    assert(manyViews.IsReady() && manyViews.partitions.size() == 256);

    auto replaced = dataset;
    replaced.sourceId = "replacement";
    mapping.activeDataViewIdentity = views.partitions.front().stableIdentity;
    const auto staleSelection = ResolveDataViewPartitions(replaced, mapping);
    assert(staleSelection.status == DataViewResolutionStatus::InvalidSelection);
    std::cout << "Data View presentation tests passed\n";
}
