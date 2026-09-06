#include "Workflow/LiquidTransitionAppearance.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>

namespace Workflow
{
namespace
{
TransitionPoint2D Centroid(const std::vector<TransitionPoint2D>& points)
{
    TransitionPoint2D result{};
    for (const auto point : points)
    {
        result.x += point.x;
        result.y += point.y;
    }
    const double count = static_cast<double>(points.size());
    if (count > 0.0)
    {
        result.x /= count;
        result.y /= count;
    }
    return result;
}

TransitionPoint2D Mix(TransitionPoint2D a, TransitionPoint2D b,
    double progress) noexcept
{
    return {a.x + (b.x - a.x) * progress,
        a.y + (b.y - a.y) * progress};
}

bool Finite(TransitionPoint2D point) noexcept
{
    return std::isfinite(point.x) && std::isfinite(point.y);
}

CrossVisualTransitionFrame ApplySpatialPropagation(
    const CrossVisualTransitionFrame& base,
    const UniversalVisualTransitionPlan& plan,
    const TransitionGeometryInput& source,
    const TransitionGeometryInput& target,
    const TransitionAppearanceSettings& settings)
{
    const double fluidity = ClampLiquidFluidity(settings.fluidity);
    if (!base.valid || fluidity <= 0.0 || base.progress <= 0.0 ||
        base.progress >= 1.0 || !SupportsLiquidAppearance(base.strategy))
        return base;

    constexpr std::size_t kTemporalIntervals = 16;
    std::array<CrossVisualTransitionFrame, kTemporalIntervals + 1> frames;
    for (std::size_t index = 0; index <= kTemporalIntervals; ++index)
    {
        frames[index] = EvaluateCrossVisualTransition(plan, source, target,
            static_cast<double>(index) / kTemporalIntervals, base.strategy);
        if (!frames[index].valid ||
            frames[index].elements.size() != base.elements.size()) return base;
    }

    CrossVisualTransitionFrame result = base;
    const std::size_t sampleCount = ResolveLiquidSampleBudget(settings.quality,
        base.elements.size());
    for (std::size_t elementIndex = 0;
        elementIndex < result.elements.size(); ++elementIndex)
    {
        auto& output = result.elements[elementIndex];
        if (!output.closed || output.points.size() < 3) continue;
        std::array<std::vector<TransitionPoint2D>, kTemporalIntervals + 1>
            samples;
        for (std::size_t frameIndex = 0;
            frameIndex <= kTemporalIntervals; ++frameIndex)
        {
            const auto& element = frames[frameIndex].elements[elementIndex];
            if (!element.closed || element.points.size() < 3) return base;
            samples[frameIndex] = ResampleTransitionPath(element.points,
                sampleCount, true);
            if (samples[frameIndex].size() != sampleCount) return base;
        }
        output.points = ResampleTransitionPath(output.points, sampleCount, true);
        if (output.points.size() != sampleCount) return base;

        const auto startCenter = Centroid(samples.front());
        const auto endCenter = Centroid(samples.back());
        const double motionX = endCenter.x - startCenter.x;
        const double motionY = endCenter.y - startCenter.y;
        const double motionLength = std::hypot(motionX, motionY);
        std::vector<double> coordinates(sampleCount);
        double minimum = 0.0;
        double maximum = 0.0;
        for (std::size_t pointIndex = 0; pointIndex < sampleCount; ++pointIndex)
        {
            double coordinate = 0.0;
            if (base.strategy == VisualTransitionStrategy::Collapse)
                coordinate = std::hypot(samples.front()[pointIndex].x -
                    endCenter.x, samples.front()[pointIndex].y - endCenter.y);
            else if (base.strategy == VisualTransitionStrategy::Expand)
                coordinate = std::hypot(samples.back()[pointIndex].x -
                    startCenter.x, samples.back()[pointIndex].y - startCenter.y);
            else if (motionLength > 1.0e-12)
                coordinate = ((samples.front()[pointIndex].x - startCenter.x) *
                    motionX + (samples.front()[pointIndex].y - startCenter.y) *
                    motionY) / motionLength;
            coordinates[pointIndex] = coordinate;
            if (pointIndex == 0) minimum = maximum = coordinate;
            else
            {
                minimum = (std::min)(minimum, coordinate);
                maximum = (std::max)(maximum, coordinate);
            }
        }
        const double span = maximum - minimum;
        const double maximumDelay = 0.30 * fluidity;
        for (std::size_t pointIndex = 0; pointIndex < sampleCount; ++pointIndex)
        {
            double phase = span > 1.0e-12
                ? (coordinates[pointIndex] - minimum) / span : 0.5;
            // Moving regions propagate from the leading edge. Collapse and
            // expand propagate radially from the attraction/expansion seed.
            if (base.strategy != VisualTransitionStrategy::Collapse &&
                base.strategy != VisualTransitionStrategy::Expand)
                phase = 1.0 - phase;
            const double local = maximumDelay >= 1.0
                ? base.progress
                : (std::clamp)((base.progress - phase * maximumDelay) /
                    (1.0 - maximumDelay), 0.0, 1.0);
            const double temporal = local * kTemporalIntervals;
            const auto lower = (std::min)(static_cast<std::size_t>(temporal),
                kTemporalIntervals - 1);
            const double fraction = temporal - static_cast<double>(lower);
            const auto point = Mix(samples[lower][pointIndex],
                samples[lower + 1][pointIndex], fraction);
            if (!Finite(point)) return base;
            output.points[pointIndex] = point;
        }
    }
    return result;
}

double EventEnvelope(double progress, double eventProgress) noexcept
{
    const double left = eventProgress <= 1.0e-9 ? 1.0 :
        progress / eventProgress;
    const double right = eventProgress >= 1.0 - 1.0e-9 ? 1.0 :
        (1.0 - progress) / (1.0 - eventProgress);
    return (std::clamp)((std::min)(left, right), 0.0, 1.0);
}
}

CrossVisualTransitionFrame ApplyTransitionAppearance(
    const CrossVisualTransitionFrame& base,
    const UniversalVisualTransitionPlan& plan,
    const TransitionAppearanceSettings& settings)
{
    const double fluidity = ClampLiquidFluidity(settings.fluidity);
    if (!base.valid || settings.mode == TransitionAppearanceMode::Standard ||
        fluidity <= 0.0 ||
        !std::isfinite(settings.splitMergeEventProgress) ||
        settings.splitMergeEventProgress < 0.0 ||
        settings.splitMergeEventProgress > 1.0 ||
        !SupportsLiquidAppearance(base.strategy) || !plan.IsValid() ||
        base.progress <= 0.0 || base.progress >= 1.0)
        return base;

    CrossVisualTransitionFrame result = base;
    const std::size_t samples = ResolveLiquidSampleBudget(settings.quality,
        result.elements.size());
    const double progressEnvelope = 4.0 * base.progress *
        (1.0 - base.progress);
    const double eventEnvelope = EventEnvelope(base.progress,
        settings.splitMergeEventProgress);
    const double strength = fluidity * progressEnvelope *
        (0.55 + 0.45 * eventEnvelope);
    std::vector<TransitionPoint2D> centers(result.elements.size());
    for (std::size_t index = 0; index < result.elements.size(); ++index)
        if (result.elements[index].closed)
            centers[index] = Centroid(result.elements[index].points);
    const bool split = plan.correspondence.sourceCount <
        plan.correspondence.targetCount;
    const bool merge = plan.correspondence.sourceCount >
        plan.correspondence.targetCount;
    bool applied = false;
    for (std::size_t elementIndex = 0;
        elementIndex < result.elements.size(); ++elementIndex)
    {
        auto& element = result.elements[elementIndex];
        if (!element.closed || element.points.size() < 3) continue;
        element.points = ResampleTransitionPath(element.points, samples, true);
        const auto center = Centroid(element.points);
        TransitionPoint2D groupCenter = center;
        std::size_t groupCount = 0;
        if ((split || merge) &&
            elementIndex < plan.correspondence.edges.size())
        {
            const auto key = split
                ? plan.correspondence.edges[elementIndex].sourceIndex
                : plan.correspondence.edges[elementIndex].targetIndex;
            for (std::size_t branch = 0;
                branch < plan.correspondence.edges.size() &&
                branch < centers.size(); ++branch)
            {
                const auto branchKey = split
                    ? plan.correspondence.edges[branch].sourceIndex
                    : plan.correspondence.edges[branch].targetIndex;
                if (branchKey != key) continue;
                if (groupCount == 0) groupCenter = {};
                groupCenter.x += centers[branch].x;
                groupCenter.y += centers[branch].y;
                ++groupCount;
            }
            if (groupCount > 0)
            {
                groupCenter.x /= groupCount;
                groupCenter.y /= groupCount;
            }
        }
        double cohesion = 0.0;
        if (split && settings.splitMergeEventProgress > 1.0e-9)
            cohesion = (std::clamp)((settings.splitMergeEventProgress -
                base.progress) / settings.splitMergeEventProgress, 0.0, 1.0);
        else if (merge && settings.splitMergeEventProgress < 1.0 - 1.0e-9)
            cohesion = (std::clamp)((base.progress -
                settings.splitMergeEventProgress) /
                (1.0 - settings.splitMergeEventProgress), 0.0, 1.0);
        const double attraction = cohesion * progressEnvelope *
            fluidity * 0.35;
        for (std::size_t index = 0; index < element.points.size(); ++index)
        {
            auto& point = element.points[index];
            const double dx = point.x - center.x;
            const double dy = point.y - center.y;
            const double radius = std::hypot(dx, dy);
            if (radius <= 1.0e-12) continue;
            const double phase = 2.0 * std::numbers::pi_v<double> *
                (static_cast<double>(index) / element.points.size()) +
                static_cast<double>(elementIndex % 7) * 0.43;
            // A bounded, coherent two-lobe deformation gives a liquid
            // bulge/neck without random noise or temporal state.
            const double radial = radius * 0.085 * strength *
                (0.65 * std::sin(phase) + 0.35 * std::sin(2.0 * phase));
            point.x += dx / radius * radial;
            point.y += dy / radius * radial;
            point.x += (groupCenter.x - center.x) * attraction;
            point.y += (groupCenter.y - center.y) * attraction;
        }
        applied = true;
    }
    result.appearance = applied ? TransitionAppearanceMode::Liquid :
        TransitionAppearanceMode::Standard;
    result.appearanceApplied = applied;
    return result;
}

CrossVisualTransitionFrame EvaluatePresentedTransition(
    const UniversalVisualTransitionPlan& plan,
    const TransitionGeometryInput& source,
    const TransitionGeometryInput& target, double easedProgress,
    TransitionStrategySelection strategySelection,
    const TransitionAppearanceSettings& appearance)
{
    const auto strategy = ResolveTransitionStrategy(plan, strategySelection);
    if (!strategy) return {};
    const auto base = EvaluateCrossVisualTransition(plan, source, target,
        easedProgress, *strategy);
    const auto propagated = appearance.mode == TransitionAppearanceMode::Liquid
        ? ApplySpatialPropagation(base, plan, source, target, appearance) : base;
    return ApplyTransitionAppearance(propagated, plan, appearance);
}
}
