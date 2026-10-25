#include "Workflow/TemporalVisualSequence.h"

#include "Animation/AnimationTypes.h"
#include "Workflow/TransitionWorkflowNode.h"

#include <algorithm>
#include <cmath>
#include <set>

namespace Workflow
{
namespace
{
constexpr double kBoundaryEpsilon = 1.0e-12;

struct InputResult
{
    TemporalSequenceStatus status = TemporalSequenceStatus::MissingInput;
    std::optional<NodeId> source;
};

InputResult FindInput(const WorkflowGraph& graph, const NodeId& nodeId,
    const PortId& portId) noexcept
{
    InputResult result;
    for (const auto& [connectionId, connection] : graph.Connections())
    {
        (void)connectionId;
        if (connection.targetNodeId != nodeId ||
            connection.targetPortId != portId) continue;
        if (result.source)
        {
            result.status = TemporalSequenceStatus::AmbiguousInput;
            return result;
        }
        const auto* sourceNode = graph.FindNode(connection.sourceNodeId);
        const auto* sourcePort = sourceNode
            ? sourceNode->FindPort(connection.sourcePortId) : nullptr;
        if (!sourceNode || !sourcePort ||
            sourcePort->direction != PortDirection::Output ||
            sourcePort->type != ValueType::VisualOutput)
        {
            result.status = TemporalSequenceStatus::InvalidConnection;
            return result;
        }
        result.source = connection.sourceNodeId;
    }
    result.status = result.source ? TemporalSequenceStatus::Resolved
                                  : TemporalSequenceStatus::MissingInput;
    return result;
}

bool IsTransparentVisualModifier(const WorkflowNode& node) noexcept
{
    const auto& type = node.TypeIdentity();
    return type == "style" || type == "animation" || type == "statistics";
}

struct Resolver
{
    const WorkflowGraph& graph;
    const WorkflowInstanceStore& store;
    std::set<NodeId> active;

    TemporalSequenceStatus Unwrap(const NodeId& requested, NodeId& result,
        std::size_t depth) noexcept
    {
        if (depth > kMaximumTemporalResolutionDepth)
            return TemporalSequenceStatus::TooLong;
        const auto* node = graph.FindNode(requested);
        if (!node) return TemporalSequenceStatus::MissingNode;
        if (!IsTransparentVisualModifier(*node))
        {
            result = requested;
            return TemporalSequenceStatus::Resolved;
        }
        const auto input = FindInput(graph, requested, PortId{"visual.in"});
        if (input.status != TemporalSequenceStatus::Resolved)
            return input.status;
        return Unwrap(*input.source, result, depth + 1);
    }

    TemporalSequenceStatus ResolveTransition(const NodeId& requested,
        TemporalVisualSequence& output, std::size_t depth) noexcept
    {
        if (depth > kMaximumTemporalResolutionDepth)
            return TemporalSequenceStatus::TooLong;
        NodeId transitionId;
        auto status = Unwrap(requested, transitionId, depth);
        if (status != TemporalSequenceStatus::Resolved) return status;
        const auto* node = graph.FindNode(transitionId);
        if (!node || node->TypeIdentity() != "transition")
            return TemporalSequenceStatus::UnsupportedProducer;
        if (!active.insert(transitionId).second)
            return TemporalSequenceStatus::Cycle;
        struct Guard
        {
            std::set<NodeId>& active;
            NodeId id;
            ~Guard() { active.erase(id); }
        } guard{active, transitionId};

        const auto inputA = FindInput(graph, transitionId,
            kTransitionInputAPortId);
        const auto inputB = FindInput(graph, transitionId,
            kTransitionInputBPortId);
        if (inputA.status != TemporalSequenceStatus::Resolved)
            return inputA.status;
        if (inputB.status != TemporalSequenceStatus::Resolved)
            return inputB.status;
        const auto* transition = store.FindTransition(transitionId);
        if (!transition) return TemporalSequenceStatus::MissingNode;
        if (!std::isfinite(transition->previewDurationSeconds) ||
            transition->previewDurationSeconds <= 0.0)
            return TemporalSequenceStatus::InvalidDuration;

        NodeId sourceId;
        status = Unwrap(*inputA.source, sourceId, depth + 1);
        if (status != TemporalSequenceStatus::Resolved) return status;
        const auto* sourceNode = graph.FindNode(sourceId);
        if (!sourceNode) return TemporalSequenceStatus::MissingNode;
        if (sourceNode->TypeIdentity() == "transition")
        {
            status = ResolveTransition(sourceId, output, depth + 1);
            if (status != TemporalSequenceStatus::Resolved) return status;
        }
        else
        {
            output.keyVisuals.push_back(*inputA.source);
        }

        NodeId targetId;
        status = Unwrap(*inputB.source, targetId, depth + 1);
        if (status != TemporalSequenceStatus::Resolved) return status;
        const auto* targetNode = graph.FindNode(targetId);
        if (!targetNode) return TemporalSequenceStatus::MissingNode;
        if (targetNode->TypeIdentity() == "transition")
            return TemporalSequenceStatus::UnsupportedBranching;
        if (output.segments.size() >= kMaximumTemporalSequenceSegments)
            return TemporalSequenceStatus::TooLong;
        if (output.keyVisuals.empty())
            return TemporalSequenceStatus::MissingInput;

        const NodeId sourceKey = output.keyVisuals.back();
        output.keyVisuals.push_back(*inputB.source);
        output.segments.push_back({transitionId, sourceKey, *inputB.source,
            *transition, transition->previewDurationSeconds});
        output.totalDuration += transition->previewDurationSeconds;
        return TemporalSequenceStatus::Resolved;
    }
};
}

bool TemporalVisualSequence::IsValid() const noexcept
{
    if (segments.empty() || segments.size() >
            kMaximumTemporalSequenceSegments ||
        keyVisuals.size() != segments.size() + 1 ||
        !std::isfinite(totalDuration) || totalDuration <= 0.0)
        return false;
    double sum = 0.0;
    for (std::size_t index = 0; index < segments.size(); ++index)
    {
        const auto& segment = segments[index];
        if (!std::isfinite(segment.duration) || segment.duration <= 0.0 ||
            segment.sourceVisualNodeId != keyVisuals[index] ||
            segment.targetVisualNodeId != keyVisuals[index + 1]) return false;
        sum += segment.duration;
    }
    return std::isfinite(sum) &&
        std::abs(sum - totalDuration) <= kBoundaryEpsilon *
            (std::max)(1.0, std::abs(totalDuration));
}

TemporalSequenceResolution ResolveTemporalVisualSequence(
    const WorkflowGraph& graph, const WorkflowInstanceStore& store,
    const NodeId& requestedNodeId) noexcept
{
    TemporalSequenceResolution result;
    TemporalVisualSequence sequence;
    Resolver resolver{graph, store};
    result.status = resolver.ResolveTransition(requestedNodeId, sequence, 0);
    if (result.status == TemporalSequenceStatus::Resolved && sequence.IsValid())
        result.sequence = std::move(sequence);
    else if (result.status == TemporalSequenceStatus::Resolved)
        result.status = TemporalSequenceStatus::UnsupportedProducer;
    return result;
}

std::optional<TemporalSegmentEvaluation> EvaluateTemporalVisualSequence(
    const TemporalVisualSequence& sequence,
    TemporalEvaluationContext context) noexcept
{
    if (!sequence.IsValid() ||
        !std::isfinite(context.normalizedProgress) ||
        context.normalizedProgress < 0.0 || context.normalizedProgress > 1.0)
        return std::nullopt;
    if (context.normalizedProgress >= 1.0)
    {
        const std::size_t last = sequence.segments.size() - 1;
        return TemporalSegmentEvaluation{last, 1.0,
            Animation::Evaluate(sequence.segments[last].transition.easing,
                1.0f), true};
    }
    const double absolute = context.normalizedProgress * sequence.totalDuration;
    double start = 0.0;
    for (std::size_t index = 0; index < sequence.segments.size(); ++index)
    {
        const double end = start + sequence.segments[index].duration;
        const double tolerance = kBoundaryEpsilon *
            (std::max)(1.0, sequence.totalDuration);
        // Exact internal boundaries canonically select the next segment at 0.
        if (absolute < end - tolerance)
        {
            const double local = (std::clamp)(
                (absolute - start) / sequence.segments[index].duration,
                0.0, 1.0);
            return TemporalSegmentEvaluation{index, local,
                Animation::Evaluate(sequence.segments[index].transition.easing,
                    static_cast<float>(local)), false};
        }
        if (std::abs(absolute - end) <= tolerance &&
            index + 1 < sequence.segments.size())
        {
            return TemporalSegmentEvaluation{index + 1, 0.0,
                Animation::Evaluate(
                    sequence.segments[index + 1].transition.easing, 0.0f),
                true};
        }
        start = end;
    }
    return std::nullopt;
}

std::optional<TemporalSegmentEvaluation> EvaluateTemporalVisualSegment(
    const TemporalVisualSequence& sequence, const NodeId& transitionNodeId,
    TemporalEvaluationContext localContext) noexcept
{
    if (!sequence.IsValid() || !transitionNodeId.IsValid() ||
        !std::isfinite(localContext.normalizedProgress) ||
        localContext.normalizedProgress < 0.0 ||
        localContext.normalizedProgress > 1.0) return std::nullopt;
    for (std::size_t index = 0; index < sequence.segments.size(); ++index)
    {
        const auto& segment = sequence.segments[index];
        if (segment.transitionNodeId != transitionNodeId) continue;
        const double local = localContext.normalizedProgress;
        return TemporalSegmentEvaluation{index, local,
            Animation::Evaluate(segment.transition.easing,
                static_cast<float>(local)), local == 0.0 || local == 1.0};
    }
    return std::nullopt;
}

TemporalSegmentCapabilityResolution ResolveTemporalSegmentCapabilities(
    const TemporalVisualSegment& segment, VisualEndpointCapabilities source,
    VisualEndpointCapabilities target) noexcept
{
    TemporalSegmentCapabilityResolution result;
    result.transition = segment.transition;
    result.plan = ResolveUniversalVisualTransition(source, target);
    if (!result.plan.IsValid()) return result;
    result.transition.mode = ResolveContextualTransitionMode(result.plan,
        result.transition.mode);
    if (result.transition.mode == TransitionMode::TangentMotion ||
        result.transition.mode == TransitionMode::Synchronized ||
        result.transition.mode == TransitionMode::IntegralAnimation)
    {
        result.status =
            TemporalSegmentCapabilityStatus::UnsupportedSpecializedMode;
        return result;
    }
    const auto strategy = ResolveTransitionStrategy(result.plan,
        result.transition.strategySelection);
    if (!strategy)
    {
        result.status = TemporalSegmentCapabilityStatus::UnsupportedStrategy;
        return result;
    }
    result.motionPlan = ResolveTransitionMotionPlan(result.plan, *strategy,
        result.transition.motion);
    if (!result.motionPlan.IsValid()) return result;
    result.status = TemporalSegmentCapabilityStatus::Resolved;
    return result;
}
}
