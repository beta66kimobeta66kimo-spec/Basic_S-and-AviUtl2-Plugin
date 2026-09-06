#pragma once

#include "WorkflowGraph.h"

#include <optional>
#include <vector>

namespace Workflow
{
enum class PlanError
{
    None,
    MalformedTarget,
    MissingTargetNode,
    InvalidConnection,
    CardinalityViolation,
    CycleDetected
};

struct WorkflowExecutionPlan
{
    PlanError error = PlanError::None;
    std::vector<NodeId> order;
    std::vector<NodeId> cycleNodes;
    std::optional<NodeId> target;

    [[nodiscard]] bool IsValid() const noexcept
    {
        return error == PlanError::None;
    }
};

// Kahn topological sort with lexical stable NodeId tie-break. A targeted plan
// includes only the target and its transitive upstream dependency closure.
WorkflowExecutionPlan BuildExecutionPlan(const WorkflowGraph& graph,
    std::optional<NodeId> target = std::nullopt);
}
