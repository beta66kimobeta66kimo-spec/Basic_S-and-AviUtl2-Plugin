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
    DataEvaluator(ResourceId resourceId, ValueType type,
        PortId outputPort, WorkflowInstanceStore& store) noexcept
        : resourceId_(std::move(resourceId)), type_(type),
          outputPort_(std::move(outputPort)), store_(&store) {}

    NodeEvaluationResult Evaluate(const NodeEvaluationContext&) const override
    {
        auto value = store_ ? store_->SnapshotData(resourceId_) : std::nullopt;
        if (!value || value->Type() != type_)
            return NodeEvaluationResult::Failure(EvaluationError::EvaluatorRejected,
                "Data source is missing, invalid, or has an incompatible type.");
        NodeOutputs outputs;
        outputs.emplace(outputPort_, std::move(*value));
        return NodeEvaluationResult::Success(std::move(outputs));
    }
private:
    ResourceId resourceId_;
    ValueType type_ = ValueType::Series;
    PortId outputPort_;
    WorkflowInstanceStore* store_ = nullptr;
};

bool RegisterDataNode(WorkflowRuntime& runtime, WorkflowInstanceStore& store,
    NodeId nodeId, ResourceId resourceId, ValueType type,
    const PortId& outputPort, std::optional<DataModel::TypedDataset> dataset,
    std::string label, std::string name)
{
    const NodeId stableNode = nodeId;
    const ResourceId stableResource = resourceId;
    WorkflowNode node(nodeId, "data", std::move(label), std::move(name));
    if (!node.SetDataReference({resourceId, type}) ||
        !node.AddPort({outputPort, nodeId, PortDirection::Output,
            type, false, ConnectionCardinality::Multiple}) ||
        runtime.AddNode(std::move(node)) != NodeAddError::None)
        return false;
    const InstanceStateError registered = dataset
        ? store.RegisterDatasetNode(stableNode, stableResource, std::move(*dataset))
        : store.RegisterDataNode(stableNode, stableResource);
    if (registered != InstanceStateError::None ||
        !runtime.RegisterEvaluator(stableNode,
            std::make_shared<DataEvaluator>(stableResource, type, outputPort, store)))
    {
        (void)store.RemoveNode(stableNode);
        (void)runtime.RemoveNode(stableNode);
        return false;
    }
    return true;
}
}

bool RegisterDataWorkflowNode(WorkflowRuntime& runtime,
    WorkflowInstanceStore& store, NodeId nodeId, ResourceId resourceId,
    std::string label, std::string name)
{
    return RegisterDataNode(runtime, store, std::move(nodeId),
        std::move(resourceId), ValueType::Series, kDataSeriesOutputPortId,
        std::nullopt, std::move(label), std::move(name));
}

bool RegisterDatasetWorkflowNode(WorkflowRuntime& runtime,
    WorkflowInstanceStore& store, NodeId nodeId, ResourceId resourceId,
    DataModel::TypedDataset dataset, std::string label, std::string name)
{
    return RegisterDataNode(runtime, store, std::move(nodeId),
        std::move(resourceId), ValueType::Dataset, kDataDatasetOutputPortId,
        std::move(dataset), std::move(label), std::move(name));
}
}
