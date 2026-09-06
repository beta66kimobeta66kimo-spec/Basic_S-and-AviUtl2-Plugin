#pragma once

#include "WorkflowInstanceState.h"
#include "WorkflowRuntime.h"

namespace Workflow
{
inline const PortId kHeatmapMatrixInputPortId{"matrix.in"};
inline const PortId kHeatmapVisualOutputPortId{"visual.out"};

[[nodiscard]] bool RegisterHeatmapWorkflowNode(WorkflowRuntime& runtime,
    WorkflowInstanceStore& store, NodeId nodeId, ResourceId outputResourceId,
    std::string label = "Heatmap", std::string name = "Heatmap");
}
