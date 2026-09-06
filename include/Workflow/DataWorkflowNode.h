#pragma once

#include "WorkflowInstanceState.h"
#include "WorkflowRuntime.h"

namespace Workflow
{
inline const PortId kDataSeriesOutputPortId{"series.out"};

[[nodiscard]] bool RegisterDataWorkflowNode(WorkflowRuntime& runtime,
    WorkflowInstanceStore& store, NodeId nodeId, ResourceId resourceId,
    std::string label = "Data", std::string name = "Data");
}
