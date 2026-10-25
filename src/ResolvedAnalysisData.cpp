#include "ResolvedAnalysisData.h"

#include <algorithm>
#include <limits>
#include <set>
#include <unordered_set>

namespace DataModel
{
namespace
{
TypedDataset OriginalDataset(const TypedDataset& materialized,
    const std::vector<DatasetOperationSpecification>& operations)
{
    std::unordered_set<std::string> outputs;
    std::unordered_set<std::string> operationIds;
    std::unordered_set<std::string> materializedOperationIds;
    for (const auto& lineage : materialized.lineage)
        materializedOperationIds.insert(lineage.transformationId);
    for (const auto& operation : operations)
    {
        if (materializedOperationIds.contains(operation.operationId))
        {
            outputs.insert(operation.outputColumnId);
            operationIds.insert(operation.operationId);
        }
    }
    if (outputs.empty()) return materialized;
    TypedDataset result = materialized;
    std::vector<std::size_t> retained;
    std::vector<DatasetColumn> columns;
    for (std::size_t index = 0; index < result.columns.size(); ++index)
        if (!outputs.contains(result.columns[index].id))
        {
            retained.push_back(index);
            columns.push_back(result.columns[index]);
        }
    for (auto& row : result.rows)
    {
        std::vector<DatasetCell> cells;
        cells.reserve(retained.size());
        for (const auto index : retained)
            if (index < row.cells.size()) cells.push_back(row.cells[index]);
        row.cells = std::move(cells);
    }
    result.columns = std::move(columns);
    std::erase_if(result.lineage, [&](const auto& item)
        { return operationIds.contains(item.transformationId); });
    if (result.lineage.empty()) result.origin = DatasetOrigin::Raw;
    return result;
}

void IdentityProvenance(const TypedDataset& dataset,
    std::vector<ResolvedAnalysisRowProvenance>& output)
{
    output.clear();
    output.reserve(dataset.rows.size());
    for (const auto& row : dataset.rows)
        output.push_back({row.stableId, {row.stableId}, {}});
}

TypedDataset FilterRows(const TypedDataset& source,
    const std::vector<std::uint64_t>& selected)
{
    TypedDataset result = source;
    const std::unordered_set<std::uint64_t> ids(selected.begin(), selected.end());
    std::erase_if(result.rows, [&](const auto& row)
        { return !ids.contains(row.stableId); });
    result.origin = DatasetOrigin::Derived;
    result.lineage.push_back({source.sourceId.empty() ? "dataset" : source.sourceId,
        "analysis.filter"});
    return result;
}

std::string AggregateColumnId(const DatasetGroupingSpecification& specification)
{
    return "analysis.aggregate." + std::to_string(
        static_cast<unsigned>(specification.aggregation)) + "." +
        specification.valueColumnId;
}

const char* AggregateName(DatasetAggregationKind kind)
{
    switch (kind)
    {
    case DatasetAggregationKind::Count: return "Count";
    case DatasetAggregationKind::Sum: return "Sum";
    case DatasetAggregationKind::Mean: return "Mean";
    case DatasetAggregationKind::Minimum: return "Minimum";
    case DatasetAggregationKind::Maximum: return "Maximum";
    case DatasetAggregationKind::SampleStandardDeviation:
        return "Sample standard deviation";
    }
    return "Aggregate";
}

TypedDataset GroupDataset(const TypedDataset& source,
    const DatasetGroupingSpecification& specification,
    const DatasetAggregationResult& aggregation,
    std::vector<ResolvedAnalysisRowProvenance>& provenance)
{
    const auto dimension = std::find_if(source.columns.begin(),
        source.columns.end(), [&](const auto& column)
        { return column.id == specification.dimensionColumnId; });
    TypedDataset result;
    result.schemaVersion = kTypedDatasetSchemaVersion;
    result.sourceId = source.sourceId + "/analysis/grouped";
    result.origin = DatasetOrigin::Derived;
    result.originalObservationCount = source.originalObservationCount;
    result.lineage = source.lineage;
    result.lineage.push_back({source.sourceId.empty() ? "dataset" : source.sourceId,
        "analysis.group"});
    result.columns.push_back(*dimension);
    const auto aggregateId = AggregateColumnId(specification);
    const auto valueColumn = std::find_if(source.columns.begin(),
        source.columns.end(), [&](const auto& column)
        { return column.id == specification.valueColumnId; });
    const auto valueName = valueColumn != source.columns.end() &&
        !valueColumn->displayName.empty() ? valueColumn->displayName :
        specification.valueColumnId;
    result.columns.push_back({aggregateId,
        std::string(AggregateName(specification.aggregation)) + "(" +
            valueName + ")",
        DatasetColumnRole::Value, DatasetValueType::Numeric,
        valueColumn != source.columns.end() ? valueColumn->unit : std::nullopt});
    provenance.clear();
    result.rows.reserve(aggregation.groups.size());
    provenance.reserve(aggregation.groups.size());
    std::uint64_t resultId = 1;
    for (const auto& group : aggregation.groups)
    {
        result.rows.push_back({resultId, {group.key, group.value}});
        provenance.push_back({resultId, group.sourceRowIds,
            group.stableIdentity});
        ++resultId;
    }
    return result;
}
}

ResolvedAnalysisData ResolveAnalysisData(const TypedDataset& materializedDataset,
    const std::optional<DatasetFilterSpecification>& filter,
    const std::optional<DatasetGroupingSpecification>& grouping,
    const std::vector<DatasetOperationSpecification>& operations,
    DatasetChartSource source)
{
    ResolvedAnalysisData result;
    result.source = source;
    if (!materializedDataset.IsValid())
    { result.diagnostic = "The source Dataset is invalid."; return result; }

    auto current = OriginalDataset(materializedDataset, operations);
    if (!current.IsValid())
    { result.diagnostic = "The original Dataset projection is invalid."; return result; }
    if (source == DatasetChartSource::Original)
    {
        result.dataset = std::move(current);
        IdentityProvenance(result.dataset, result.provenance);
        result.status = result.dataset.rows.empty()
            ? ResolvedAnalysisDataStatus::EmptyResult
            : ResolvedAnalysisDataStatus::Ready;
        if (!result.IsReady()) result.diagnostic = "The selected result is empty.";
        return result;
    }

    if (operations.empty() && source == DatasetChartSource::Derived)
    {
        result.status = ResolvedAnalysisDataStatus::MissingSpecification;
        result.diagnostic = "No derived-column operation is configured.";
        return result;
    }
    for (const auto& operation : operations)
    {
        const auto derived = DeriveDatasetColumn(current, operation);
        if (!derived.IsReady())
        {
            result.status = ResolvedAnalysisDataStatus::InvalidDerivedOperation;
            result.diagnostic = derived.diagnostic;
            return result;
        }
        current = derived.dataset;
    }
    if (source == DatasetChartSource::Derived)
    {
        result.dataset = std::move(current);
        IdentityProvenance(result.dataset, result.provenance);
        result.status = result.dataset.rows.empty()
            ? ResolvedAnalysisDataStatus::EmptyResult
            : ResolvedAnalysisDataStatus::Ready;
        if (!result.IsReady()) result.diagnostic = "The selected result is empty.";
        return result;
    }

    if (!filter && source == DatasetChartSource::Filtered)
    {
        result.status = ResolvedAnalysisDataStatus::MissingSpecification;
        result.diagnostic = "No filter is configured.";
        return result;
    }
    if (filter)
    {
        const auto selection = FilterDatasetRows(current, *filter);
        if (!selection.IsReady())
        {
            result.status = ResolvedAnalysisDataStatus::InvalidFilter;
            result.diagnostic = selection.diagnostic;
            return result;
        }
        current = FilterRows(current, selection.sourceRowIds);
    }
    if (source == DatasetChartSource::Filtered)
    {
        result.dataset = std::move(current);
        IdentityProvenance(result.dataset, result.provenance);
        result.status = result.dataset.rows.empty()
            ? ResolvedAnalysisDataStatus::EmptyResult
            : ResolvedAnalysisDataStatus::Ready;
        if (!result.IsReady()) result.diagnostic = "The filter selected no rows.";
        return result;
    }

    if (!grouping)
    {
        result.status = ResolvedAnalysisDataStatus::MissingSpecification;
        result.diagnostic = "No grouping/aggregation is configured.";
        return result;
    }
    const auto aggregated = AggregateDatasetGroups(current, *grouping);
    if (!aggregated.IsReady())
    {
        result.status = ResolvedAnalysisDataStatus::InvalidGrouping;
        result.diagnostic = aggregated.diagnostic;
        return result;
    }
    result.dataset = GroupDataset(current, *grouping, aggregated,
        result.provenance);
    if (!result.dataset.IsValid() || result.dataset.rows.empty())
    {
        result.status = result.dataset.rows.empty()
            ? ResolvedAnalysisDataStatus::EmptyResult
            : ResolvedAnalysisDataStatus::InvalidGrouping;
        result.diagnostic = result.dataset.rows.empty()
            ? "The grouped result is empty."
            : "The grouped result Dataset is invalid.";
        return result;
    }
    result.status = ResolvedAnalysisDataStatus::Ready;
    return result;
}
}
