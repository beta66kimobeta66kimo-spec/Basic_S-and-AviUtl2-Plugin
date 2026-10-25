#include "DataViewPresentation.h"
#include "ResolvedAnalysisData.h"

#include <cassert>
#include <cmath>
#include <iostream>

namespace
{
using namespace DataModel;

TypedDataset MakeSales()
{
    TypedDataset dataset;
    dataset.sourceId = "sales";
    dataset.columns = {
        {"year", "Year", DatasetColumnRole::IndependentVariable,
            DatasetValueType::Ordinal, std::nullopt,
            {{"2024", "2024"}, {"2025", "2025"}}},
        {"sales", "Sales", DatasetColumnRole::Value,
            DatasetValueType::Numeric}};
    dataset.rows = {
        {1, {DatasetCell::Category("2024"), DatasetCell::Finite(120)}},
        {2, {DatasetCell::Category("2024"), DatasetCell::Finite(95)}},
        {3, {DatasetCell::Category("2024"), DatasetCell::Finite(80)}},
        {4, {DatasetCell::Category("2025"), DatasetCell::Finite(150)}},
        {5, {DatasetCell::Category("2025"), DatasetCell::Finite(110)}}};
    return dataset;
}

bool Near(double left, double right)
{ return std::abs(left - right) < 1e-10; }
}

int main()
{
    using namespace DataModel;
    const auto source = MakeSales();
    const DatasetOperationSpecification centered{
        "center.sales", DerivedColumnOperationKind::MeanCenter, {"sales"},
        0.0, MissingValuePolicy::Exclude, "sales.centered",
        "Centered Sales"};
    const auto materialized = DeriveDatasetColumn(source, centered);
    assert(materialized.IsReady());

    const auto original = ResolveAnalysisData(materialized.dataset,
        std::nullopt, std::nullopt, {centered}, DatasetChartSource::Original);
    assert(original.IsReady() && original.dataset == source);
    assert(original.provenance.size() == 5 &&
        original.provenance[0].sourceRowIds ==
            std::vector<std::uint64_t>{1});

    const auto derived = ResolveAnalysisData(materialized.dataset,
        std::nullopt, std::nullopt, {centered}, DatasetChartSource::Derived);
    assert(derived.IsReady() && derived.dataset.columns.size() == 3);
    assert(Near(derived.dataset.rows[0].cells.back().value, 9.0));

    const DatasetFilterSpecification filter{"sales",
        DatasetFilterComparison::GreaterOrEqual, DatasetCell::Finite(110)};
    const auto filtered = ResolveAnalysisData(materialized.dataset, filter,
        std::nullopt, {centered}, DatasetChartSource::Filtered);
    assert(filtered.IsReady() && filtered.dataset.rows.size() == 3);
    assert(filtered.provenance[0].sourceRowIds ==
        std::vector<std::uint64_t>{1});
    assert(filtered.provenance[1].sourceRowIds ==
        std::vector<std::uint64_t>{4});

    const DatasetGroupingSpecification mean{"year", "sales",
        DatasetAggregationKind::Mean, false};
    const auto grouped = ResolveAnalysisData(materialized.dataset,
        std::nullopt, mean, {centered},
        DatasetChartSource::GroupedAggregated);
    assert(grouped.IsReady() && grouped.dataset.rows.size() == 2);
    assert(grouped.dataset.columns[0].id == "year");
    assert(grouped.provenance[0].sourceRowIds ==
        std::vector<std::uint64_t>({1, 2, 3}));
    assert(grouped.provenance[0].resultRowId != 0);
    assert(Near(grouped.dataset.rows[0].cells[1].value, 295.0 / 3.0));
    assert(Near(grouped.dataset.rows[1].cells[1].value, 130.0));

    const DatasetGroupingSpecification sum{"year", "sales",
        DatasetAggregationKind::Sum, false};
    const auto summed = ResolveAnalysisData(materialized.dataset,
        std::nullopt, sum, {centered},
        DatasetChartSource::GroupedAggregated);
    assert(summed.IsReady());
    assert(Near(summed.dataset.rows[0].cells[1].value, 295.0));
    assert(Near(summed.dataset.rows[1].cells[1].value, 260.0));

    DatasetChartMapping mapping;
    mapping.mode = DatasetChartMappingMode::Explicit;
    mapping.source = DatasetChartSource::GroupedAggregated;
    mapping.categoryColumnId = "year";
    mapping.yColumnId = grouped.dataset.columns[1].id;
    const auto presentation = ResolveDatasetChartView(materialized.dataset,
        std::nullopt, mean, {centered}, mapping, source.sourceId);
    assert(presentation.IsReady() && presentation.series.size() == 1);
    assert(presentation.series.front().alignedValues.size() == 2);

    // Selecting an unavailable result fails closed; it never falls back to
    // the original Dataset or mutates the materialized source.
    assert(!ResolveAnalysisData(materialized.dataset, std::nullopt,
        std::nullopt, {centered}, DatasetChartSource::Filtered).IsReady());
    assert(!ResolveAnalysisData(materialized.dataset, std::nullopt,
        std::nullopt, {}, DatasetChartSource::Derived).IsReady());
    assert(materialized.dataset.columns.size() == 3);

    auto emptyFilter = filter;
    emptyFilter.operand = DatasetCell::Finite(1000);
    const auto empty = ResolveAnalysisData(materialized.dataset, emptyFilter,
        std::nullopt, {centered}, DatasetChartSource::Filtered);
    assert(empty.status == ResolvedAnalysisDataStatus::EmptyResult);

    std::cout << "Analysis visualization integration tests passed\n";
}
