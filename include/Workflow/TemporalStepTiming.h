#pragma once

#include "Animation/AnimationTypes.h"
#include "TemporalEvaluationContext.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <span>

namespace Workflow
{
inline constexpr double kTemporalStepBoundaryEpsilon = 1.0e-12;

struct TemporalStepTiming
{
    std::uint64_t id = 0;
    bool enabled = true;
    double duration = 1.0;
    Animation::AnimationCurve easing = Animation::AnimationCurve::Linear;
};

struct TemporalStepResolution
{
    bool valid = false;
    bool hasActiveStep = false;
    std::size_t sourceIndex = 0;
    std::uint64_t id = 0;
    double linearProgress = 0.0;
    double easedProgress = 0.0;
    double totalDuration = 0.0;
    bool exactBoundary = false;
};

[[nodiscard]] inline TemporalStepResolution ResolveTemporalStep(
    std::span<const TemporalStepTiming> steps,
    TemporalEvaluationContext context) noexcept
{
    TemporalStepResolution result;
    if (!std::isfinite(context.normalizedProgress) ||
        context.normalizedProgress < 0.0 || context.normalizedProgress > 1.0)
        return result;
    std::size_t enabledCount = 0;
    std::size_t lastEnabled = 0;
    for (std::size_t index = 0; index < steps.size(); ++index)
    {
        const auto& step = steps[index];
        if (!step.enabled) continue;
        if (step.id == 0 || !std::isfinite(step.duration) ||
            step.duration <= 0.0 || step.easing < Animation::AnimationCurve::Linear ||
            step.easing > Animation::AnimationCurve::EaseInOut)
            return result;
        result.totalDuration += step.duration;
        if (!std::isfinite(result.totalDuration)) return {};
        lastEnabled = index;
        ++enabledCount;
    }
    result.valid = true;
    if (enabledCount == 0) return result;
    result.hasActiveStep = true;
    if (context.normalizedProgress >= 1.0)
    {
        result.sourceIndex = lastEnabled;
        result.id = steps[lastEnabled].id;
        result.linearProgress = 1.0;
        result.easedProgress = Animation::Evaluate(steps[lastEnabled].easing, 1.0f);
        result.exactBoundary = true;
        return result;
    }
    const double absolute = context.normalizedProgress * result.totalDuration;
    const double tolerance = kTemporalStepBoundaryEpsilon *
        (std::max)(1.0, std::abs(result.totalDuration));
    double start = 0.0;
    for (std::size_t index = 0; index < steps.size(); ++index)
    {
        const auto& step = steps[index];
        if (!step.enabled) continue;
        const double end = start + step.duration;
        if (absolute < end - tolerance)
        {
            result.sourceIndex = index;
            result.id = step.id;
            result.linearProgress = (std::clamp)(
                (absolute - start) / step.duration, 0.0, 1.0);
            result.easedProgress = Animation::Evaluate(step.easing,
                static_cast<float>(result.linearProgress));
            return result;
        }
        if (std::abs(absolute - end) <= tolerance)
        {
            for (std::size_t next = index + 1; next < steps.size(); ++next)
            {
                if (!steps[next].enabled) continue;
                result.sourceIndex = next;
                result.id = steps[next].id;
                result.linearProgress = 0.0;
                result.easedProgress = Animation::Evaluate(
                    steps[next].easing, 0.0f);
                result.exactBoundary = true;
                return result;
            }
        }
        start = end;
    }
    return {};
}
}
