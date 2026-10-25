#include "Workflow/TransitionMotionGrammar.h"

#include <algorithm>
#include <cmath>

namespace Workflow
{
namespace
{
double Clamp01(double value) noexcept
{
    return (std::clamp)(value, 0.0, 1.0);
}

double Smooth(double value) noexcept
{
    value = Clamp01(value);
    return value * value * (3.0 - 2.0 * value);
}

void AddPhase(MotionPlan& plan, MotionPrimitive primitive, double start,
    double end, MotionCurvePolicy curve, double strength = 1.0)
{
    plan.phases.push_back({primitive, start, end, curve, strength});
}
}

VisualMotionHints ResolveVisualMotionHints(
    const VisualEndpointCapabilities& capabilities) noexcept
{
    VisualMotionHints hints;
    if (!capabilities.IsValid()) return hints;
    if (!HasTopology(capabilities.topology, VisualTopology::Continuous))
        hints.flags = hints.flags | VisualMotionHint::DiscreteElements;
    if (HasTopology(capabilities.topology, VisualTopology::ChainConnected))
        hints.flags = hints.flags | VisualMotionHint::Directional;
    if (HasTopology(capabilities.topology, VisualTopology::Continuous))
        hints.flags = hints.flags | VisualMotionHint::ContinuousFormation;
    switch (capabilities.kind)
    {
    case VisualEndpointKind::Bar:
        hints.flags = hints.flags | VisualMotionHint::BaselineAnchored |
            VisualMotionHint::DiscreteElements;
        hints.preferredOrigin = PreferredMotionOrigin::Baseline;
        break;
    case VisualEndpointKind::Pie:
    case VisualEndpointKind::Rose:
        hints.flags = hints.flags | VisualMotionHint::Radial |
            VisualMotionHint::SharedCenter;
        hints.preferredOrigin = PreferredMotionOrigin::SharedCenter;
        break;
    case VisualEndpointKind::Line:
    case VisualEndpointKind::Function:
    case VisualEndpointKind::NormalDistribution:
        hints.flags = hints.flags | VisualMotionHint::Directional;
        hints.preferredOrigin = PreferredMotionOrigin::Start;
        break;
    case VisualEndpointKind::Heatmap:
        hints.flags = hints.flags | VisualMotionHint::DiscreteElements;
        hints.preferredOrigin = PreferredMotionOrigin::Center;
        break;
    default:
        hints.preferredOrigin = PreferredMotionOrigin::Center;
        break;
    }
    return hints;
}

bool MotionPlan::IsValid() const noexcept
{
    if (!ValidateTransitionMotionSettings(settings) || phases.empty() ||
        !bridge.IsValid() || !spatialInteraction.IsValid())
        return false;
    for (const auto& phase : phases)
        if (!std::isfinite(phase.start) || !std::isfinite(phase.end) ||
            !std::isfinite(phase.strength) || phase.start < 0.0 ||
            phase.end < phase.start || phase.end > 1.0 ||
            phase.strength < 0.0 || phase.strength > 1.0)
            return false;
    return true;
}

MotionPlan ResolveTransitionMotionPlan(
    const UniversalVisualTransitionPlan& transition,
    VisualTransitionStrategy strategy,
    const TransitionMotionSettings& settings) noexcept
{
    MotionPlan plan;
    plan.strategy = strategy;
    plan.settings = settings;
    plan.sourceHints = ResolveVisualMotionHints(transition.source);
    plan.targetHints = ResolveVisualMotionHints(transition.target);
    plan.correspondenceCount = transition.correspondence.edges.size();
    plan.bridge = transition.bridge;
    plan.spatialInteraction = transition.spatialInteraction;
    if (!transition.IsValid() || !transition.Supports(strategy) ||
        !ValidateTransitionMotionSettings(settings))
        return plan;

    if (strategy == VisualTransitionStrategy::Crossfade ||
        settings.profile == MotionProfile::Direct)
    {
        AddPhase(plan, MotionPrimitive::Travel, 0.0, 1.0,
            settings.profile == MotionProfile::Direct
                ? MotionCurvePolicy::Linear : MotionCurvePolicy::Smooth);
        return plan;
    }

    const bool directionalPair =
        HasMotionHint(plan.sourceHints.flags, VisualMotionHint::Directional) &&
        HasMotionHint(plan.targetHints.flags, VisualMotionHint::Directional);
    const double expressive = settings.profile == MotionProfile::Expressive
        ? 1.0 : 0.65;
    if (!directionalPair && (plan.sourceHints.flags != VisualMotionHint::None))
        AddPhase(plan, MotionPrimitive::Release, 0.0, 0.28,
            MotionCurvePolicy::EaseOut, expressive);

    if (transition.correspondence.sourceCount <
        transition.correspondence.targetCount)
        AddPhase(plan, MotionPrimitive::Split, 0.08, 0.58,
            MotionCurvePolicy::Smooth, expressive);
    else if (transition.correspondence.sourceCount >
        transition.correspondence.targetCount)
        AddPhase(plan, MotionPrimitive::Merge, 0.08, 0.62,
            MotionCurvePolicy::Smooth, expressive);

    if (plan.bridge.kind == RepresentationBridgeKind::Extrude)
    {
        AddPhase(plan, MotionPrimitive::Release, 0.0, 0.24,
            MotionCurvePolicy::EaseOut, expressive);
        AddPhase(plan, MotionPrimitive::Travel, 0.12, 0.78,
            MotionCurvePolicy::Smooth, 1.0);
        AddPhase(plan, MotionPrimitive::Expand, 0.28, 0.94,
            MotionCurvePolicy::EaseOut, expressive);
        AddPhase(plan, MotionPrimitive::Reassemble, 0.58, 0.97,
            MotionCurvePolicy::EaseOut, expressive);
    }
    else if (plan.bridge.kind == RepresentationBridgeKind::Absorb)
    {
        AddPhase(plan, MotionPrimitive::Collapse, 0.02, 0.66,
            MotionCurvePolicy::EaseIn, expressive);
        AddPhase(plan, MotionPrimitive::Travel, 0.12, 0.80,
            MotionCurvePolicy::Smooth, 1.0);
        if (HasRepresentation(transition.target.representations,
                VisualRepresentation::Curves1D))
            AddPhase(plan, MotionPrimitive::Connect, 0.42, 0.96,
                MotionCurvePolicy::EaseIn, 1.0);
    }
    else if (plan.bridge.kind == RepresentationBridgeKind::Fuse)
    {
        AddPhase(plan, MotionPrimitive::Release, 0.0, 0.26,
            MotionCurvePolicy::EaseOut, expressive);
        AddPhase(plan, MotionPrimitive::Travel, 0.12, 0.88,
            MotionCurvePolicy::Smooth, 1.0);
        AddPhase(plan, MotionPrimitive::Reassemble, 0.48, 0.97,
            MotionCurvePolicy::EaseOut, expressive);
    }
    else if (strategy == VisualTransitionStrategy::Connect)
        AddPhase(plan, MotionPrimitive::Connect, 0.42, 0.94,
            MotionCurvePolicy::EaseIn, 1.0);
    else if (strategy == VisualTransitionStrategy::Disconnect)
        AddPhase(plan, MotionPrimitive::Disconnect, 0.02, 0.58,
            MotionCurvePolicy::EaseOut, 1.0);
    else
    {
        if (!directionalPair && (strategy == VisualTransitionStrategy::Collapse ||
            strategy == VisualTransitionStrategy::DirectReassemble))
            AddPhase(plan, MotionPrimitive::Collapse, 0.04, 0.42,
                MotionCurvePolicy::EaseIn, expressive);
        AddPhase(plan, MotionPrimitive::Travel, directionalPair ? 0.0 : 0.18,
            directionalPair ? 0.92 : 0.82, MotionCurvePolicy::Smooth, 1.0);
        if (!directionalPair && (strategy == VisualTransitionStrategy::Expand ||
            strategy == VisualTransitionStrategy::DirectReassemble))
            AddPhase(plan, MotionPrimitive::Expand, 0.50, 0.94,
                MotionCurvePolicy::EaseOut, expressive);
        if (!directionalPair || transition.source.kind != transition.target.kind)
            AddPhase(plan, MotionPrimitive::Reassemble, 0.56, 0.96,
                MotionCurvePolicy::EaseOut, expressive);
    }
    if (settings.settle > 0.0)
        AddPhase(plan, MotionPrimitive::Settle, 0.84, 1.0,
            MotionCurvePolicy::Settle, settings.settle);
    return plan;
}

MotionEvaluation EvaluateTransitionMotion(const MotionPlan& plan,
    double progress, std::size_t correspondenceIndex,
    double correspondenceWeight) noexcept
{
    MotionEvaluation result;
    if (!plan.IsValid() || !std::isfinite(progress) ||
        !std::isfinite(correspondenceWeight) || correspondenceWeight <= 0.0)
        return result;
    const double t = Clamp01(progress);
    if (t <= 0.0 || t >= 1.0)
    {
        result.progress = t;
        return result;
    }
    const std::size_t count = (std::max)(plan.correspondenceCount,
        std::size_t{1});
    const double rank = count <= 1 ? 0.0 :
        static_cast<double>(correspondenceIndex) /
            static_cast<double>(count - 1);
    const double centrality = count <= 1 ? 0.0 :
        std::abs(rank - 0.5) * 2.0;
    const double stableOrder = HasMotionHint(plan.targetHints.flags,
        VisualMotionHint::SharedCenter) ? centrality : rank;
    const double profileScale = plan.settings.profile == MotionProfile::Direct
        ? 0.0 : (plan.settings.profile == MotionProfile::Expressive ? 0.34 : 0.22);
    const double weightScale = Clamp01(1.0 / correspondenceWeight) * 0.15;
    const double delay = (std::min)(0.45,
        plan.settings.stagger * profileScale * stableOrder + weightScale *
        plan.settings.stagger * stableOrder);
    const double local = Clamp01((t - delay) / (1.0 - delay));
    result.progress = plan.settings.profile == MotionProfile::Direct
        ? local : Smooth(local);
    if (plan.settings.profile != MotionProfile::Direct && t > 0.84 &&
        plan.settings.settle > 0.0)
    {
        const double settleProgress = Clamp01((t - 0.84) / 0.16);
        result.progress = Clamp01(result.progress - plan.settings.settle *
            0.08 * std::sin(3.14159265358979323846 * settleProgress));
    }
    const double direction = (correspondenceIndex & 1u) == 0u ? 1.0 : -1.0;
    result.arcOffset = direction * plan.settings.travelArc *
        std::sin(3.14159265358979323846 * result.progress);
    if (!std::isfinite(result.progress) || !std::isfinite(result.arcOffset))
        return {};
    return result;
}
}
