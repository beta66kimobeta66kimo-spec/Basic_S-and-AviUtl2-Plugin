#pragma once

#include "DatasetInspection.h"
#include "Workflow/WorkflowInstanceState.h"
#include "Workflow/WorkflowNode.h"
#include "Workflow/WorkflowRuntime.h"
#include "Statistics.h"

#include <algorithm>
#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace Workflow
{
enum class WorkflowInspectorExecutionState
{
    NotEvaluated,
    Dirty,
    Evaluating,
    Succeeded,
    Failed,
    Blocked
};

struct WorkflowInspectorPort
{
    PortId id;
    ValueType type = ValueType::Scalar;
    bool required = false;
};

struct WorkflowInspectorDatasetPreview
{
    ResourceId resourceId;
    bool input = false;
    std::size_t rowCount = 0;
    std::size_t columnCount = 0;
    std::vector<std::string> columnNames;
    std::vector<DataModel::DatasetValueType> columnTypes;
    std::vector<std::vector<std::string>> rows;
    bool columnsTruncated = false;
    bool rowsTruncated = false;
};

struct WorkflowInspectorPresentation
{
    WorkflowInspectorExecutionState execution =
        WorkflowInspectorExecutionState::NotEvaluated;
    std::string diagnostic;
    std::vector<WorkflowInspectorPort> inputs;
    std::vector<WorkflowInspectorPort> outputs;
    std::optional<WorkflowInspectorDatasetPreview> dataset;
    std::optional<StatisticsSummary> statistics;
};

[[nodiscard]] inline WorkflowInspectorExecutionState
ResolveWorkflowInspectorExecutionState(const NodeExecutionStatus* status) noexcept
{
    if (!status) return WorkflowInspectorExecutionState::NotEvaluated;
    switch (status->state)
    {
    case NodeExecutionState::Dirty:
        return WorkflowInspectorExecutionState::Dirty;
    case NodeExecutionState::Evaluating:
        return WorkflowInspectorExecutionState::Evaluating;
    case NodeExecutionState::Succeeded:
        return WorkflowInspectorExecutionState::Succeeded;
    case NodeExecutionState::Failed:
        return WorkflowInspectorExecutionState::Failed;
    case NodeExecutionState::Blocked:
        return WorkflowInspectorExecutionState::Blocked;
    }
    return WorkflowInspectorExecutionState::NotEvaluated;
}

// Builds a bounded, presentation-only projection. It never copies the entire
// Dataset, mutates Workflow state, or substitutes display labels for stable IDs.
[[nodiscard]] inline WorkflowInspectorPresentation
ResolveWorkflowInspectorPresentation(const WorkflowNode& node,
    const NodeExecutionStatus* status, const WorkflowInstanceStore& store,
    const WorkflowGraph* graph = nullptr, std::size_t maximumColumns = 4,
    std::size_t maximumRows = 3, const WorkflowRuntime* runtime = nullptr)
{
    WorkflowInspectorPresentation result;
    result.execution = ResolveWorkflowInspectorExecutionState(status);
    if (status) result.diagnostic = status->message;
    for (const auto& port : node.Ports())
    {
        WorkflowInspectorPort projected{port.id, port.type, port.required};
        (port.direction == PortDirection::Input
            ? result.inputs : result.outputs).push_back(std::move(projected));
    }
    if (runtime)
        for (const auto& port : node.Ports())
            if (port.direction == PortDirection::Output &&
                port.type == ValueType::StatisticsResult)
                if (const auto* value = runtime->Output(node.Id(), port.id))
                    if (const auto* summary = value->AsStatistics())
                        result.statistics = *summary;

    const DataResourceState* resource = node.Data()
        ? store.FindData(node.Data()->resourceId)
        : store.FindDataForNode(node.Id());
    bool inputResource = false;
    if (!resource && graph)
    {
        for (const auto& [connectionId, connection] : graph->Connections())
        {
            (void)connectionId;
            if (connection.targetNodeId != node.Id()) continue;
            resource = store.FindDataForNode(connection.sourceNodeId);
            if (resource) { inputResource = true; break; }
        }
    }
    if (!resource) return result;
    const DataModel::TypedDataset* dataset = store.ResolveDataset(*resource);
    if (!dataset) return result;

    WorkflowInspectorDatasetPreview preview;
    preview.resourceId = resource->resourceId;
    preview.input = inputResource;
    preview.rowCount = dataset->rows.size();
    preview.columnCount = dataset->columns.size();
    const std::size_t columns = (std::min)(maximumColumns,
        dataset->columns.size());
    const std::size_t rows = (std::min)(maximumRows, dataset->rows.size());
    preview.columnsTruncated = columns < dataset->columns.size();
    preview.rowsTruncated = rows < dataset->rows.size();
    preview.columnNames.reserve(columns);
    preview.columnTypes.reserve(columns);
    for (std::size_t column = 0; column < columns; ++column)
    {
        const auto& metadata = dataset->columns[column];
        preview.columnNames.push_back(metadata.displayName.empty()
            ? metadata.id : metadata.displayName);
        preview.columnTypes.push_back(metadata.valueType);
    }
    preview.rows.reserve(rows);
    for (std::size_t rowIndex = 0; rowIndex < rows; ++rowIndex)
    {
        std::vector<std::string> projected;
        projected.reserve(columns);
        const auto& row = dataset->rows[rowIndex];
        for (std::size_t column = 0; column < columns; ++column)
            projected.push_back(column < row.cells.size()
                ? DataModel::FormatDatasetCell(dataset->columns[column],
                    row.cells[column])
                : std::string{"<absent>"});
        preview.rows.push_back(std::move(projected));
    }
    result.dataset = std::move(preview);
    return result;
}
}
