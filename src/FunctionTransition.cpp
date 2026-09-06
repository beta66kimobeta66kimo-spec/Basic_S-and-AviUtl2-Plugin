#include "FunctionTransition.h"

#include "Animation/AnimationRuntime.h"

#include <algorithm>
#include <cmath>

namespace
{
constexpr double kDomainTolerance = 1.0e-9;

bool CompatibleDomains(const EvaluableFunction& first,
    const EvaluableFunction& second) noexcept
{
    const auto close = [](double a, double b)
    {
        const double scale = (std::max)({1.0, std::abs(a), std::abs(b)});
        return std::abs(a - b) <= kDomainTolerance * scale;
    };
    return close(first.DomainMinimum(), second.DomainMinimum()) &&
        close(first.DomainMaximum(), second.DomainMaximum());
}

struct BlendedEvaluation
{
    bool valid = false;
    double value = 0.0;
    std::optional<double> first;
    std::optional<double> second;
};

BlendedEvaluation EvaluateBlend(const EvaluableFunction& first,
    const EvaluableFunction& second, double x, double blend) noexcept
{
    const auto a = first.Evaluate(x);
    const auto b = second.Evaluate(x);
    if (!a.valid || !b.valid || !std::isfinite(a.value) ||
        !std::isfinite(b.value)) return {};
    BlendedEvaluation result;
    result.value = std::lerp(a.value, b.value, blend);
    result.valid = std::isfinite(result.value);
    const auto firstA = first.FirstDerivative(x);
    const auto firstB = second.FirstDerivative(x);
    if (firstA && firstB)
    {
        const double value = std::lerp(*firstA, *firstB, blend);
        if (std::isfinite(value)) result.first = value;
    }
    const auto secondA = first.SecondDerivative(x);
    const auto secondB = second.SecondDerivative(x);
    if (secondA && secondB)
    {
        const double value = std::lerp(*secondA, *secondB, blend);
        if (std::isfinite(value)) result.second = value;
    }
    return result;
}
}

FunctionTransitionFrame EvaluateFunctionTransitionFrame(
    const EvaluableFunction& first, const EvaluableFunction& second,
    NormalizedProgress progress, int easing,
    const MathematicalAnalysisState& analysis,
    std::size_t sampleCount) noexcept
{
    FunctionTransitionFrame result;
    if (!CompatibleDomains(first, second) || sampleCount < 2) return result;
    result.domainMinimum = first.DomainMinimum();
    result.domainMaximum = first.DomainMaximum();
    const double blend = Animation::Evaluate(
        static_cast<Animation::AnimationCurve>((std::clamp)(easing, 0, 3)),
        static_cast<float>(progress.value));
    if (!std::isfinite(blend)) return result;
    result.progress = (std::clamp)(blend, 0.0, 1.0);
    result.samples.reserve(sampleCount);
    for (std::size_t index = 0; index < sampleCount; ++index)
    {
        const double t = static_cast<double>(index) /
            static_cast<double>(sampleCount - 1);
        const double x = std::lerp(result.domainMinimum,
            result.domainMaximum, t);
        const BlendedEvaluation value = EvaluateBlend(first, second, x,
            result.progress);
        if (!value.valid)
        {
            result.samples.clear();
            return result;
        }
        result.samples.push_back({x, value.value});
    }

    std::vector<AnalysisParameterChannel> channels;
    const auto curve = static_cast<Animation::AnimationCurve>(
        (std::clamp)(analysis.animationEasing, 0, 3));
    if (analysis.pointSource != AnalysisParameterSource::Manual)
        channels.push_back({AnalysisParameterTarget::PointX,
            analysis.pointStart, analysis.pointEnd, curve, true});
    if (analysis.integralUpperSource != AnalysisParameterSource::Manual)
        channels.push_back({AnalysisParameterTarget::IntegralUpperBound,
            analysis.integralUpperStart, analysis.integralUpperEnd, curve,
            true});
    const auto parameters = ResolveAnalysisParameterChannels(analysis,
        result.domainMinimum, result.domainMaximum, progress, channels,
        AnalysisParameterSource::Transition);
    if (!parameters) return result;
    MathematicalAnalysisState resolved = parameters->state;
    const BlendedEvaluation point = EvaluateBlend(first, second,
        resolved.pointX, result.progress);
    if (point.valid)
    {
        result.analysis.pointValid = true;
        result.analysis.pointX = resolved.pointX;
        result.analysis.value = point.value;
        result.analysis.firstDerivative = point.first;
        result.analysis.secondDerivative = point.second;
        if (resolved.tangentEnabled && point.first)
            result.analysis.tangent = {true, resolved.pointX, point.value,
                *point.first};
    }
    // Integral of the linear blend equals the same linear blend of the two
    // signed integrals, preserving reversed-bound semantics.
    if (resolved.integralEnabled)
    {
        const auto integralA = first.DefiniteIntegral(resolved.integralA,
            resolved.integralB);
        const auto integralB = second.DefiniteIntegral(resolved.integralA,
            resolved.integralB);
        if (integralA && integralB)
        {
            result.analysis.integral = std::lerp(*integralA, *integralB,
                result.progress);
            result.analysis.integralValid =
                std::isfinite(result.analysis.integral);
        }
    }
    result.valid = result.samples.size() == sampleCount;
    return result;
}
