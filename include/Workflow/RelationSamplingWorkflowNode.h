#pragma once

#include "RelationDatasetSampling.h"
#include "RelationSamplingState.h"
#include "WorkflowRuntime.h"

#include <memory>
#include <string>

namespace Workflow
{
inline const PortId kRelationSamplingInputPortId{"relation.in"};
inline const PortId kRelationSamplingDatasetOutputPortId{"dataset.out"};

class RelationSamplingNodeController
{
public:
    RelationSamplingNodeController(NodeId nodeId,
        std::shared_ptr<RelationSamplingNodeState> state,
        WorkflowRuntime& runtime) noexcept;

    [[nodiscard]] const RelationSamplingNodeState& State() const noexcept;
    [[nodiscard]] bool Apply(
        Mathematics::RelationSamplingSpecification specification);

private:
    NodeId nodeId_;
    std::shared_ptr<RelationSamplingNodeState> state_;
    WorkflowRuntime* runtime_ = nullptr;
};

[[nodiscard]] bool RegisterRelationSamplingWorkflowNode(
    WorkflowRuntime& runtime, NodeId nodeId,
    std::shared_ptr<RelationSamplingNodeState> state,
    std::string label = "Relation Sampling",
    std::string name = "Relation Sampling");

[[nodiscard]] std::string SerializeRelationSamplingSpecification(
    const Mathematics::RelationSamplingSpecification& specification);
[[nodiscard]] bool DeserializeRelationSamplingSpecification(
    std::string_view serialized,
    Mathematics::RelationSamplingSpecification& specification);
}
