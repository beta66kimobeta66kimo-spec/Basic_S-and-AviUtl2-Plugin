#pragma once

#include "WorkflowEvaluator.h"
#include "WorkflowExecutionPlan.h"
#include "FormalOutputApplication.h"

#include <cstdint>
#include <map>
#include <atomic>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace Workflow
{
enum class NodeExecutionState
{
    Dirty,
    Evaluating,
    Succeeded,
    Failed,
    Blocked
};

enum class NodeFailure
{
    None,
    MissingEvaluator,
    MissingRequiredInput,
    UpstreamUnavailable,
    EvaluationFailed,
    InvalidOutput
};

struct NodeExecutionStatus
{
    NodeExecutionState state = NodeExecutionState::Dirty;
    NodeFailure failure = NodeFailure::None;
    std::string message;
    std::uint64_t lastEvaluatedGeneration = 0;
    std::uint64_t evaluationCount = 0;
};

enum class ExecutionError
{
    None,
    InvalidRequest,
    InvalidGraph,
    CycleDetected,
    NodeFailure
};

struct ExecutionResult
{
    ExecutionError error = ExecutionError::None;
    PlanError planError = PlanError::None;
    std::uint64_t generation = 0;
    std::vector<NodeId> evaluatedNodes;
    std::vector<NodeId> reusedNodes;
    std::vector<NodeId> failedNodes;
    std::vector<NodeId> cycleNodes;

    [[nodiscard]] bool IsSuccess() const noexcept
    {
        return error == ExecutionError::None;
    }
};

class WorkflowRuntime
{
public:
    explicit WorkflowRuntime(WorkflowGraph graph = {});

    [[nodiscard]] const WorkflowGraph& Graph() const noexcept;
    [[nodiscard]] NodeAddError AddNode(WorkflowNode node);
    [[nodiscard]] bool RemoveNode(const NodeId& nodeId);
    [[nodiscard]] bool RegisterEvaluator(const NodeId& nodeId,
        std::shared_ptr<const INodeEvaluator> evaluator);

    [[nodiscard]] ConnectionValidation AddConnection(
        WorkflowConnection connection);
    [[nodiscard]] bool RemoveConnection(const ConnectionId& connectionId);

    [[nodiscard]] bool SetNodeName(const NodeId& nodeId, std::string name);
    [[nodiscard]] bool SetNodeLabel(const NodeId& nodeId, std::string label);

    [[nodiscard]] bool MarkNodeDirty(const NodeId& nodeId);
    [[nodiscard]] std::size_t MarkResourceDirty(const ResourceId& resourceId);

    [[nodiscard]] ExecutionResult Execute(
        std::optional<NodeId> target = std::nullopt);

    [[nodiscard]] const NodeExecutionStatus* Status(
        const NodeId& nodeId) const noexcept;
    [[nodiscard]] const RuntimeValue* Output(
        const NodeId& nodeId, const PortId& portId) const noexcept;
    [[nodiscard]] std::uint64_t Generation() const noexcept;
    [[nodiscard]] FormalOutputApplicationState& FormalApplication() noexcept;
    [[nodiscard]] const FormalOutputApplicationState& FormalApplication() const noexcept;

private:
    friend class StudyJob;
    // Owner-thread lease. Background jobs never dereference this runtime.
    std::weak_ptr<std::stop_source> pending_;
    void Supersede() noexcept {
        if(auto ticket=pending_.lock())ticket->request_stop();
        pending_.reset();
    }
    ExecutionResult ExecutePlan(const WorkflowExecutionPlan&,std::stop_token,
        std::atomic_size_t* progress);
    struct CacheEntry
    {
        NodeExecutionStatus status;
        NodeOutputs outputs;
    };

    void EnsureCacheEntries();
    void MarkNodeAndDownstreamDirty(const NodeId& nodeId);
    [[nodiscard]] bool BuildInputs(const WorkflowNode& node,
        NodeInputs& inputs, NodeFailure& failure,
        std::string& message) const;
    [[nodiscard]] bool ValidateOutputs(const WorkflowNode& node,
        const NodeOutputs& outputs) const noexcept;

    WorkflowGraph graph_;
    std::map<NodeId, std::shared_ptr<const INodeEvaluator>> evaluators_;
    std::map<NodeId, CacheEntry> cache_;
    std::uint64_t generation_ = 0;
    FormalOutputApplicationState formalApplication_;
};
}
