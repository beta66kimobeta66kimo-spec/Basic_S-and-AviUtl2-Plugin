#pragma once

#include "DataTransformationPipeline.h"
#include "DatasetStatistics.h"
#include "WorkflowRuntime.h"

#include <memory>
#include <string>

namespace Workflow
{
inline const PortId kDatasetTransformInputPortId{"dataset.in"};
inline const PortId kDatasetTransformSecondaryInputPortId{"dataset.right"};
inline const PortId kDatasetTransformOutputPortId{"dataset.out"};
inline const PortId kDatasetStatisticsInputPortId{"dataset.in"};
inline const PortId kDatasetStatisticsOutputPortId{"statistics.out"};

struct DatasetTransformationNodeState
{
    DataModel::TransformationPipeline pipeline;
    std::uint64_t revision = 0;
};

struct DatasetStatisticsNodeState
{
    std::string columnId;
    std::vector<double> percentiles{0.25, 0.5, 0.75};
    DataModel::MissingValuePolicy missingPolicy =
        DataModel::MissingValuePolicy::Exclude;
    std::uint64_t revision = 0;
};

[[nodiscard]] bool RegisterDatasetTransformationWorkflowNode(
    WorkflowRuntime& runtime, NodeId nodeId,
    std::shared_ptr<DatasetTransformationNodeState> state,
    std::string label = "Transform Dataset",
    std::string name = "Transform Dataset");

[[nodiscard]] bool RegisterDatasetStatisticsWorkflowNode(
    WorkflowRuntime& runtime, NodeId nodeId,
    std::shared_ptr<DatasetStatisticsNodeState> state,
    std::string label = "Descriptive Statistics",
    std::string name = "Descriptive Statistics");
}
