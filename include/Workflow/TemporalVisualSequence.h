#pragma once

#include "TemporalEvaluationContext.h"
#include "TransitionState.h"
#include "WorkflowGraph.h"
#include "WorkflowInstanceState.h"

#include <cstddef>
#include <optional>
#include <vector>

namespace Workflow
{
inline constexpr std::size_t kMaximumTemporalSequenceSegments = 3;
inline constexpr std::size_t kMaximumTemporalResolutionDepth = 32;

enum class TemporalSequenceStatus
{
    Resolved,
    MissingNode,
    MissingInput,
    AmbiguousInput,
    InvalidConnection,
    UnsupportedProducer,
    UnsupportedBranching,
    InvalidDuration,
    Cycle,
    TooLong
};

struct TemporalVisualSegment
{
    NodeId transitionNodeId;
    NodeId sourceVisualNodeId;
    NodeId targetVisualNodeId;
    TransitionNodeState transition;
    double duration = 0.0;
};

struct TemporalVisualSequence
{
    std::vector<NodeId> keyVisuals;
    std::vector<TemporalVisualSegment> segments;
    double totalDuration = 0.0;

    [[nodiscard]] bool IsValid() const noexcept;
};

struct TemporalSequenceResolution
{
    TemporalSequenceStatus status = TemporalSequenceStatus::MissingNode;
    std::optional<TemporalVisualSequence> sequence;

    [[nodiscard]] bool IsResolved() const noexcept
    {
        return status == TemporalSequenceStatus::Resolved &&
            sequence && sequence->IsValid();
    }
};

struct TemporalSegmentEvaluation
{
    std::size_t segmentIndex = 0;
    double linearProgress = 0.0;
    double easedProgress = 0.0;
    bool exactBoundary = false;
};

enum class TemporalSegmentCapabilityStatus
{
    Resolved,
    InvalidPlan,
    UnsupportedStrategy,
    UnsupportedSpecializedMode
};

struct TemporalSegmentCapabilityResolution
{
    TemporalSegmentCapabilityStatus status =
        TemporalSegmentCapabilityStatus::InvalidPlan;
    UniversalVisualTransitionPlan plan;
    MotionPlan motionPlan;
    TransitionNodeState transition;

    [[nodiscard]] bool IsResolved() const noexcept
    {
        return status == TemporalSegmentCapabilityStatus::Resolved &&
            plan.IsValid() && motionPlan.IsValid();
    }
};

[[nodiscard]] TemporalSequenceResolution ResolveTemporalVisualSequence(
    const WorkflowGraph& graph, const WorkflowInstanceStore& store,
    const NodeId& requestedNodeId) noexcept;

[[nodiscard]] std::optional<TemporalSegmentEvaluation>
EvaluateTemporalVisualSequence(const TemporalVisualSequence& sequence,
    TemporalEvaluationContext context) noexcept;

// Transition Editor playback is deliberately segment-local.  It still uses
// the flattened sequence as the endpoint authority, but maps 0..1 directly
// onto the segment owned by transitionNodeId instead of onto the whole chain.
[[nodiscard]] std::optional<TemporalSegmentEvaluation>
EvaluateTemporalVisualSegment(const TemporalVisualSequence& sequence,
    const NodeId& transitionNodeId,
    TemporalEvaluationContext localContext) noexcept;

// Capability/mode selection always belongs to the flattened segment's two
// canonical key visuals.  The producer node connected to visual.a may itself
// be a Transition and is never an endpoint classification authority.
[[nodiscard]] TemporalSegmentCapabilityResolution
ResolveTemporalSegmentCapabilities(const TemporalVisualSegment& segment,
    VisualEndpointCapabilities source,
    VisualEndpointCapabilities target) noexcept;
}
