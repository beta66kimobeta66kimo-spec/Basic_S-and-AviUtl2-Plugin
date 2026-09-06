#pragma once

#include "Animation/AnimationTypes.h"
#include "FunctionAnalysis.h"

#include <optional>
#include <vector>

struct NormalizedProgress
{
    double value = 0.0;

    [[nodiscard]] static NormalizedProgress FromUnit(double value) noexcept;
    [[nodiscard]] static NormalizedProgress FromPercent(double value) noexcept;
};

// Compatibility boundary only. New analysis/transition code consumes the
// normalized value and therefore has no direct Host dependency.
struct HostProgressAdapter
{
    [[nodiscard]] static NormalizedProgress FromHostPercent(
        double hostProgress) noexcept;
};

enum class AnalysisParameterTarget
{
    PointX,
    IntegralUpperBound
};

struct AnalysisParameterChannel
{
    AnalysisParameterTarget target = AnalysisParameterTarget::PointX;
    double startValue = 0.0;
    double endValue = 0.0;
    Animation::AnimationCurve easing = Animation::AnimationCurve::Linear;
    bool enabled = true;
};

struct ResolvedAnalysisParameters
{
    MathematicalAnalysisState state;
    NormalizedProgress progress;
};

// UI-neutral typed-state helpers. Owner-draw HWND check state is never the
// authority for the editor-local integral animation channel.
[[nodiscard]] bool IsIntegralUpperAnimationEnabled(
    const MathematicalAnalysisState& state) noexcept;
void SetIntegralUpperAnimationEnabled(MathematicalAnalysisState& state,
    bool enabled) noexcept;

[[nodiscard]] double EvaluateAnalysisParameterChannel(
    const AnalysisParameterChannel& channel,
    NormalizedProgress progress) noexcept;

// Multiple channels are applied independently to one copy of the canonical
// analysis state. EvaluateAnalysis remains the sole calculation authority.
[[nodiscard]] std::optional<ResolvedAnalysisParameters>
ResolveAnalysisParameterChannels(const MathematicalAnalysisState& base,
    double domainMinimum, double domainMaximum, NormalizedProgress progress,
    const std::vector<AnalysisParameterChannel>& channels,
    AnalysisParameterSource source) noexcept;

[[nodiscard]] std::optional<ResolvedAnalysisParameters>
ResolveAnimatedAnalysisState(const MathematicalAnalysisState& base,
    double domainMinimum, double domainMaximum) noexcept;
