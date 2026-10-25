#include "DatasetPipelineInspection.h"
#include "DataViewPresentation.h"

#include <algorithm>

namespace DataModel
{
namespace
{
DatasetPipelinePreview BoundedPreview(const TypedDataset& dataset,
    std::size_t maximumRows, std::size_t maximumColumns,
    const std::vector<ResolvedAnalysisRowProvenance>* provenance = nullptr)
{
    DatasetPipelinePreview result;
    result.totalColumnCount = dataset.columns.size();
    result.totalRowCount = dataset.rows.size();
    const auto columns = (std::min)(maximumColumns, dataset.columns.size());
    const auto rows = (std::min)(maximumRows, dataset.rows.size());
    result.columns.assign(dataset.columns.begin(),
        dataset.columns.begin() + static_cast<std::ptrdiff_t>(columns));
    result.rows.reserve(rows);
    for (std::size_t row = 0; row < rows; ++row)
    {
        DatasetPipelinePreviewRow preview;
        preview.stableRowId = dataset.rows[row].stableId;
        if (provenance && row < provenance->size())
        {
            preview.sourceRowIds = (*provenance)[row].sourceRowIds;
            preview.groupIdentity = (*provenance)[row].groupIdentity;
        }
        const auto cells = (std::min)(columns, dataset.rows[row].cells.size());
        preview.cells.assign(dataset.rows[row].cells.begin(),
            dataset.rows[row].cells.begin() + static_cast<std::ptrdiff_t>(cells));
        result.rows.push_back(std::move(preview));
    }
    result.columnsTruncated = columns < dataset.columns.size();
    result.rowsTruncated = rows < dataset.rows.size();
    return result;
}

void AddAnalysisRole(std::vector<DatasetColumnSemanticRole>& columns,
    const std::string& id, DatasetAnalysisRole role)
{
    const auto found = std::find_if(columns.begin(), columns.end(),
        [&](const auto& column) { return column.columnId == id; });
    if (found != columns.end() &&
        std::find(found->analysisRoles.begin(), found->analysisRoles.end(), role) ==
            found->analysisRoles.end())
        found->analysisRoles.push_back(role);
}

DatasetPipelineStage ResolveStage(const TypedDataset& dataset,
    const std::optional<DatasetFilterSpecification>& filter,
    const std::optional<DatasetGroupingSpecification>& grouping,
    const std::vector<DatasetOperationSpecification>& operations,
    DatasetChartSource source, DatasetPipelineStageKind kind,
    bool configured, bool selected, std::size_t maximumRows,
    std::size_t maximumColumns)
{
    DatasetPipelineStage stage;
    stage.kind = kind;
    stage.selectedForChart = selected;
    stage.inputRowCount = dataset.rows.size();
    stage.inputColumnCount = dataset.columns.size();
    if (!configured)
    {
        stage.status = DatasetPipelineStageStatus::Inactive;
        stage.diagnostic = "Not configured.";
        return stage;
    }
    const auto resolved = ResolveAnalysisData(dataset, filter, grouping,
        operations, source);
    if (!resolved.IsReady())
    {
        stage.status = DatasetPipelineStageStatus::Invalid;
        stage.diagnostic = resolved.diagnostic;
        return stage;
    }
    stage.status = DatasetPipelineStageStatus::Ready;
    stage.outputRowCount = resolved.dataset.rows.size();
    stage.outputColumnCount = resolved.dataset.columns.size();
    stage.preview = BoundedPreview(resolved.dataset, maximumRows,
        maximumColumns, &resolved.provenance);
    return stage;
}
}

DatasetPipelineInspection InspectDatasetPipeline(
    const TypedDataset& materializedDataset,
    const std::optional<DatasetFilterSpecification>& filter,
    const std::optional<DatasetGroupingSpecification>& grouping,
    const std::vector<DatasetOperationSpecification>& operations,
    const DatasetChartMapping& mapping, std::size_t maximumPreviewRows,
    std::size_t maximumPreviewColumns)
{
    DatasetPipelineInspection result;
    result.datasetIdentity = materializedDataset.sourceId;
    result.selectedSource = mapping.source;
    result.stages.push_back(ResolveStage(materializedDataset, filter, grouping,
        operations, DatasetChartSource::Original,
        DatasetPipelineStageKind::Original, true,
        mapping.source == DatasetChartSource::Original, maximumPreviewRows,
        maximumPreviewColumns));
    result.stages.push_back(ResolveStage(materializedDataset, filter, grouping,
        operations, DatasetChartSource::Derived,
        DatasetPipelineStageKind::Derived, !operations.empty(),
        mapping.source == DatasetChartSource::Derived, maximumPreviewRows,
        maximumPreviewColumns));
    result.stages.push_back(ResolveStage(materializedDataset, filter, grouping,
        operations, DatasetChartSource::Filtered,
        DatasetPipelineStageKind::Filtered, filter.has_value(),
        mapping.source == DatasetChartSource::Filtered, maximumPreviewRows,
        maximumPreviewColumns));
    result.stages.push_back(ResolveStage(materializedDataset, filter, grouping,
        operations, DatasetChartSource::GroupedAggregated,
        DatasetPipelineStageKind::GroupedAggregated, grouping.has_value(),
        mapping.source == DatasetChartSource::GroupedAggregated,
        maximumPreviewRows, maximumPreviewColumns));

    // Stage inputs describe the actual ordered data flow, not the canonical
    // source size repeated at every row of the inspector.
    std::size_t previousRows = result.stages.front().outputRowCount;
    std::size_t previousColumns = result.stages.front().outputColumnCount;
    for (std::size_t index = 1; index < result.stages.size(); ++index)
    {
        auto& stage = result.stages[index];
        stage.inputRowCount = previousRows;
        stage.inputColumnCount = previousColumns;
        if (stage.status == DatasetPipelineStageStatus::Ready)
        {
            previousRows = stage.outputRowCount;
            previousColumns = stage.outputColumnCount;
        }
    }

    const auto selected = ResolveAnalysisData(materializedDataset, filter,
        grouping, operations, mapping.source);
    DatasetPipelineStage mappingStage;
    mappingStage.kind = DatasetPipelineStageKind::ChartMapping;
    mappingStage.selectedForChart = true;
    if (selected.IsReady())
    {
        result.mappingValidation = ValidateDatasetChartMapping(
            selected.dataset, mapping);
        mappingStage.inputRowCount = selected.dataset.rows.size();
        mappingStage.inputColumnCount = selected.dataset.columns.size();
        const auto presentation = ResolveDatasetChartView(selected.dataset,
            mapping, materializedDataset.sourceId);
        mappingStage.outputRowCount = presentation.categories.size();
        mappingStage.outputColumnCount = presentation.series.size();
        mappingStage.status = result.mappingValidation.IsValid() &&
            presentation.IsReady() ? DatasetPipelineStageStatus::Ready
                                   : DatasetPipelineStageStatus::Invalid;
        mappingStage.diagnostic = !result.mappingValidation.IsValid()
            ? result.mappingValidation.diagnostic : presentation.diagnostic;
        mappingStage.preview = BoundedPreview(selected.dataset,
            maximumPreviewRows, maximumPreviewColumns,
            &selected.provenance);
        for (const auto& column : selected.dataset.columns)
            result.columns.push_back({column.id,
                column.displayName.empty() ? column.id : column.displayName,
                column.valueType, column.role, {}, {}});
        for (auto& column : result.columns)
            column.analysisRoles.push_back(DatasetAnalysisRole::Source);
        for (const auto& binding : result.mappingValidation.resolvedBindings)
        {
            const auto found = std::find_if(result.columns.begin(),
                result.columns.end(), [&](const auto& column)
                { return column.columnId == binding.columnId; });
            if (found != result.columns.end())
                found->chartRoles.push_back(binding.role);
        }
    }
    else
    {
        mappingStage.status = DatasetPipelineStageStatus::Invalid;
        mappingStage.diagnostic = selected.diagnostic;
    }
    result.stages.push_back(std::move(mappingStage));

    for (const auto& operation : operations)
    {
        for (const auto& id : operation.inputColumnIds)
            AddAnalysisRole(result.columns, id,
                DatasetAnalysisRole::DerivedInput);
        AddAnalysisRole(result.columns, operation.outputColumnId,
            DatasetAnalysisRole::DerivedOutput);
    }
    if (filter)
        AddAnalysisRole(result.columns, filter->columnId,
            DatasetAnalysisRole::FilterPredicate);
    if (grouping)
    {
        AddAnalysisRole(result.columns, grouping->dimensionColumnId,
            DatasetAnalysisRole::GroupDimension);
        AddAnalysisRole(result.columns, grouping->valueColumnId,
            DatasetAnalysisRole::AggregateValue);
        if (mapping.source == DatasetChartSource::GroupedAggregated)
            for (const auto& column : result.columns)
                if (column.columnId != grouping->dimensionColumnId)
                    AddAnalysisRole(result.columns, column.columnId,
                        DatasetAnalysisRole::AggregateOutput);
    }
    return result;
}
}
