#include "Workflow/CrossVisualTransitionRuntime.h"

#include <algorithm>
#include <cmath>

namespace Workflow
{
namespace
{
bool Finite(TransitionPoint2D point) noexcept
{
    return std::isfinite(point.x) && std::isfinite(point.y);
}

TransitionPoint2D Mix(TransitionPoint2D a, TransitionPoint2D b, double t)
{
    return {a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t};
}

std::uint32_t MixColor(std::uint32_t a, std::uint32_t b, double t)
{
    const auto channel = [t](std::uint32_t x, std::uint32_t y)
    {
        return static_cast<std::uint32_t>(std::lround(
            static_cast<double>(x) + (static_cast<double>(y) - x) * t));
    };
    return channel((a >> 16) & 255u, (b >> 16) & 255u) << 16 |
        channel((a >> 8) & 255u, (b >> 8) & 255u) << 8 |
        channel(a & 255u, b & 255u);
}

std::vector<TransitionPoint2D> DegenerateBoundary(
    TransitionPoint2D anchor, std::size_t count)
{
    return std::vector<TransitionPoint2D>(count, anchor);
}

VisualTransitionStrategy SelectRuntimeStrategy(
    const UniversalVisualTransitionPlan& plan) noexcept
{
    for (const auto strategy : {VisualTransitionStrategy::RegionMorph,
             VisualTransitionStrategy::CurveMorph,
             VisualTransitionStrategy::Collapse,
             VisualTransitionStrategy::Expand,
             VisualTransitionStrategy::Connect,
             VisualTransitionStrategy::Disconnect,
             VisualTransitionStrategy::PositionMorph,
             VisualTransitionStrategy::DirectReassemble,
             VisualTransitionStrategy::Crossfade})
        if (plan.Supports(strategy)) return strategy;
    return VisualTransitionStrategy::Crossfade;
}

void AppendCrossfade(std::vector<TransitionDrawElement>& output,
    const TransitionGeometryInput& input, double opacity)
{
    for (const auto& element : input.elements)
    {
        if (element.boundary.size() >= 3)
            output.push_back({element.boundary, element.color, opacity, true});
        else output.push_back({{element.anchor}, element.color, opacity, false});
    }
    if (input.curve.size() >= 2)
        output.push_back({input.curve,
            input.elements.empty() ? 0x003769B9u : input.elements.front().color,
            opacity, false});
}
}

bool TransitionGeometryInput::IsValid() const noexcept
{
    if (!capabilities.IsValid() || elements.size() !=
        capabilities.elementCount) return false;
    for (const auto& element : elements)
    {
        if (!Finite(element.anchor)) return false;
        for (const auto point : element.boundary)
            if (!Finite(point)) return false;
    }
    for (const auto point : curve) if (!Finite(point)) return false;
    return true;
}

std::vector<TransitionPoint2D> ResampleTransitionPath(
    const std::vector<TransitionPoint2D>& points, std::size_t sampleCount,
    bool closed)
{
    if (points.empty() || sampleCount == 0) return {};
    if (points.size() == 1) return std::vector<TransitionPoint2D>(
        sampleCount, points.front());
    const std::size_t segmentCount = closed ? points.size() : points.size() - 1;
    std::vector<double> cumulative(segmentCount + 1, 0.0);
    for (std::size_t index = 0; index < segmentCount; ++index)
    {
        const auto a = points[index];
        const auto b = points[(index + 1) % points.size()];
        cumulative[index + 1] = cumulative[index] +
            std::hypot(b.x - a.x, b.y - a.y);
    }
    const double length = cumulative.back();
    if (!std::isfinite(length) || length <= 1.0e-12)
        return std::vector<TransitionPoint2D>(sampleCount, points.front());
    std::vector<TransitionPoint2D> result;
    result.reserve(sampleCount);
    for (std::size_t sample = 0; sample < sampleCount; ++sample)
    {
        const double fraction = closed
            ? static_cast<double>(sample) / sampleCount
            : (sampleCount == 1 ? 0.0 :
                static_cast<double>(sample) / (sampleCount - 1));
        const double distance = fraction * length;
        auto upper = std::upper_bound(cumulative.begin(), cumulative.end(),
            distance);
        std::size_t segment = upper == cumulative.begin() ? 0 :
            static_cast<std::size_t>(upper - cumulative.begin() - 1);
        segment = (std::min)(segment, segmentCount - 1);
        const double span = cumulative[segment + 1] - cumulative[segment];
        const double local = span <= 1.0e-12 ? 0.0 :
            (distance - cumulative[segment]) / span;
        result.push_back(Mix(points[segment],
            points[(segment + 1) % points.size()], local));
    }
    return result;
}

CrossVisualTransitionFrame EvaluateCrossVisualTransition(
    const UniversalVisualTransitionPlan& plan,
    const TransitionGeometryInput& source,
    const TransitionGeometryInput& target, double easedProgress,
    VisualTransitionStrategy strategy)
{
    CrossVisualTransitionFrame frame;
    if (!plan.IsValid() || !source.IsValid() || !target.IsValid() ||
        !std::isfinite(easedProgress)) return frame;
    const double t = (std::clamp)(easedProgress, 0.0, 1.0);
    frame.progress = t;
    if (!plan.Supports(strategy)) return frame;
    frame.strategy = strategy;
    if (frame.strategy == VisualTransitionStrategy::Crossfade)
    {
        AppendCrossfade(frame.elements, source, 1.0 - t);
        AppendCrossfade(frame.elements, target, t);
        frame.valid = !frame.elements.empty();
        return frame;
    }

    if (frame.strategy == VisualTransitionStrategy::CurveMorph &&
        source.curve.size() >= 2 && target.curve.size() >= 2)
    {
        const std::size_t samples = (std::max)({source.curve.size(),
            target.curve.size(), std::size_t{32}});
        const auto a = ResampleTransitionPath(source.curve, samples, false);
        const auto b = ResampleTransitionPath(target.curve, samples, false);
        TransitionDrawElement curve;
        curve.color = MixColor(source.elements.front().color,
            target.elements.front().color, t);
        curve.points.reserve(samples);
        for (std::size_t index = 0; index < samples; ++index)
            curve.points.push_back(Mix(a[index], b[index], t));
        frame.elements.push_back(std::move(curve));
        frame.valid = true;
        return frame;
    }

    if (frame.strategy == VisualTransitionStrategy::Connect ||
        frame.strategy == VisualTransitionStrategy::Disconnect)
    {
        for (const auto& edge : plan.correspondence.edges)
        {
            if (edge.sourceIndex >= source.elements.size() ||
                edge.targetIndex >= target.elements.size()) return {};
            const auto& a = source.elements[edge.sourceIndex];
            const auto& b = target.elements[edge.targetIndex];
            frame.elements.push_back({{Mix(a.anchor, b.anchor, t)},
                MixColor(a.color, b.color, t), 1.0, false});
        }
        const auto& curveInput = frame.strategy ==
            VisualTransitionStrategy::Connect ? target : source;
        if (curveInput.curve.size() >= 2)
            frame.elements.push_back({curveInput.curve,
                curveInput.elements.front().color,
                frame.strategy == VisualTransitionStrategy::Connect
                    ? t : 1.0 - t, false});
        frame.valid = !frame.elements.empty();
        return frame;
    }

    constexpr std::size_t kBoundarySamples = 32;
    for (const auto& edge : plan.correspondence.edges)
    {
        if (edge.sourceIndex >= source.elements.size() ||
            edge.targetIndex >= target.elements.size()) return {};
        const auto& aElement = source.elements[edge.sourceIndex];
        const auto& bElement = target.elements[edge.targetIndex];
        TransitionDrawElement draw;
        draw.color = MixColor(aElement.color, bElement.color, t);
        if (frame.strategy == VisualTransitionStrategy::PositionMorph)
        {
            draw.points.push_back(Mix(aElement.anchor, bElement.anchor, t));
        }
        else
        {
            const auto aBoundary = aElement.boundary.size() >= 3
                ? ResampleTransitionPath(aElement.boundary,
                    kBoundarySamples, true)
                : DegenerateBoundary(aElement.anchor, kBoundarySamples);
            const auto bBoundary = bElement.boundary.size() >= 3
                ? ResampleTransitionPath(bElement.boundary,
                    kBoundarySamples, true)
                : DegenerateBoundary(bElement.anchor, kBoundarySamples);
            auto a = aBoundary;
            auto b = bBoundary;
            double local = t;
            if (frame.strategy == VisualTransitionStrategy::DirectReassemble)
            {
                if (t <= .5)
                {
                    const auto mappedAnchor = Mix(aElement.anchor,
                        bElement.anchor, t * 2.0);
                    b = DegenerateBoundary(mappedAnchor, kBoundarySamples);
                    local = t * 2.0;
                }
                else
                {
                    a = DegenerateBoundary(bElement.anchor, kBoundarySamples);
                    local = (t - .5) * 2.0;
                }
            }
            draw.closed = true;
            draw.points.reserve(kBoundarySamples);
            for (std::size_t index = 0; index < kBoundarySamples; ++index)
                draw.points.push_back(Mix(a[index], b[index], local));
        }
        frame.elements.push_back(std::move(draw));
    }
    frame.valid = !frame.elements.empty();
    return frame;
}

CrossVisualTransitionFrame EvaluateCrossVisualTransition(
    const UniversalVisualTransitionPlan& plan,
    const TransitionGeometryInput& source,
    const TransitionGeometryInput& target, double easedProgress)
{
    return EvaluateCrossVisualTransition(plan, source, target,
        easedProgress, SelectRuntimeStrategy(plan));
}
}
