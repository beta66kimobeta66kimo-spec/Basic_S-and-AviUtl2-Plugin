#include "Workflow/DataWorkflowNode.h"

#include <memory>
#include <utility>

namespace Workflow
{
namespace
{
class DataEvaluator final : public INodeEvaluator
{
public:
    DataEvaluator(ResourceId resourceId, WorkflowInstanceStore& store) noexcept
        : resourceId_(std::move(resourceId)), store_(&store) {}

    NodeEvaluationResult Evaluate(const NodeEvaluationContext&) const override
    {
        const auto* state = store_ ? store_->FindData(resourceId_) : nullptr;
        auto value = state ? RuntimeValue::Series(state->series) : std::nullopt;
        if (!value)
            return NodeEvaluationResult::Failure(EvaluationError::EvaluatorRejected,
                "Data source is empty or invalid.");
        NodeOutputs outputs;
        outputs.emplace(kDataSeriesOutputPortId, std::move(*value));
        return NodeEvaluationResult::Success(std::move(outputs));
    }
private:
    ResourceId resourceId_;
    WorkflowInstanceStore* store_ = nullptr;
};
}

bool RegisterDataWorkflowNode(WorkflowRuntime& runtime,
    WorkflowInstanceStore& store, NodeId nodeId, ResourceId resourceId,
    std::string label, std::string name)
{
    const NodeId stableNode = nodeId;
    const ResourceId stableResource = resourceId;
    WorkflowNode node(nodeId, "data", std::move(label), std::move(name));
    if (!node.SetDataReference({resourceId, ValueType::Series}) ||
        !node.AddPort({kDataSeriesOutputPortId, nodeId, PortDirection::Output,
            ValueType::Series, false, ConnectionCardinality::Multiple}) ||
        runtime.AddNode(std::move(node)) != NodeAddError::None)
        return false;
    if (store.RegisterDataNode(stableNode, stableResource) !=
        InstanceStateError::None ||
        !runtime.RegisterEvaluator(stableNode,
            std::make_shared<DataEvaluator>(stableResource, store)))
    {
        (void)store.RemoveNode(stableNode);
        (void)runtime.RemoveNode(stableNode);
        return false;
    }
    return true;
}
}
