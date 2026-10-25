#pragma once

#include "WorkflowInstanceState.h"
#include "WorkflowRuntime.h"
#include "DatasetChartAdapter.h"
#include "ResolvedChartPresentation.h"
#include "DataViewPresentation.h"

#include <optional>
#include <memory>
#include <string>

namespace Workflow
{
inline const PortId kVisualOutputPortId{"visual.out"};
inline const PortId kOutputVisualInputPortId{"visual.in"};
inline const PortId kChartSeriesInputPortId{"series.in"};
inline const PortId kChartDatasetInputPortId{"dataset.in"};

enum class FormalOutputStatus
{
    Resolved,
    MissingOutputNode,
    MultipleOutputNodes,
    Disconnected,
    InvalidProducer
};

struct FormalOutputResolution
{
    FormalOutputStatus status = FormalOutputStatus::MissingOutputNode;
    std::optional<NodeId> outputNodeId;
    std::optional<NodeId> producerNodeId;

    [[nodiscard]] bool IsResolved() const noexcept
    {
        return status == FormalOutputStatus::Resolved &&
            outputNodeId.has_value() && producerNodeId.has_value();
    }
};

namespace Detail
{
class OutputAuthorityEvaluator final : public INodeEvaluator
{
public:
    NodeEvaluationResult Evaluate(
        const NodeEvaluationContext& context) const override
    {
        const auto found = context.inputs.find(kOutputVisualInputPortId);
        if (found == context.inputs.end() || found->second.size() != 1 ||
            found->second.front().Type() != ValueType::VisualOutput ||
            !found->second.front().IsValid())
            return NodeEvaluationResult::Failure(
                EvaluationError::EvaluatorRejected,
                "Output requires one valid VisualOutput authority.");
        // Output is an authority-only sink. Successful evaluation proves the
        // dependency chain is current; Host projection remains in the UI/Host
        // adapter and no duplicate runtime value is produced here.
        return NodeEvaluationResult::Success({});
    }
};
}

class ChartVisualEvaluator final : public INodeEvaluator
{
public:
    ChartVisualEvaluator(ResourceId output, NodeId nodeId,
        const WorkflowInstanceStore& store)
        : output_(std::move(output)), nodeId_(std::move(nodeId)), store_(&store) {}

    NodeEvaluationResult Evaluate(
        const NodeEvaluationContext& context) const override
    {
        const auto datasetFound = context.inputs.find(kChartDatasetInputPortId);
        const auto* dataset = datasetFound != context.inputs.end() &&
            datasetFound->second.size() == 1
            ? datasetFound->second.front().AsDataset() : nullptr;
        const auto seriesFound = context.inputs.find(kChartSeriesInputPortId);
        const auto* series = seriesFound != context.inputs.end() &&
            seriesFound->second.size() == 1
            ? seriesFound->second.front().AsSeries() : nullptr;
        if (dataset)
        {
            const auto* visual = store_ ? store_->FindVisual(nodeId_) : nullptr;
            const auto* resource = visual && visual->dataBinding && store_
                ? store_->FindData(visual->dataBinding->resourceId) : nullptr;
            const bool mappingReady = visual &&
                (resource && resource->RuntimeType()==ValueType::Dataset
                    ? DataModel::ResolveDatasetChartView(*dataset,
                        resource->filter, resource->grouping,
                        resource->operations,
                        visual->datasetChartMapping).IsReady()
                    : visual->datasetChartMapping.source ==
                            DataModel::DatasetChartSource::Original &&
                        DataModel::ResolveDatasetChartView(*dataset,
                            visual->datasetChartMapping).IsReady());
            if (!mappingReady)
                return NodeEvaluationResult::Failure(
                    EvaluationError::EvaluatorRejected,
                    "Chart Dataset mapping is invalid or has no finite points.");
        }
        else if (!series)
            return NodeEvaluationResult::Failure(
                EvaluationError::EvaluatorRejected,
                "Chart requires one valid Series or Dataset.");
        auto output = RuntimeValue::Reference({output_, ValueType::VisualOutput});
        if (!output)
            return NodeEvaluationResult::Failure(EvaluationError::InvalidOutput,
                "Chart visual output is invalid.");
        NodeOutputs outputs;
        outputs.emplace(kVisualOutputPortId, std::move(*output));
        return NodeEvaluationResult::Success(std::move(outputs));
    }

private:
    ResourceId output_;
    NodeId nodeId_;
    const WorkflowInstanceStore* store_ = nullptr;
};

inline bool RegisterChartWorkflowNode(WorkflowRuntime& runtime,
    WorkflowInstanceStore& store, NodeId nodeId, ResourceId outputResourceId,
    std::string label = "Chart", std::string name = "Chart")
{
    const NodeId stableNode = nodeId;
    WorkflowNode node(nodeId, "chart", std::move(label), std::move(name));
    if (!node.SetDataReference({outputResourceId, ValueType::VisualOutput}) ||
        !node.AddPort({kChartSeriesInputPortId, nodeId, PortDirection::Input,
            ValueType::Series, false, ConnectionCardinality::Single}) ||
        !node.AddPort({kChartDatasetInputPortId, nodeId, PortDirection::Input,
            ValueType::Dataset, false, ConnectionCardinality::Single}) ||
        !node.AddPort({kVisualOutputPortId, nodeId, PortDirection::Output,
            ValueType::VisualOutput, false,
            ConnectionCardinality::Multiple}) ||
        runtime.AddNode(std::move(node)) != NodeAddError::None)
        return false;
    if (store.RegisterVisualNode(stableNode) != InstanceStateError::None ||
        !runtime.RegisterEvaluator(stableNode,
            std::make_shared<ChartVisualEvaluator>(
                std::move(outputResourceId), stableNode, store)))
    {
        (void)store.RemoveNode(stableNode);
        (void)runtime.RemoveNode(stableNode);
        return false;
    }
    return true;
}

// Output is an authority-only sink. It deliberately performs no rendering or
// data processing; the connected VisualOutput producer remains the owner of
// the visual snapshot and the existing projection/rendering pipeline.
inline bool RegisterOutputWorkflowNode(WorkflowRuntime& runtime, NodeId nodeId,
    std::string label = "Output", std::string name = "Output")
{
    const NodeId stableNode = nodeId;
    WorkflowNode node(nodeId, "output", std::move(label), std::move(name));
    if (!node.AddPort({kOutputVisualInputPortId, node.Id(),
            PortDirection::Input, ValueType::VisualOutput, true,
            ConnectionCardinality::Single})) return false;
    if (runtime.AddNode(std::move(node)) != NodeAddError::None) return false;
    if (!runtime.RegisterEvaluator(stableNode,
        std::make_shared<Detail::OutputAuthorityEvaluator>()))
    {
        (void)runtime.RemoveNode(stableNode);
        return false;
    }
    return true;
}

// The graph connection is the sole authority. Selection, labels, position,
// node names, runtime cache iteration order, and previous projections are not
// consulted. Ambiguous graphs resolve to empty rather than guessing.
inline FormalOutputResolution ResolveFormalOutput(
    const WorkflowGraph& graph) noexcept
{
    FormalOutputResolution result;
    for (const auto& [nodeId, node] : graph.Nodes())
    {
        if (node.TypeIdentity() != "output") continue;
        if (result.outputNodeId)
        {
            result.status = FormalOutputStatus::MultipleOutputNodes;
            result.outputNodeId.reset();
            return result;
        }
        result.outputNodeId = nodeId;
    }
    if (!result.outputNodeId) return result;

    const WorkflowConnection* authority = nullptr;
    for (const auto& [connectionId, connection] : graph.Connections())
    {
        (void)connectionId;
        if (connection.targetNodeId != *result.outputNodeId ||
            connection.targetPortId != kOutputVisualInputPortId)
            continue;
        if (authority)
        {
            result.status = FormalOutputStatus::InvalidProducer;
            return result;
        }
        authority = &connection;
    }
    if (!authority)
    {
        result.status = FormalOutputStatus::Disconnected;
        return result;
    }

    const WorkflowNode* producer = graph.FindNode(authority->sourceNodeId);
    const PortDescriptor* port = producer
        ? producer->FindPort(authority->sourcePortId) : nullptr;
    if (!producer || !port || port->direction != PortDirection::Output ||
        port->type != ValueType::VisualOutput)
    {
        result.status = FormalOutputStatus::InvalidProducer;
        return result;
    }
    result.status = FormalOutputStatus::Resolved;
    result.producerNodeId = producer->Id();
    return result;
}

struct FormalOutputSynchronization
{
    FormalOutputResolution authority;
    ExecutionResult execution;

    [[nodiscard]] bool IsSuccess() const noexcept
    {
        return authority.IsResolved() && execution.IsSuccess();
    }
};

// Explicit Formal-apply evaluation entry point. It evaluates only the unique
// Output dependency closure, so unrelated dirty branches are neither executed
// nor allowed to block the transaction. Calling this does not itself write Host
// state; the UI/Host adapter owns the explicit commit.
[[nodiscard]] inline FormalOutputSynchronization SynchronizeFormalOutput(
    WorkflowRuntime& runtime)
{
    FormalOutputSynchronization result;
    result.authority = ResolveFormalOutput(runtime.Graph());
    if (result.authority.IsResolved())
        result.execution = runtime.Execute(*result.authority.outputNodeId);
    else
        result.execution.error = ExecutionError::InvalidRequest;
    return result;
}
}
