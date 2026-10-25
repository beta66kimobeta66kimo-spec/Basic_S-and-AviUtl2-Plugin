#pragma once

#include "OutputWorkflowNode.h"
#include "MathematicalRelation.h"

#include <memory>

namespace Workflow
{
inline const PortId kFunctionVisualOutputPortId{"visual.out"};
inline const PortId kFunctionRelationOutputPortId{"relation.out"};

namespace Detail
{
class FunctionVisualEvaluator final : public INodeEvaluator
{
public:
    FunctionVisualEvaluator(ResourceId output, NodeId nodeId,
        const WorkflowInstanceStore& store)
        : output_(std::move(output)), nodeId_(std::move(nodeId)), store_(&store) {}

    NodeEvaluationResult Evaluate(const NodeEvaluationContext&) const override
    {
        auto output = RuntimeValue::Reference(
            {output_, ValueType::VisualOutput});
        if (!output)
            return NodeEvaluationResult::Failure(EvaluationError::InvalidOutput,
                "Function visual output is invalid.");
        NodeOutputs outputs;
        outputs.emplace(kFunctionVisualOutputPortId, std::move(*output));
        const auto* visual = store_ ? store_->FindVisual(nodeId_) : nullptr;
        if (visual && !visual->mathematicalRelation.empty())
        {
            auto parsed = Mathematics::DeserializeMathematicalRelation(
                visual->mathematicalRelation);
            auto relation = parsed.valid ? RuntimeValue::Relation(
                std::move(parsed.relation)) : std::nullopt;
            if (relation)
                outputs.emplace(kFunctionRelationOutputPortId,
                    std::move(*relation));
        }
        return NodeEvaluationResult::Success(std::move(outputs));
    }

private:
    ResourceId output_;
    NodeId nodeId_;
    const WorkflowInstanceStore* store_ = nullptr;
};
}

// Function is an independent Visual Producer. Its canonical function payload
// is stored in VisualNodeState::editorSnapshot by the existing editor adapter;
// evaluation and rendering continue through the established FunctionRuntime
// and Line/Scatter renderer path.
inline bool RegisterFunctionWorkflowNode(WorkflowRuntime& runtime,
    WorkflowInstanceStore& store, NodeId nodeId, ResourceId outputResourceId,
    std::string label = "Function", std::string name = "Function")
{
    const NodeId stableNode = nodeId;
    WorkflowNode node(nodeId, "function", std::move(label), std::move(name));
    if (!node.SetDataReference({outputResourceId, ValueType::VisualOutput}) ||
        !node.AddPort({kFunctionVisualOutputPortId, node.Id(),
            PortDirection::Output, ValueType::VisualOutput, false,
            ConnectionCardinality::Multiple}) ||
        !node.AddPort({kFunctionRelationOutputPortId, node.Id(),
            PortDirection::Output, ValueType::MathematicalRelation, false,
            ConnectionCardinality::Multiple}) ||
        runtime.AddNode(std::move(node)) != NodeAddError::None)
        return false;
    VisualNodeState visual = WorkflowInstanceStore::DefaultVisualState(stableNode);
    visual.chart.chartType = ChartType::Line;
    if (auto relation = Mathematics::ParseMathematicalRelation(L"y=x");
        relation.valid)
        visual.mathematicalRelation = Mathematics::SerializeMathematicalRelation(
            relation.relation);
    if (store.RegisterVisualNode(stableNode, std::move(visual)) !=
            InstanceStateError::None ||
        !runtime.RegisterEvaluator(stableNode,
            std::make_shared<Detail::FunctionVisualEvaluator>(
                std::move(outputResourceId), stableNode, store)))
    {
        (void)store.RemoveNode(stableNode);
        (void)runtime.RemoveNode(stableNode);
        return false;
    }
    return true;
}
}
