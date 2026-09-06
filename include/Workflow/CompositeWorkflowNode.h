#pragma once

#include "OutputWorkflowNode.h"

namespace Workflow
{
inline const PortId kCompositeVisualInputPortId{"visual.in"};
inline const PortId kCompositeVisualOutputPortId{"visual.out"};

namespace Detail
{
class CompositeEvaluator final : public INodeEvaluator
{
public:
    explicit CompositeEvaluator(ResourceId output) : output_(std::move(output)) {}
    NodeEvaluationResult Evaluate(const NodeEvaluationContext& context) const override
    {
        const auto found = context.inputs.find(kCompositeVisualInputPortId);
        if (found == context.inputs.end() || found->second.empty())
            return NodeEvaluationResult::Failure(EvaluationError::EvaluatorRejected,
                "Composite requires at least one VisualOutput.");
        for (const RuntimeValue& value : found->second)
            if (value.Type() != ValueType::VisualOutput || !value.IsValid())
                return NodeEvaluationResult::Failure(EvaluationError::EvaluatorRejected,
                    "Composite received an invalid VisualOutput.");
        auto output = RuntimeValue::Reference({output_, ValueType::VisualOutput});
        if (!output) return NodeEvaluationResult::Failure(
            EvaluationError::InvalidOutput, "Composite output is invalid.");
        NodeOutputs outputs;
        outputs.emplace(kCompositeVisualOutputPortId, std::move(*output));
        return NodeEvaluationResult::Success(std::move(outputs));
    }
private:
    ResourceId output_;
};
}

[[nodiscard]] inline bool RegisterCompositeWorkflowNode(WorkflowRuntime& runtime,
    WorkflowInstanceStore& store, NodeId nodeId, ResourceId outputResourceId,
    std::string label = "Composite", std::string name = "Composite");

inline bool RegisterCompositeWorkflowNode(WorkflowRuntime& runtime,
    WorkflowInstanceStore& store, NodeId nodeId, ResourceId outputResourceId,
    std::string label, std::string name)
{
    const NodeId stableNode = nodeId;
    WorkflowNode node(nodeId, "composite", std::move(label), std::move(name));
    if (!node.SetDataReference({outputResourceId, ValueType::VisualOutput}) ||
        !node.AddPort({kCompositeVisualInputPortId, nodeId,
            PortDirection::Input, ValueType::VisualOutput, false,
            ConnectionCardinality::Multiple}) ||
        !node.AddPort({kCompositeVisualOutputPortId, nodeId,
            PortDirection::Output, ValueType::VisualOutput, false,
            ConnectionCardinality::Multiple}) ||
        runtime.AddNode(std::move(node)) != NodeAddError::None)
        return false;
    if (store.RegisterCompositeNode(stableNode) != InstanceStateError::None ||
        !runtime.RegisterEvaluator(stableNode,
            std::make_shared<Detail::CompositeEvaluator>(std::move(outputResourceId))))
    {
        (void)store.RemoveNode(stableNode);
        (void)runtime.RemoveNode(stableNode);
        return false;
    }
    return true;
}
}
