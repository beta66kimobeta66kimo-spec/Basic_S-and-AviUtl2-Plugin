#pragma once

#include "WorkflowInstanceState.h"
#include "WorkflowEvaluator.h"

#include <memory>

namespace Workflow
{
inline const PortId kTransitionInputAPortId{"visual.a"};
inline const PortId kTransitionInputBPortId{"visual.b"};
inline const PortId kTransitionVisualOutputPortId{"visual.out"};

namespace Detail
{
class TransitionEvaluator final : public INodeEvaluator
{
public:
    NodeEvaluationResult Evaluate(const NodeEvaluationContext& context) const override
    {
        const auto a = context.inputs.find(kTransitionInputAPortId);
        const auto b = context.inputs.find(kTransitionInputBPortId);
        if (a == context.inputs.end() || a->second.size() != 1 ||
            a->second.front().Type() != ValueType::VisualOutput ||
            !a->second.front().IsValid() ||
            (b != context.inputs.end() &&
                (b->second.size() != 1 ||
                 b->second.front().Type() != ValueType::VisualOutput ||
                 !b->second.front().IsValid())))
            return NodeEvaluationResult::Failure(
                EvaluationError::EvaluatorRejected,
                "Transition requires valid typed visual inputs.");
        // The reference identifies this generated visual producer; it does not
        // select A or B and does not duplicate either canonical visual state.
        // Projection is performed later by the shared temporal resolver.
        auto output = RuntimeValue::Reference({ResourceId{
            context.node.Id().Value()}, ValueType::VisualOutput});
        if (!output)
            return NodeEvaluationResult::Failure(
                EvaluationError::InvalidOutput,
                "Transition generated visual reference is invalid.");
        NodeOutputs outputs;
        outputs.emplace(kTransitionVisualOutputPortId, std::move(*output));
        return NodeEvaluationResult::Success(std::move(outputs));
    }
};
}

[[nodiscard]] inline bool RegisterTransitionWorkflowNode(
    WorkflowRuntime& runtime, WorkflowInstanceStore& store, NodeId nodeId,
    std::string label = "Transition", std::string name = "Transition")
{
    const NodeId stableNode = nodeId;
    WorkflowNode node(nodeId, "transition", std::move(label), std::move(name));
    if (!node.AddPort({kTransitionInputAPortId, node.Id(),
            PortDirection::Input, ValueType::VisualOutput, true,
            ConnectionCardinality::Single, PortSide::Top}) ||
        !node.AddPort({kTransitionInputBPortId, node.Id(),
            PortDirection::Input, ValueType::VisualOutput, true,
            ConnectionCardinality::Single, PortSide::Bottom}) ||
        !node.AddPort({kTransitionVisualOutputPortId, node.Id(),
            PortDirection::Output, ValueType::VisualOutput, false,
            ConnectionCardinality::Multiple, PortSide::Right}) ||
        runtime.AddNode(std::move(node)) != NodeAddError::None)
        return false;
    if (store.RegisterTransitionNode(stableNode) != InstanceStateError::None ||
        !runtime.RegisterEvaluator(stableNode,
            std::make_shared<Detail::TransitionEvaluator>()))
    {
        (void)store.RemoveNode(stableNode);
        (void)runtime.RemoveNode(stableNode);
        return false;
    }
    return true;
}
}
