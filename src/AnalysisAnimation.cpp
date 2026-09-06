#include "AnalysisAnimation.h"

#include <algorithm>
#include <cmath>

NormalizedProgress NormalizedProgress::FromUnit(double value) noexcept
{
    if (!std::isfinite(value)) value = 0.0;
    return {std::clamp(value, 0.0, 1.0)};
}

NormalizedProgress NormalizedProgress::FromPercent(double value) noexcept
{
    return FromUnit(value / 100.0);
}

NormalizedProgress HostProgressAdapter::FromHostPercent(
    double hostProgress) noexcept
{
    return NormalizedProgress::FromPercent(hostProgress);
}

bool IsIntegralUpperAnimationEnabled(
    const MathematicalAnalysisState& state) noexcept
{
    return state.integralUpperSource != AnalysisParameterSource::Manual;
}

void SetIntegralUpperAnimationEnabled(MathematicalAnalysisState& state,
    bool enabled) noexcept
{
    state.integralUpperSource = enabled
        ? AnalysisParameterSource::Animation
        : AnalysisParameterSource::Manual;
}

double EvaluateAnalysisParameterChannel(const AnalysisParameterChannel& channel,
    NormalizedProgress progress) noexcept
{
    if (!channel.enabled || !std::isfinite(channel.startValue) ||
        !std::isfinite(channel.endValue)) return channel.startValue;
    const float eased = Animation::Evaluate(channel.easing,
        static_cast<float>(NormalizedProgress::FromUnit(progress.value).value));
    return channel.startValue +
        (channel.endValue - channel.startValue) * static_cast<double>(eased);
}

std::optional<ResolvedAnalysisParameters> ResolveAnalysisParameterChannels(
    const MathematicalAnalysisState& base, double domainMinimum,
    double domainMaximum, NormalizedProgress progress,
    const std::vector<AnalysisParameterChannel>& channels,
    AnalysisParameterSource source) noexcept
{
    if (!std::isfinite(domainMinimum) || !std::isfinite(domainMaximum) ||
        !(domainMaximum > domainMinimum)) return std::nullopt;
    ResolvedAnalysisParameters result{base,
        NormalizedProgress::FromUnit(progress.value)};
    for (const auto& channel : channels)
    {
        if (!channel.enabled) continue;
        const double value = EvaluateAnalysisParameterChannel(channel,
            result.progress);
        if (!std::isfinite(value)) return std::nullopt;
        if (channel.target == AnalysisParameterTarget::PointX)
        {
            if (!SetAnalysisPoint(result.state, value, domainMinimum,
                domainMaximum, source)) return std::nullopt;
        }
        else if (channel.target == AnalysisParameterTarget::IntegralUpperBound)
        {
            result.state.integralB = value;
        }
    }
    return result;
}

std::optional<ResolvedAnalysisParameters> ResolveAnimatedAnalysisState(
    const MathematicalAnalysisState& base, double domainMinimum,
    double domainMaximum) noexcept
{
    std::vector<AnalysisParameterChannel> channels;
    const auto easing = static_cast<Animation::AnimationCurve>(
        std::clamp(base.animationEasing, 0, 3));
    AnalysisParameterSource source = AnalysisParameterSource::Manual;
    if (base.pointSource != AnalysisParameterSource::Manual)
    {
        channels.push_back({AnalysisParameterTarget::PointX,
            base.pointStart, base.pointEnd, easing, true});
        source = base.pointSource;
    }
    if (base.integralUpperSource != AnalysisParameterSource::Manual)
    {
        channels.push_back({AnalysisParameterTarget::IntegralUpperBound,
            base.integralUpperStart, base.integralUpperEnd, easing, true});
        if (source == AnalysisParameterSource::Manual)
            source = base.integralUpperSource;
    }
    return ResolveAnalysisParameterChannels(base, domainMinimum, domainMaximum,
        NormalizedProgress::FromUnit(base.animationProgress), channels, source);
}
