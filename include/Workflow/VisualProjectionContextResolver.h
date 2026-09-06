#pragma once

#include "WorkflowGraph.h"

#include <optional>
#include <vector>

namespace Workflow
{
enum class VisualProjectionResolutionStatus
{
    Resolved,
    Missing,
    Ambiguous,
    Cycle,
    InvalidType
};

struct VisualProjectionContextResolution
{
    VisualProjectionResolutionStatus status =
        VisualProjectionResolutionStatus::Missing;
    NodeId requestedNodeId;
    std::optional<NodeId> ownerNodeId;
    std::vector<NodeId> upstreamChain;
    std::vector<NodeId> candidateOwnerNodeIds;

    [[nodiscard]] bool IsResolved() const noexcept
    {
        return status == VisualProjectionResolutionStatus::Resolved &&
            ownerNodeId.has_value();
    }
};

// Multi-target editor projection authority. Style and Animation modifiers may
// legally resolve more than one canonical VisualNodeState; Statistical
// Analysis deliberately retains its single-target semantics.
struct VisualTargetSetResolution
{
    VisualProjectionResolutionStatus status =
        VisualProjectionResolutionStatus::Missing;
    NodeId requestedNodeId;
    std::vector<NodeId> ownerNodeIds;
    std::vector<NodeId> upstreamChain;
    std::vector<NodeId> candidateOwnerNodeIds;

    [[nodiscard]] bool IsResolved() const noexcept
    {
        return status == VisualProjectionResolutionStatus::Resolved &&
            !ownerNodeIds.empty();
    }
};

[[nodiscard]] VisualTargetSetResolution ResolveVisualTargetSet(
    const WorkflowGraph& graph, const NodeId& requestedNodeId) noexcept;

[[nodiscard]] VisualProjectionContextResolution
ResolveVisualProjectionContext(
    const WorkflowGraph& graph, const NodeId& requestedNodeId) noexcept;
}
