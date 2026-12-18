#include "DatasetChartAdapter.h"
#include "DatasetInspection.h"
#include "ValidatedChartInput.h"

#include <algorithm>
#include <cmath>
#include <set>
#include <sstream>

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

std::optional<std::size_t> FindRole(const TypedDataset& dataset,
    DatasetColumnRole role, std::string_view preferred = {}) noexcept
{
    if (!preferred.empty())
        for (std::size_t index = 0; index < dataset.columns.size(); ++index)
            if (dataset.columns[index].role == role &&
                dataset.columns[index].id == preferred) return index;
    for (std::size_t index = 0; index < dataset.columns.size(); ++index)
        if (dataset.columns[index].role == role) return index;
    return std::nullopt;
}

std::string ProvenanceSeriesId(const DatasetRow& row)
{
    if (!row.provenance.branchId.empty()) return row.provenance.branchId;
    if (!row.provenance.relationId.empty()) return row.provenance.relationId;
    return "series.default";
}

std::string NumericGroupId(const DatasetCell& cell)
{
    if(const auto integer=cell.IntegerValue())return "group."+std::to_string(*integer);
    std::ostringstream stream;
    stream.precision(17);
    stream << cell.value;
    return "group." + stream.str();
}

bool AcceptsRole(DatasetChartMappingRole role, DatasetValueType type) noexcept
{
    switch (role)
    {
    case DatasetChartMappingRole::X:
    case DatasetChartMappingRole::Y:
    case DatasetChartMappingRole::Value:
        return IsAnalyticalNumeric(type);
    case DatasetChartMappingRole::Category:
    case DatasetChartMappingRole::Facet:
        return type == DatasetValueType::Categorical ||
            type == DatasetValueType::Ordinal;
    case DatasetChartMappingRole::Group:
    case DatasetChartMappingRole::Series:
        // Numeric group IDs remain supported for legacy mappings. New typed
        // mappings can preserve category/ordinal identity without coercion.
        return IsAnalyticalNumeric(type) ||
            type == DatasetValueType::Categorical ||
            type == DatasetValueType::Ordinal;
    case DatasetChartMappingRole::Time:
        return type == DatasetValueType::Temporal;
    case DatasetChartMappingRole::Label:
        return type == DatasetValueType::Textual ||
            type == DatasetValueType::Categorical ||
            type == DatasetValueType::Ordinal;
    }
    return false;
}

void AppendBinding(std::vector<DatasetChartMappingBinding>& bindings,
    DatasetChartMappingRole role, const std::string& columnId)
{
    if (!columnId.empty()) bindings.push_back({role, columnId});
}

std::string ColumnDisplayName(const TypedDataset& dataset,
    const std::string& id)
{
    const auto column = FindColumn(dataset, id);
    if (!column) return id;
    const auto& metadata = dataset.columns[*column];
    return metadata.displayName.empty() ? metadata.id : metadata.displayName;
}
}

DatasetChartMappingValidation ValidateDatasetChartMapping(
    const TypedDataset& dataset, const DatasetChartMapping& mapping)
{
    return Detail::ValidatedChartInput(dataset).Validate(mapping);
}

DatasetChartMappingValidation Detail::ValidatedChartInput::Validate(const DatasetChartMapping& mapping) const
{
    DatasetChartMappingValidation result;
    if (!valid)
    {
        result.diagnostic = "Dataset is invalid.";
        return result;
    }

    AppendBinding(result.resolvedBindings, DatasetChartMappingRole::X,
        mapping.xColumnId);
    AppendBinding(result.resolvedBindings, DatasetChartMappingRole::Y,
        mapping.yColumnId);
    for (const auto& id : mapping.additionalValueColumnIds)
        AppendBinding(result.resolvedBindings, DatasetChartMappingRole::Value, id);
    AppendBinding(result.resolvedBindings, DatasetChartMappingRole::Category,
        mapping.categoryColumnId);
    AppendBinding(result.resolvedBindings, DatasetChartMappingRole::Group,
        mapping.groupColumnId);
    AppendBinding(result.resolvedBindings, DatasetChartMappingRole::Series,
        mapping.seriesColumnId);
    AppendBinding(result.resolvedBindings, DatasetChartMappingRole::Time,
        mapping.timeColumnId);
    AppendBinding(result.resolvedBindings, DatasetChartMappingRole::Label,
        mapping.labelColumnId);
    AppendBinding(result.resolvedBindings, DatasetChartMappingRole::Facet,
        mapping.facetColumnId);

    const std::string& axisDimension = mapping.xColumnId.empty()
        ? mapping.categoryColumnId : mapping.xColumnId;
    if (!axisDimension.empty() &&
        (axisDimension == mapping.yColumnId ||
            std::find(mapping.additionalValueColumnIds.begin(),
                mapping.additionalValueColumnIds.end(), axisDimension) !=
                mapping.additionalValueColumnIds.end()))
    {
        result.status =
            DatasetChartMappingValidationStatus::ConflictingRoleSelection;
        result.diagnostic =
            "The X/category dimension cannot also be a Y/value series.";
        result.conflictingColumnId = axisDimension;
        result.conflictingColumnDisplayName = ColumnDisplayName(dataset,
            axisDimension);
        result.conflictingRoles.push_back(mapping.xColumnId.empty()
            ? DatasetChartMappingRole::Category
            : DatasetChartMappingRole::X);
        result.conflictingRoles.push_back(axisDimension == mapping.yColumnId
            ? DatasetChartMappingRole::Y
            : DatasetChartMappingRole::Value);
        result.resolutionHint = axisDimension == mapping.yColumnId
            ? "Choose a different Primary Y column in Data Source & Mapping."
            : "Open Series & Presentation and deselect this Additional Y series.";
        return result;
    }

    if (mapping.mode == DatasetChartMappingMode::Explicit &&
        mapping.yColumnId.empty() && mapping.additionalValueColumnIds.empty())
    {
        result.status = DatasetChartMappingValidationStatus::MissingRequiredSelection;
        result.diagnostic = "Explicit mapping requires a primary value selection.";
        return result;
    }

    std::set<std::pair<DatasetChartMappingRole, std::string>> exact;
    std::set<std::string> values;
    for (const auto& binding : result.resolvedBindings)
    {
        const auto column = FindColumn(dataset, binding.columnId);
        if (!column)
        {
            result.status = DatasetChartMappingValidationStatus::MissingColumn;
            result.diagnostic = "A selected Dataset column no longer exists.";
            result.conflictingColumnId = binding.columnId;
            result.conflictingColumnDisplayName = binding.columnId;
            result.conflictingRoles = {binding.role};
            result.resolutionHint =
                "Select a column that exists in the currently resolved pipeline stage.";
            return result;
        }
        if (!AcceptsRole(binding.role, dataset.columns[*column].valueType))
        {
            result.status = DatasetChartMappingValidationStatus::IncompatibleColumn;
            result.diagnostic = "A selected Dataset column has an incompatible physical type.";
            result.conflictingColumnId = binding.columnId;
            result.conflictingColumnDisplayName = ColumnDisplayName(dataset,
                binding.columnId);
            result.conflictingRoles = {binding.role};
            result.resolutionHint =
                "Choose a column whose physical type is compatible with this role.";
            return result;
        }
        if(dataset.columns[*column].valueType==DatasetValueType::Int64 &&
            (binding.role==DatasetChartMappingRole::X || binding.role==DatasetChartMappingRole::Y || binding.role==DatasetChartMappingRole::Value))
            for(const auto& row:dataset.rows)if(row.cells[*column].status==DatasetCellStatus::Finite && !ExactNumericProjection(row.cells[*column]))
            {result.status=DatasetChartMappingValidationStatus::IncompatibleColumn;
             result.diagnostic="Selected Int64 column exceeds exact Float64 rendering range.";
             result.conflictingColumnId=binding.columnId;return result;}
        if (!exact.emplace(binding.role, binding.columnId).second)
        {
            result.status = DatasetChartMappingValidationStatus::DuplicateColumnSelection;
            result.diagnostic = "The same column is selected twice for one mapping role.";
            return result;
        }
        if (binding.role == DatasetChartMappingRole::Y ||
            binding.role == DatasetChartMappingRole::Value)
        {
            if (!values.emplace(binding.columnId).second)
            {
                result.status = DatasetChartMappingValidationStatus::DuplicateColumnSelection;
                result.diagnostic = "The same value column is selected more than once.";
                result.conflictingColumnId = binding.columnId;
                result.conflictingColumnDisplayName = ColumnDisplayName(dataset,
                    binding.columnId);
                result.conflictingRoles = {DatasetChartMappingRole::Y,
                    DatasetChartMappingRole::Value};
                result.resolutionHint =
                    "Open Series & Presentation and remove the duplicate Additional Y selection.";
                return result;
            }
        }
    }
    if (!mapping.groupColumnId.empty() && !mapping.seriesColumnId.empty())
    {
        result.status = DatasetChartMappingValidationStatus::ConflictingRoleSelection;
        result.diagnostic = "Group and Series selections are alternative series authorities.";
        return result;
    }
    if (mapping.tabType == DatasetTabType::DataView)
    {
        const auto dimension = FindColumn(dataset,
            mapping.dataViewDimensionColumnId);
        if (!dimension)
        {
            result.status = DatasetChartMappingValidationStatus::MissingColumn;
            result.diagnostic = "The Data View dimension column no longer exists.";
            return result;
        }
        const auto type = dataset.columns[*dimension].valueType;
        if (!IsAnalyticalNumeric(type) && type != DatasetValueType::Boolean &&
            type != DatasetValueType::Categorical &&
            type != DatasetValueType::Ordinal &&
            type != DatasetValueType::Temporal &&
            type != DatasetValueType::Textual)
        {
            result.status = DatasetChartMappingValidationStatus::IncompatibleColumn;
            result.diagnostic = "The Data View dimension type is unsupported.";
            return result;
        }
    }
    if (mapping.parallelPresentationMode <
            DatasetParallelPresentationMode::Combined ||
        mapping.parallelPresentationMode >
            DatasetParallelPresentationMode::Comparison ||
        mapping.barLayoutMode < DatasetBarLayoutMode::Grouped ||
        mapping.barLayoutMode > DatasetBarLayoutMode::Stacked ||
        mapping.histogramMode < DatasetHistogramMode::None ||
        mapping.histogramMode > DatasetHistogramMode::Density ||
        mapping.tabType < DatasetTabType::Series ||
        mapping.tabType > DatasetTabType::DataView ||
        mapping.dataViewOrdering < DatasetViewOrdering::SourceOrder ||
        mapping.dataViewOrdering > DatasetViewOrdering::KeyAscending ||
        mapping.dataViewMissingKeyPolicy < DatasetMissingKeyPolicy::Exclude ||
        mapping.dataViewMissingKeyPolicy > DatasetMissingKeyPolicy::SeparateTab ||
        mapping.dataViewTransitionEffect < DatasetViewTransitionEffect::None ||
        mapping.dataViewTransitionEffect > DatasetViewTransitionEffect::Reveal ||
        mapping.dataViewTransitionDurationMilliseconds > 60000 ||
        mapping.dataViewTransitionEasing < 0 ||
        mapping.dataViewTransitionEasing > 3 ||
        (mapping.tabType == DatasetTabType::DataView &&
            mapping.dataViewDimensionColumnId.empty()) ||
        mapping.histogramBinCount < 1 || mapping.histogramBinCount > 512 ||
        mapping.histogramEdges.size() > 513 ||
        (!mapping.histogramEdges.empty() &&
            (mapping.histogramEdges.size() < 2 ||
             !std::all_of(mapping.histogramEdges.begin(),
                mapping.histogramEdges.end(),
                [](double value) { return std::isfinite(value); }) ||
             std::adjacent_find(mapping.histogramEdges.begin(),
                mapping.histogramEdges.end(),
                [](double left, double right)
                { return !(right > left); }) != mapping.histogramEdges.end())) ||
        (mapping.histogramMode != DatasetHistogramMode::None &&
            mapping.barLayoutMode != DatasetBarLayoutMode::Grouped))
    {
        result.status =
            DatasetChartMappingValidationStatus::InvalidPresentationSettings;
        result.diagnostic =
            "Dataset presentation settings are invalid or semantically incompatible.";
        return result;
    }
    result.status = DatasetChartMappingValidationStatus::Valid;
    return result;
}

std::optional<DatasetChartMapping> ResolveAutomaticChartMapping(
    const TypedDataset& dataset) noexcept
{
    if (!dataset.IsValid()) return std::nullopt;
    DatasetChartMapping result;
    result.mode = DatasetChartMappingMode::Auto;

    const auto parameter = FindRole(dataset, DatasetColumnRole::Parameter);
    const auto namedX = FindColumn(dataset, "x");
    const auto namedY = FindColumn(dataset, "y");
    if (parameter && namedX && namedY && *namedX != *namedY)
    {
        result.xColumnId = dataset.columns[*namedX].id;
        result.yColumnId = dataset.columns[*namedY].id;
        return result;
    }

    const auto independent = FindRole(dataset,
        DatasetColumnRole::IndependentVariable);
    const auto dependent = FindRole(dataset,
        DatasetColumnRole::DependentVariable);
    if (!independent || !dependent || *independent == *dependent)
        return std::nullopt;
    result.xColumnId = dataset.columns[*independent].id;
    result.yColumnId = dataset.columns[*dependent].id;
    return result;
}

DatasetChartAdaptation AdaptDatasetForChart(const TypedDataset& dataset,
    const DatasetChartMapping& requested)
{
    DatasetChartAdaptation result;
    if (!dataset.IsValid())
    {
        result.diagnostic = "Dataset is invalid.";
        return result;
    }
    if (!requested.additionalValueColumnIds.empty())
    {
        result.status = DatasetChartAdaptationStatus::UnsupportedMultipleValueColumns;
        result.diagnostic = "The legacy single-series adapter cannot consume multiple value columns.";
        return result;
    }
    if (!requested.categoryColumnId.empty() ||
        !requested.seriesColumnId.empty() ||
        !requested.timeColumnId.empty() ||
        !requested.labelColumnId.empty() ||
        !requested.facetColumnId.empty() ||
        requested.parallelPresentationMode !=
            DatasetParallelPresentationMode::Combined ||
        !requested.activeSeriesIdentity.empty() ||
        requested.barLayoutMode != DatasetBarLayoutMode::Grouped ||
        requested.histogramMode != DatasetHistogramMode::None ||
        requested.histogramBinCount != 10 ||
        !requested.histogramEdges.empty() ||
        requested.tabType != DatasetTabType::Series ||
        !requested.dataViewDimensionColumnId.empty() ||
        !requested.activeDataViewIdentity.empty() ||
        requested.dataViewOrdering != DatasetViewOrdering::SourceOrder ||
        requested.dataViewMissingKeyPolicy != DatasetMissingKeyPolicy::Exclude ||
        requested.dataViewTransitionEffect !=
            DatasetViewTransitionEffect::Crossfade ||
        requested.dataViewTransitionDurationMilliseconds != 300 ||
        requested.dataViewTransitionEasing != 3)
    {
        result.status = DatasetChartAdaptationStatus::UnsupportedSemanticMapping;
        result.diagnostic = "The legacy flat chart transport cannot preserve the selected semantic mapping.";
        return result;
    }
    DatasetChartMapping mapping = requested;
    if (mapping.mode == DatasetChartMappingMode::Auto)
    {
        const auto automatic = ResolveAutomaticChartMapping(dataset);
        if (!automatic)
        {
            result.status = DatasetChartAdaptationStatus::MissingXColumn;
            result.diagnostic = "Dataset schema has no deterministic X/Y mapping.";
            return result;
        }
        mapping = *automatic;
    }
    const auto x = FindColumn(dataset, mapping.xColumnId);
    const auto y = FindColumn(dataset, mapping.yColumnId);
    const auto group = mapping.groupColumnId.empty()
        ? std::optional<std::size_t>{} : FindColumn(dataset, mapping.groupColumnId);
    if (!x)
    {
        result.status = DatasetChartAdaptationStatus::MissingXColumn;
        result.diagnostic = "Selected X column no longer exists.";
        return result;
    }
    if (!y)
    {
        result.status = DatasetChartAdaptationStatus::MissingYColumn;
        result.diagnostic = "Selected Y column no longer exists.";
        return result;
    }
    if (!mapping.groupColumnId.empty() && !group)
    {
        result.status = DatasetChartAdaptationStatus::MissingGroupColumn;
        result.diagnostic = "Selected group column no longer exists.";
        return result;
    }
    if (!IsAnalyticalNumeric(dataset.columns[*x].valueType) ||
        !IsAnalyticalNumeric(dataset.columns[*y].valueType) ||
        (group && !IsAnalyticalNumeric(dataset.columns[*group].valueType)))
    {
        result.status = DatasetChartAdaptationStatus::IncompatibleColumn;
        result.diagnostic = "Chart mapping requires numeric columns.";
        return result;
    }

    DatasetChartData adapted;
    adapted.resolvedMapping = mapping;
    DatasetChartSegment current;
    std::string currentSeries;
    const auto finish = [&]
    {
        if (!current.data.points.empty())
            adapted.segments.push_back(std::move(current));
        current = {};
        currentSeries.clear();
    };
    for (const DatasetRow& row : dataset.rows)
    {
        const DatasetCell& xCell = row.cells[*x];
        const DatasetCell& yCell = row.cells[*y];
        std::string series = ProvenanceSeriesId(row);
        bool groupValid = true;
        if (group)
        {
            const DatasetCell& groupCell = row.cells[*group];
            groupValid = groupCell.HasFiniteValue() || groupCell.IntegerValue().has_value();
            if (groupValid) series = NumericGroupId(groupCell);
        }
        const auto projectedX=ExactNumericProjection(xCell),projectedY=ExactNumericProjection(yCell);
        if((xCell.IntegerValue()&&!projectedX)||(yCell.IntegerValue()&&!projectedY))
        {result.status=DatasetChartAdaptationStatus::IncompatibleColumn;result.diagnostic="Int64 exceeds exact Float64 rendering range.";return result;}
        if (!groupValid || !projectedX || !projectedY)
        {
            finish();
            continue;
        }
        if (!current.data.points.empty() && series != currentSeries) finish();
        if (current.data.points.empty())
        {
            current.seriesId = series;
            currentSeries = series;
        }
        current.data.points.push_back({*projectedX, *projectedY});
        current.sourceRowIds.push_back(row.stableId);
        ++adapted.finitePointCount;
    }
    finish();
    if (adapted.finitePointCount == 0)
    {
        result.status = DatasetChartAdaptationStatus::NoFinitePoints;
        result.diagnostic = "Mapped Dataset has no finite chart points.";
        return result;
    }
    result.status = DatasetChartAdaptationStatus::Ready;
    result.data = std::move(adapted);
    return result;
}
}
