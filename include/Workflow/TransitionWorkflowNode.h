#pragma once

#include "WorkflowInstanceState.h"
#include "WorkflowEvaluator.h"

#include <memory>

namespace Workflow
{
inline const PortId kTransitionInputAPortId{"visual.a"};
inline const PortId kTransitionInputBPortId{"visual.b"};
inline const PortId kTransitionVisualOutputPortId{"visual.out"};
inline const PortId kTransitionRelationInputAPortId{"relation.a"};
inline const PortId kTransitionRelationInputBPortId{"relation.b"};
inline const PortId kTransitionMatrixInputPortId{"matrix.in"};

namespace Detail
{
class TransitionEvaluator final : public INodeEvaluator
{
public:
    TransitionEvaluator(NodeId nodeId, const WorkflowInstanceStore& store) noexcept
        : nodeId_(std::move(nodeId)), store_(&store) {}

    NodeEvaluationResult Evaluate(const NodeEvaluationContext& context) const override
    {
        const auto* state = store_ ? store_->FindTransition(nodeId_) : nullptr;
        if (!state)
            return NodeEvaluationResult::Failure(
                EvaluationError::EvaluatorRejected,
                "Transition canonical state is unavailable.");
        const auto required = RequiredInputsForTransitionMode(*state);
        const auto hasValid = [&](const PortId& id, ValueType type)
        {
            const auto input = context.inputs.find(id);
            return input != context.inputs.end() && input->second.size() == 1 &&
                input->second.front().Type() == type &&
                input->second.front().IsValid();
        };
        const bool valid = required.valid &&
            (!required.visualA || hasValid(kTransitionInputAPortId,
                ValueType::VisualOutput)) &&
            (!required.visualB || hasValid(kTransitionInputBPortId,
                ValueType::VisualOutput)) &&
            (!required.relationA || hasValid(kTransitionRelationInputAPortId,
                ValueType::MathematicalRelation)) &&
            (!required.relationB || hasValid(kTransitionRelationInputBPortId,
                ValueType::MathematicalRelation)) &&
            (!required.matrix || hasValid(kTransitionMatrixInputPortId,
                ValueType::Matrix));
        if (!valid)
            return NodeEvaluationResult::Failure(
                EvaluationError::EvaluatorRejected,
                "Transition mode-specific typed inputs are unresolved.");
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

private:
    NodeId nodeId_;
    const WorkflowInstanceStore* store_ = nullptr;
};
}

[[nodiscard]] inline bool RegisterTransitionWorkflowNode(
    WorkflowRuntime& runtime, WorkflowInstanceStore& store, NodeId nodeId,
    std::string label = "Transition", std::string name = "Transition")
{
    const NodeId stableNode = nodeId;
    WorkflowNode node(nodeId, "transition", std::move(label), std::move(name));
    if (!node.AddPort({kTransitionInputAPortId, node.Id(),
            PortDirection::Input, ValueType::VisualOutput, false,
            ConnectionCardinality::Single, PortSide::Automatic}) ||
        !node.AddPort({kTransitionInputBPortId, node.Id(),
            PortDirection::Input, ValueType::VisualOutput, false,
            ConnectionCardinality::Single, PortSide::Automatic}) ||
        !node.AddPort({kTransitionVisualOutputPortId, node.Id(),
            PortDirection::Output, ValueType::VisualOutput, false,
            ConnectionCardinality::Multiple, PortSide::Right}) ||
        !node.AddPort({kTransitionRelationInputAPortId, node.Id(),
            PortDirection::Input, ValueType::MathematicalRelation, false,
            ConnectionCardinality::Single, PortSide::Automatic}) ||
        !node.AddPort({kTransitionRelationInputBPortId, node.Id(),
            PortDirection::Input, ValueType::MathematicalRelation, false,
            ConnectionCardinality::Single, PortSide::Automatic}) ||
        !node.AddPort({kTransitionMatrixInputPortId, node.Id(),
            PortDirection::Input, ValueType::Matrix, false,
            ConnectionCardinality::Single, PortSide::Automatic}) ||
        runtime.AddNode(std::move(node)) != NodeAddError::None)
        return false;
    if (store.RegisterTransitionNode(stableNode) != InstanceStateError::None ||
        !runtime.RegisterEvaluator(stableNode,
            std::make_shared<Detail::TransitionEvaluator>(stableNode, store)))
    {
        (void)store.RemoveNode(stableNode);
        (void)runtime.RemoveNode(stableNode);
        return false;
    }
    return true;
}
}
