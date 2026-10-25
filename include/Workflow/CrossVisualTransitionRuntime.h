#pragma once

#include "UniversalVisualTransition.h"
#include "TransitionPresentation.h"

#include <cstdint>
#include <vector>

namespace Workflow
{
struct MotionPlan;
struct TransitionPoint2D
{
    double x = 0.0;
    double y = 0.0;
    bool operator==(const TransitionPoint2D&) const = default;
};

struct TransitionElementGeometry
{
    std::vector<TransitionPoint2D> boundary;
    TransitionPoint2D anchor;
    std::uint32_t color = 0;
    bool operator==(const TransitionElementGeometry&) const = default;
};

struct TransitionGeometryInput
{
    VisualEndpointCapabilities capabilities;
    std::vector<TransitionElementGeometry> elements;
    std::vector<TransitionPoint2D> curve;

    [[nodiscard]] bool IsValid() const noexcept;
};

struct TransitionDrawElement
{
    std::vector<TransitionPoint2D> points;
    std::uint32_t color = 0;
    double opacity = 1.0;
    bool closed = false;
    bool operator==(const TransitionDrawElement&) const = default;
};

struct CrossVisualTransitionFrame
{
    VisualTransitionStrategy strategy = VisualTransitionStrategy::Crossfade;
    std::vector<TransitionDrawElement> elements;
    double progress = 0.0;
    bool valid = false;
    TransitionAppearanceMode appearance = TransitionAppearanceMode::Standard;
    bool appearanceApplied = false;
};

[[nodiscard]] std::vector<TransitionPoint2D> ResampleTransitionPath(
    const std::vector<TransitionPoint2D>& points, std::size_t sampleCount,
    bool closed);

[[nodiscard]] CrossVisualTransitionFrame EvaluateCrossVisualTransition(
    const UniversalVisualTransitionPlan& plan,
    const TransitionGeometryInput& source,
    const TransitionGeometryInput& target, double easedProgress,
    VisualTransitionStrategy strategy);

[[nodiscard]] CrossVisualTransitionFrame EvaluateCrossVisualTransition(
    const UniversalVisualTransitionPlan& plan,
    const TransitionGeometryInput& source,
    const TransitionGeometryInput& target, double easedProgress,
    VisualTransitionStrategy strategy, const MotionPlan& motionPlan);

[[nodiscard]] CrossVisualTransitionFrame EvaluateCrossVisualTransition(
    const UniversalVisualTransitionPlan& plan,
    const TransitionGeometryInput& source,
    const TransitionGeometryInput& target, double easedProgress);
}
