#pragma once

#include "WorkflowInstanceState.h"
#include "WorkflowRuntime.h"

namespace Workflow
{
inline const PortId kDataSeriesOutputPortId{"series.out"};
inline const PortId kDataDatasetOutputPortId{"dataset.out"};

[[nodiscard]] bool RegisterDataWorkflowNode(WorkflowRuntime& runtime,
    WorkflowInstanceStore& store, NodeId nodeId, ResourceId resourceId,
    std::string label = "Data", std::string name = "Data");
[[nodiscard]] bool RegisterDatasetWorkflowNode(WorkflowRuntime& runtime,
    WorkflowInstanceStore& store, NodeId nodeId, ResourceId resourceId,
    DataModel::TypedDataset dataset, std::string label = "Data",
    std::string name = "Data");
}
