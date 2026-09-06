#pragma once

#include "OutputWorkflowNode.h"

#include <memory>
#include <string>
#include <string_view>
#include <utility>

namespace Workflow
{
inline const PortId kVisualModifierInputPortId{"visual.in"};
inline const PortId kVisualModifierOutputPortId{"visual.out"};

enum class VisualModifierKind
{
    Style,
    Animation,
    StatisticalAnalysis
};

[[nodiscard]] inline std::string_view VisualModifierTypeIdentity(
    VisualModifierKind kind) noexcept
{
    if (kind == VisualModifierKind::Style) return "style";
    if (kind == VisualModifierKind::Animation) return "animation";
    return "statistics";
}

namespace Detail
{
class VisualModifierPassThroughEvaluator final : public INodeEvaluator
{
public:
    explicit VisualModifierPassThroughEvaluator(bool acceptsMultiple) noexcept
        : acceptsMultiple_(acceptsMultiple) {}

    NodeEvaluationResult Evaluate(
        const NodeEvaluationContext& context) const override
    {
        const auto found = context.inputs.find(kVisualModifierInputPortId);
        if (found == context.inputs.end() || found->second.size() != 1 ||
            found->second.front().Type() != ValueType::VisualOutput ||
            !found->second.front().IsValid())
        {
            return NodeEvaluationResult::Failure(
                EvaluationError::EvaluatorRejected,
                acceptsMultiple_
                    ? "Multi-target visual editing is valid, but Formal output requires one VisualOutput authority."
                    : "Visual modifier requires one valid VisualOutput.");
        }
        NodeOutputs outputs;
        outputs.emplace(kVisualModifierOutputPortId, found->second.front());
        return NodeEvaluationResult::Success(std::move(outputs));
    }

private:
    bool acceptsMultiple_ = false;
};
}

// Modifiers deliberately own no Chart/Style/Animation instance state. Their
// stable NodeId expresses graph identity only; editor projection resolves the
// canonical upstream VisualNodeState through VisualProjectionContextResolver.
[[nodiscard]] inline bool RegisterVisualModifierWorkflowNode(
    WorkflowRuntime& runtime, NodeId nodeId, VisualModifierKind kind,
    std::string label, std::string name)
{
    const NodeId stableNode = nodeId;
    WorkflowNode node(nodeId, std::string(VisualModifierTypeIdentity(kind)),
        std::move(label), std::move(name));
    const bool acceptsMultiple = kind == VisualModifierKind::Style ||
        kind == VisualModifierKind::Animation;
    if (!node.AddPort({kVisualModifierInputPortId, nodeId,
            PortDirection::Input, ValueType::VisualOutput, true,
            acceptsMultiple ? ConnectionCardinality::Multiple
                            : ConnectionCardinality::Single}) ||
        !node.AddPort({kVisualModifierOutputPortId, nodeId,
            PortDirection::Output, ValueType::VisualOutput, false,
            ConnectionCardinality::Multiple}) ||
        runtime.AddNode(std::move(node)) != NodeAddError::None)
        return false;
    if (!runtime.RegisterEvaluator(stableNode,
        std::make_shared<Detail::VisualModifierPassThroughEvaluator>(
            acceptsMultiple)))
    {
        (void)runtime.RemoveNode(stableNode);
        return false;
    }
    return true;
}
}
