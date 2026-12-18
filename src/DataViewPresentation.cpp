#include "DataViewPresentation.h"

#include <algorithm>
#include <iomanip>
#include <map>
#include <sstream>
#include <tuple>
#include <unordered_set>

namespace DataModel
{
namespace
{
std::optional<std::size_t> FindColumn(const TypedDataset& dataset,
    const std::string& id) noexcept
{
    for (std::size_t index = 0; index < dataset.columns.size(); ++index)
        if (dataset.columns[index].id == id) return index;
    return std::nullopt;
}

struct Key
{
    std::string identity;
    std::string label;
    int kind = 0;
    double numeric = 0.0;
    std::int64_t temporal = 0;
    std::size_t ordinal = 0;
    bool missing = false;
};

std::string Numeric(double value)
{
    if (value == 0.0) value = 0.0;
    std::ostringstream stream;
    stream << std::setprecision(17) << value;
    return stream.str();
}

std::optional<Key> ReadKey(const DatasetColumn& column,
    const DatasetCell& cell, DatasetMissingKeyPolicy missingPolicy)
{
    if (cell.status != DatasetCellStatus::Finite)
    {
        if (missingPolicy == DatasetMissingKeyPolicy::SeparateTab)
            return Key{"missing", "Missing", 4, 0.0, 0, 0, true};
        return std::nullopt;
    }
    switch (column.valueType)
    {
    case DatasetValueType::Int64:
        if (auto integer = cell.IntegerValue())
            return Key{"int:" + std::to_string(*integer), std::to_string(*integer),
                3, 0.0, *integer};
        return std::nullopt;
    case DatasetValueType::Boolean:
        if (auto flag = cell.BooleanValue())
            return Key{*flag ? "bool:true" : "bool:false", *flag ? "true" : "false", 2};
        return std::nullopt;
    case DatasetValueType::Numeric:
        if (!cell.HasFiniteValue()) return std::nullopt;
        return Key{"numeric:" + Numeric(cell.value), Numeric(cell.value),
            0, cell.value};
    case DatasetValueType::Categorical:
    case DatasetValueType::Ordinal:
        if (!cell.HasCategoryValue()) return std::nullopt;
        for (std::size_t index = 0; index < column.categories.size(); ++index)
            if (column.categories[index].id == cell.textValue)
                return Key{"category:" + cell.textValue,
                    column.categories[index].displayName,
                    column.valueType == DatasetValueType::Ordinal ? 1 : 2,
                    0.0, 0, index};
        return std::nullopt;
    case DatasetValueType::Temporal:
        if (!cell.HasTemporalValue()) return std::nullopt;
        return Key{"temporal:" + std::to_string(cell.temporalValue),
            std::to_string(cell.temporalValue), 3, 0.0, cell.temporalValue};
    case DatasetValueType::Textual:
        if (!cell.HasTextValue()) return std::nullopt;
        return Key{"text:" + cell.textValue, cell.textValue, 2};
    }
    return std::nullopt;
}
}

DataViewResolution ResolveDataViewPartitions(const TypedDataset& dataset,
    const DatasetChartMapping& mapping)
{
    DataViewResolution result;
    result.dimensionColumnId = mapping.dataViewDimensionColumnId;
    if (!dataset.IsValid())
    { result.diagnostic = "Dataset is invalid."; return result; }
    const auto columnIndex = FindColumn(dataset,
        mapping.dataViewDimensionColumnId);
    if (!columnIndex)
    {
        result.status = DataViewResolutionStatus::MissingDimension;
        result.diagnostic = "The Data View dimension column is missing.";
        return result;
    }
    const auto& column = dataset.columns[*columnIndex];
    struct Entry { Key key; DataViewPartition partition; std::size_t first = 0; };
    std::vector<Entry> entries;
    std::map<std::string, std::size_t, std::less<>> indexByIdentity;
    for (std::size_t rowIndex = 0; rowIndex < dataset.rows.size(); ++rowIndex)
    {
        const auto key = ReadKey(column, dataset.rows[rowIndex].cells[*columnIndex],
            mapping.dataViewMissingKeyPolicy);
        if (!key) continue;
        const std::string identity = dataset.sourceId + "\x1fview\x1f" +
            column.id + "\x1f" + key->identity;
        auto [found, inserted] = indexByIdentity.emplace(identity, entries.size());
        if (inserted)
            entries.push_back({*key, {identity, key->label, {}, key->missing}, rowIndex});
        entries[found->second].partition.sourceRowIds.push_back(
            dataset.rows[rowIndex].stableId);
    }
    if (mapping.dataViewOrdering == DatasetViewOrdering::KeyAscending)
        std::stable_sort(entries.begin(), entries.end(), [](const Entry& a,
            const Entry& b)
        {
            if (a.key.missing != b.key.missing) return !a.key.missing;
            if (a.key.kind != b.key.kind) return a.key.kind < b.key.kind;
            if (a.key.kind == 0 && a.key.numeric != b.key.numeric)
                return a.key.numeric < b.key.numeric;
            if (a.key.kind == 1 && a.key.ordinal != b.key.ordinal)
                return a.key.ordinal < b.key.ordinal;
            if (a.key.kind == 3 && a.key.temporal != b.key.temporal)
                return a.key.temporal < b.key.temporal;
            return a.key.label < b.key.label;
        });
    for (auto& entry : entries) result.partitions.push_back(std::move(entry.partition));
    if (result.partitions.empty())
    {
        result.status = DataViewResolutionStatus::EmptySelection;
        result.diagnostic = "The Data View dimension has no selectable values.";
        return result;
    }
    result.selectedPartitionIdentity = mapping.activeDataViewIdentity.empty()
        ? result.partitions.front().stableIdentity
        : mapping.activeDataViewIdentity;
    if (std::none_of(result.partitions.begin(), result.partitions.end(),
        [&](const auto& item)
        { return item.stableIdentity == result.selectedPartitionIdentity; }))
    {
        result.status = DataViewResolutionStatus::InvalidSelection;
        result.diagnostic = "The selected Data View is no longer available.";
        return result;
    }
    result.status = DataViewResolutionStatus::Ready;
    return result;
}

ResolvedChartPresentation ResolveSelectedDataViewPresentation(
    const TypedDataset& dataset, const DatasetChartMapping& mapping,
    std::optional<std::string> sourceResourceId)
{
    const auto views = ResolveDataViewPartitions(dataset, mapping);
    if (!views.IsReady())
    {
        ResolvedChartPresentation result;
        result.status = ResolvedChartPresentationStatus::InvalidMapping;
        result.diagnostic = views.diagnostic;
        return result;
    }
    const auto selected = std::find_if(views.partitions.begin(),
        views.partitions.end(), [&](const auto& item)
        { return item.stableIdentity == views.selectedPartitionIdentity; });
    TypedDataset subset;
    subset.schemaVersion = dataset.schemaVersion;
    subset.columns = dataset.columns;
    subset.sourceId = dataset.sourceId;
    subset.origin = dataset.origin;
    subset.lineage = dataset.lineage;
    subset.originalObservationCount = dataset.originalObservationCount;
    subset.rows.reserve(selected->sourceRowIds.size());
    const std::unordered_set<std::uint64_t> selectedRows(
        selected->sourceRowIds.begin(), selected->sourceRowIds.end());
    for (const auto& row : dataset.rows)
        if (selectedRows.contains(row.stableId))
            subset.rows.push_back(row);
    auto endpointMapping = mapping;
    endpointMapping.parallelPresentationMode =
        DatasetParallelPresentationMode::Combined;
    endpointMapping.activeSeriesIdentity.clear();
    return ResolveChartPresentation(subset, endpointMapping,
        std::move(sourceResourceId));
}

ResolvedChartPresentation ResolveDatasetChartView(const TypedDataset& dataset,
    const DatasetChartMapping& mapping,
    std::optional<std::string> sourceResourceId)
{
    if (mapping.parallelPresentationMode ==
            DatasetParallelPresentationMode::Tabbed &&
        mapping.tabType == DatasetTabType::DataView)
        return ResolveSelectedDataViewPresentation(dataset, mapping,
            std::move(sourceResourceId));
    auto result = ResolveChartPresentation(dataset, mapping, sourceResourceId);
    if (!result.IsReady() || mapping.parallelPresentationMode != DatasetParallelPresentationMode::Tabbed)
        return result;
    return ResolveParallelChartPresentation(result,
        {mapping.parallelPresentationMode, mapping.activeSeriesIdentity});
}

ResolvedChartPresentation ResolveDatasetChartView(const TypedDataset& dataset,
    const std::optional<DatasetFilterSpecification>& filter,
    const std::optional<DatasetGroupingSpecification>& grouping,
    const std::vector<DatasetOperationSpecification>& operations,
    const DatasetChartMapping& mapping,
    std::optional<std::string> sourceResourceId,
    ResolvedAnalysisData* resolvedAnalysis)
{
    auto analysis = ResolveAnalysisData(dataset, filter, grouping, operations,
        mapping.source);
    if (resolvedAnalysis) *resolvedAnalysis = analysis;
    if (!analysis.IsReady())
    {
        ResolvedChartPresentation failed;
        failed.status = ResolvedChartPresentationStatus::InvalidMapping;
        failed.diagnostic = analysis.diagnostic;
        return failed;
    }
    return ResolveDatasetChartView(analysis.dataset, mapping,
        std::move(sourceResourceId));
}
}
