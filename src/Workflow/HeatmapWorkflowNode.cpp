#include "Workflow/HeatmapWorkflowNode.h"

#include <memory>
#include <utility>

namespace Workflow
{
namespace
{
class HeatmapEvaluator final : public INodeEvaluator
{
public:
    explicit HeatmapEvaluator(ResourceId output) : output_(std::move(output)) {}
    NodeEvaluationResult Evaluate(const NodeEvaluationContext& context) const override
    {
        const auto found = context.inputs.find(kHeatmapMatrixInputPortId);
        const MatrixData* matrix = found != context.inputs.end() &&
            found->second.size() == 1 ? found->second.front().AsMatrix() : nullptr;
        if (!matrix || !matrix->IsValid() || matrix->ValueCount() > 100)
            return NodeEvaluationResult::Failure(EvaluationError::EvaluatorRejected,
                "Heatmap requires one valid Matrix with at most 100 cells.");
        auto output = RuntimeValue::Reference({output_, ValueType::VisualOutput});
        if (!output)
            return NodeEvaluationResult::Failure(EvaluationError::InvalidOutput,
                "Heatmap visual output is invalid.");
        NodeOutputs outputs;
        outputs.emplace(kHeatmapVisualOutputPortId, std::move(*output));
        return NodeEvaluationResult::Success(std::move(outputs));
    }
private:
    ResourceId output_;
};
}

bool RegisterHeatmapWorkflowNode(WorkflowRuntime& runtime,
    WorkflowInstanceStore& store, NodeId nodeId, ResourceId outputResourceId,
    std::string label, std::string name)
{
    const NodeId stableNode = nodeId;
    WorkflowNode node(nodeId, "heatmap", std::move(label), std::move(name));
    if (!node.SetDataReference({outputResourceId, ValueType::VisualOutput}) ||
        !node.AddPort({kHeatmapMatrixInputPortId, nodeId, PortDirection::Input,
            ValueType::Matrix, true, ConnectionCardinality::Single}) ||
        !node.AddPort({kHeatmapVisualOutputPortId, nodeId, PortDirection::Output,
            ValueType::VisualOutput, false, ConnectionCardinality::Multiple}) ||
        runtime.AddNode(std::move(node)) != NodeAddError::None)
        return false;
    VisualNodeState visual = WorkflowInstanceStore::DefaultVisualState(stableNode);
    visual.chart.chartType = ChartType::Heatmap;
    if (store.RegisterVisualNode(stableNode, std::move(visual)) !=
        InstanceStateError::None ||
        !runtime.RegisterEvaluator(stableNode,
            std::make_shared<HeatmapEvaluator>(std::move(outputResourceId))))
    {
        (void)store.RemoveNode(stableNode);
        (void)runtime.RemoveNode(stableNode);
        return false;
    }
    return true;
}
}
