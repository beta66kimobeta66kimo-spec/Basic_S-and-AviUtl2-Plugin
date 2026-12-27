#include "Workflow/WorkflowRuntime.h"

#include <set>
#include <utility>
#include <vector>

namespace Workflow
{
namespace
{
bool IsInOutputDependencyClosure(const WorkflowGraph& graph,
    const NodeId& candidate)
{
    std::vector<NodeId> pending;
    for (const auto& [nodeId, node] : graph.Nodes())
        if (node.TypeIdentity() == "output") pending.push_back(nodeId);
    std::set<NodeId> visited;
    while (!pending.empty())
    {
        const NodeId current = pending.back();
        pending.pop_back();
        if (!visited.insert(current).second) continue;
        if (current == candidate) return true;
        for (const auto& [connectionId, connection] : graph.Connections())
        {
            (void)connectionId;
            if (connection.targetNodeId == current)
                pending.push_back(connection.sourceNodeId);
        }
    }
    return false;
}
}

WorkflowRuntime::WorkflowRuntime(WorkflowGraph graph)
    : graph_(std::move(graph))
{
    EnsureCacheEntries();
}

const WorkflowGraph& WorkflowRuntime::Graph() const noexcept { return graph_; }

NodeAddError WorkflowRuntime::AddNode(WorkflowNode node)
{
    const NodeId nodeId = node.Id();
    const NodeAddError result = graph_.AddNode(std::move(node));
    if (result == NodeAddError::None) { Supersede(); cache_.try_emplace(nodeId); }
    return result;
}

bool WorkflowRuntime::RemoveNode(const NodeId& nodeId)
{
    if (!graph_.FindNode(nodeId)) return false;
    const bool affectsFormal = IsInOutputDependencyClosure(graph_, nodeId);
    std::vector<NodeId> affectedTargets;
    for (const auto& [connectionId, connection] : graph_.Connections())
    {
        (void)connectionId;
        if (connection.sourceNodeId == nodeId)
            affectedTargets.push_back(connection.targetNodeId);
    }
    if (!graph_.RemoveNode(nodeId)) return false;
    Supersede();
    evaluators_.erase(nodeId);
    cache_.erase(nodeId);
    for (const NodeId& target : affectedTargets)
        if (graph_.FindNode(target)) MarkNodeAndDownstreamDirty(target);
    if (affectsFormal) formalApplication_.MarkDraftChanged();
    return true;
}

bool WorkflowRuntime::RegisterEvaluator(const NodeId& nodeId,
    std::shared_ptr<const INodeEvaluator> evaluator)
{
    if (!graph_.FindNode(nodeId) || !evaluator) return false;
    evaluators_[nodeId] = std::move(evaluator);
    MarkNodeAndDownstreamDirty(nodeId);
    return true;
}

ConnectionValidation WorkflowRuntime::AddConnection(
    WorkflowConnection connection)
{
    const NodeId target = connection.targetNodeId;
    const NodeId source = connection.sourceNodeId;
    const ConnectionValidation result = graph_.AddConnection(std::move(connection));
    if (result.IsValid())
    {
        MarkNodeAndDownstreamDirty(target);
        if (IsInOutputDependencyClosure(graph_, target) ||
            IsInOutputDependencyClosure(graph_, source))
            formalApplication_.MarkDraftChanged();
    }
    return result;
}

bool WorkflowRuntime::RemoveConnection(const ConnectionId& connectionId)
{
    const WorkflowConnection* existing = graph_.FindConnection(connectionId);
    if (!existing) return false;
    const NodeId target = existing->targetNodeId;
    const bool affectsFormal = IsInOutputDependencyClosure(graph_, target) ||
        IsInOutputDependencyClosure(graph_, existing->sourceNodeId);
    if (!graph_.RemoveConnection(connectionId)) return false;
    MarkNodeAndDownstreamDirty(target);
    if (affectsFormal) formalApplication_.MarkDraftChanged();
    return true;
}

bool WorkflowRuntime::SetNodeName(const NodeId& nodeId, std::string name)
{
    WorkflowNode* node = graph_.FindNode(nodeId);
    if (!node) return false;
    node->SetName(std::move(name));
    return true;
}

bool WorkflowRuntime::SetNodeLabel(const NodeId& nodeId, std::string label)
{
    WorkflowNode* node = graph_.FindNode(nodeId);
    if (!node || label.empty()) return false;
    node->SetLabel(std::move(label));
    return true;
}

bool WorkflowRuntime::MarkNodeDirty(const NodeId& nodeId)
{
    if (!graph_.FindNode(nodeId)) return false;
    MarkNodeAndDownstreamDirty(nodeId);
    if (IsInOutputDependencyClosure(graph_, nodeId))
        formalApplication_.MarkDraftChanged();
    return true;
}

std::size_t WorkflowRuntime::MarkResourceDirty(const ResourceId& resourceId)
{
    if (!resourceId.IsValid()) return 0;
    std::vector<NodeId> matches;
    for (const auto& [nodeId, node] : graph_.Nodes())
    {
        if (node.Data() && node.Data()->resourceId == resourceId)
            matches.push_back(nodeId);
    }
    for (const NodeId& nodeId : matches)
    {
        MarkNodeAndDownstreamDirty(nodeId);
        if (IsInOutputDependencyClosure(graph_, nodeId))
            formalApplication_.MarkDraftChanged();
    }
    return matches.size();
}

ExecutionResult WorkflowRuntime::Execute(std::optional<NodeId> target)
{
    Supersede();
    return ExecutePlan(BuildExecutionPlan(graph_,target),{},nullptr);
}

ExecutionResult WorkflowRuntime::ExecutePlan(const WorkflowExecutionPlan& plan,
    std::stop_token stop,std::atomic_size_t* progress)
{
    EnsureCacheEntries();
    ExecutionResult result;
    result.generation = ++generation_;
    result.planError = plan.error;
    result.cycleNodes = plan.cycleNodes;
    if (!plan.IsValid())
    {
        result.error = plan.error == PlanError::CycleDetected
            ? ExecutionError::CycleDetected
            : (plan.error == PlanError::MalformedTarget ||
                plan.error == PlanError::MissingTargetNode
                ? ExecutionError::InvalidRequest : ExecutionError::InvalidGraph);
        return result;
    }

    std::size_t processed=0;
    for (const NodeId& nodeId : plan.order)
    {
        if(stop.stop_requested())break;
        if(progress)progress->store(processed++);
        const WorkflowNode* node = graph_.FindNode(nodeId);
        CacheEntry& entry = cache_[nodeId];
        if (entry.status.state == NodeExecutionState::Succeeded)
        {
            result.reusedNodes.push_back(nodeId);
            continue;
        }

        NodeInputs inputs;
        NodeFailure inputFailure = NodeFailure::None;
        std::string inputMessage;
        if (!BuildInputs(*node, inputs, inputFailure, inputMessage))
        {
            entry.outputs.clear();
            entry.status.state = inputFailure == NodeFailure::UpstreamUnavailable
                ? NodeExecutionState::Blocked : NodeExecutionState::Failed;
            entry.status.failure = inputFailure;
            entry.status.message = std::move(inputMessage);
            entry.status.lastEvaluatedGeneration = result.generation;
            result.failedNodes.push_back(nodeId);
            result.error = ExecutionError::NodeFailure;
            continue;
        }

        const auto evaluator = evaluators_.find(nodeId);
        if (evaluator == evaluators_.end() || !evaluator->second)
        {
            entry.outputs.clear();
            entry.status.state = NodeExecutionState::Failed;
            entry.status.failure = NodeFailure::MissingEvaluator;
            entry.status.message = "No evaluator is registered for the node.";
            entry.status.lastEvaluatedGeneration = result.generation;
            result.failedNodes.push_back(nodeId);
            result.error = ExecutionError::NodeFailure;
            continue;
        }

        entry.status.state = NodeExecutionState::Evaluating;
        NodeEvaluationResult evaluation;
        try
        {
            evaluation = evaluator->second->Evaluate(
                NodeEvaluationContext{*node, inputs, result.generation,stop});
        }
        catch (...)
        {
            evaluation = NodeEvaluationResult::Failure(
                EvaluationError::EvaluatorException,
                "Evaluator threw an exception.");
        }
        ++entry.status.evaluationCount;
        entry.status.lastEvaluatedGeneration = result.generation;
        result.evaluatedNodes.push_back(nodeId);

        if (!evaluation.IsSuccess() ||
            !ValidateOutputs(*node, evaluation.outputs))
        {
            entry.outputs.clear();
            entry.status.state = NodeExecutionState::Failed;
            entry.status.failure = evaluation.IsSuccess()
                ? NodeFailure::InvalidOutput : NodeFailure::EvaluationFailed;
            entry.status.message = evaluation.IsSuccess()
                ? "Evaluator returned an invalid output contract."
                : std::move(evaluation.message);
            result.failedNodes.push_back(nodeId);
            result.error = ExecutionError::NodeFailure;
            continue;
        }

        entry.outputs = std::move(evaluation.outputs);
        entry.status.state = NodeExecutionState::Succeeded;
        entry.status.failure = NodeFailure::None;
        entry.status.message.clear();
    }
    return result;
}

const NodeExecutionStatus* WorkflowRuntime::Status(
    const NodeId& nodeId) const noexcept
{
    const auto iterator = cache_.find(nodeId);
    return iterator == cache_.end() ? nullptr : &iterator->second.status;
}

const RuntimeValue* WorkflowRuntime::Output(
    const NodeId& nodeId, const PortId& portId) const noexcept
{
    const auto node = cache_.find(nodeId);
    if (node == cache_.end() ||
        node->second.status.state != NodeExecutionState::Succeeded) return nullptr;
    const auto output = node->second.outputs.find(portId);
    return output == node->second.outputs.end() ? nullptr : &output->second;
}

std::uint64_t WorkflowRuntime::Generation() const noexcept { return generation_; }

FormalOutputApplicationState& WorkflowRuntime::FormalApplication() noexcept
{
    return formalApplication_;
}

const FormalOutputApplicationState& WorkflowRuntime::FormalApplication() const noexcept
{
    return formalApplication_;
}

void WorkflowRuntime::EnsureCacheEntries()
{
    for (const auto& [nodeId, node] : graph_.Nodes())
    {
        (void)node;
        cache_.try_emplace(nodeId);
    }
}

void WorkflowRuntime::MarkNodeAndDownstreamDirty(const NodeId& nodeId)
{
    Supersede();
    EnsureCacheEntries();
    std::set<NodeId> visited;
    std::vector<NodeId> pending{nodeId};
    while (!pending.empty())
    {
        const NodeId current = pending.back();
        pending.pop_back();
        if (!visited.insert(current).second) continue;
        const auto cache = cache_.find(current);
        if (cache != cache_.end())
        {
            cache->second.outputs.clear();
            cache->second.status.state = NodeExecutionState::Dirty;
            cache->second.status.failure = NodeFailure::None;
            cache->second.status.message.clear();
        }
        for (const auto& [connectionId, connection] : graph_.Connections())
        {
            (void)connectionId;
            if (connection.sourceNodeId == current)
                pending.push_back(connection.targetNodeId);
        }
    }
}

bool WorkflowRuntime::BuildInputs(const WorkflowNode& node,
    NodeInputs& inputs, NodeFailure& failure, std::string& message) const
{
    for (const PortDescriptor& port : node.Ports())
        if (port.direction == PortDirection::Input) inputs.try_emplace(port.id);

    // WorkflowGraph stores connections in ConnectionId order. Appending here
    // makes Multiple-cardinality input ordering stable and deterministic.
    for (const auto& [connectionId, connection] : graph_.Connections())
    {
        (void)connectionId;
        if (connection.targetNodeId != node.Id()) continue;
        const auto source = cache_.find(connection.sourceNodeId);
        if (source == cache_.end() ||
            source->second.status.state != NodeExecutionState::Succeeded)
        {
            failure = NodeFailure::UpstreamUnavailable;
            message = "A required upstream result is unavailable.";
            return false;
        }
        const auto output = source->second.outputs.find(connection.sourcePortId);
        if (output == source->second.outputs.end())
        {
            failure = NodeFailure::UpstreamUnavailable;
            message = "The upstream output port has no value.";
            return false;
        }
        inputs[connection.targetPortId].push_back(output->second);
    }

    for (const PortDescriptor& port : node.Ports())
    {
        if (port.direction == PortDirection::Input && port.required &&
            inputs[port.id].empty())
        {
            failure = NodeFailure::MissingRequiredInput;
            message = "A required input port is not connected.";
            return false;
        }
    }
    return true;
}

bool WorkflowRuntime::ValidateOutputs(const WorkflowNode& node,
    const NodeOutputs& outputs) const noexcept
{
    for (const auto& [portId, value] : outputs)
    {
        const PortDescriptor* port = node.FindPort(portId);
        if (!port || port->direction != PortDirection::Output ||
            port->type != value.Type() || !value.IsValid()) return false;
    }
    return true;
}
}
