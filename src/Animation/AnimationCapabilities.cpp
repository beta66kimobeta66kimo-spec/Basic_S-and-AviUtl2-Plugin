#include "Animation/AnimationCapabilities.h"

#include <algorithm>
#include <cmath>

namespace Animation
{
namespace
{
template <typename Enum>
constexpr std::uint32_t Bit(Enum value) noexcept
{
    return std::uint32_t{1} << static_cast<unsigned>(value);
}

constexpr std::uint32_t kFade = Bit(SemanticRevealMode::Fade);
constexpr std::uint32_t kGrow = Bit(SemanticRevealMode::Grow);
constexpr std::uint32_t kSweep = Bit(SemanticRevealMode::Sweep);
constexpr std::uint32_t kCenter = Bit(SemanticRevealMode::CenterExpand);
constexpr std::uint32_t kTogether = Bit(RevealTiming::Together);
constexpr std::uint32_t kSequential = Bit(RevealTiming::Sequential);

ChartAnimationCapabilities Make(CapabilityContext context,
    std::uint32_t modes, std::uint32_t units, std::uint32_t timings) noexcept
{
    return {true, context, modes, units, timings};
}

bool VariantMatches(ChartType chartType, CapabilityVariant variant) noexcept
{
    switch (chartType)
    {
    case ChartType::Polar:
        return variant == CapabilityVariant::Default ||
            variant == CapabilityVariant::PolarPie ||
            variant == CapabilityVariant::PolarRose;
    case ChartType::Heatmap:
        return variant == CapabilityVariant::Default ||
            variant == CapabilityVariant::HeatmapCell ||
            variant == CapabilityVariant::HeatmapRow ||
            variant == CapabilityVariant::HeatmapColumn;
    case ChartType::NormalDistribution:
        return variant == CapabilityVariant::Default ||
            variant == CapabilityVariant::DistributionNormal ||
            variant == CapabilityVariant::DistributionKde ||
            variant == CapabilityVariant::DistributionOverlay;
    default:
        return variant == CapabilityVariant::Default;
    }
}
}

bool ChartAnimationCapabilities::Supports(SemanticRevealMode mode) const noexcept
{
    return valid && (mode == SemanticRevealMode::None ||
        (modeMask & Bit(mode)) != 0);
}

bool ChartAnimationCapabilities::Supports(RevealUnit unit) const noexcept
{
    return valid && (unitMask & Bit(unit)) != 0;
}

bool ChartAnimationCapabilities::Supports(RevealTiming timing) const noexcept
{
    return valid && (timingMask & Bit(timing)) != 0;
}

ChartAnimationCapabilities GetAnimationCapabilities(
    CapabilityContext context) noexcept
{
    if (!VariantMatches(context.chartType, context.variant)) return {};
    switch (context.chartType)
    {
    case ChartType::Bar:
        return Make(context, kFade | kGrow | kSweep,
            Bit(RevealUnit::Whole) | Bit(RevealUnit::Series) |
                Bit(RevealUnit::Bar),
            kTogether | kSequential);
    case ChartType::Line:
    case ChartType::Area:
    case ChartType::StackedArea:
        return Make(context, kFade | kGrow | kSweep | kCenter,
            Bit(RevealUnit::Whole) | Bit(RevealUnit::Curve) |
                Bit(RevealUnit::Point),
            kTogether | kSequential);
    case ChartType::Scatter:
        return Make(context, kFade | kGrow | kSweep,
            Bit(RevealUnit::Whole) | Bit(RevealUnit::Point),
            kTogether | kSequential);
    case ChartType::Polar:
        return Make(context, kFade | kGrow | kSweep | kCenter,
            Bit(RevealUnit::Whole) | Bit(RevealUnit::Series) |
                Bit(RevealUnit::Sector),
            kTogether | kSequential);
    case ChartType::BoxPlot:
        return Make(context, kFade | kGrow,
            Bit(RevealUnit::Whole) | Bit(RevealUnit::Region), kTogether);
    case ChartType::Heatmap:
    {
        RevealUnit unit = RevealUnit::Cell;
        if (context.variant == CapabilityVariant::HeatmapRow)
            unit = RevealUnit::Row;
        else if (context.variant == CapabilityVariant::HeatmapColumn)
            unit = RevealUnit::Column;
        return Make(context, kFade | kGrow | kSweep, Bit(unit),
            kTogether | kSequential);
    }
    case ChartType::NormalDistribution:
        return Make(context, kFade | kSweep | kCenter,
            Bit(RevealUnit::Whole) | Bit(RevealUnit::Curve) |
                Bit(RevealUnit::Region),
            kTogether);
    case ChartType::Violin:
    case ChartType::CorrelationMatrix:
    case ChartType::Residual:
    case ChartType::ErrorBar:
        return Make(context, kFade, Bit(RevealUnit::Whole), kTogether);
    default:
        return {};
    }
}

bool IsAnimationRequestSupported(
    const ChartAnimationCapabilities& capabilities,
    const AnimationRequest& request) noexcept
{
    if (!capabilities.valid) return false;
    if (!request.enabled || request.revealMode == SemanticRevealMode::None)
        return true;
    if (!capabilities.Supports(request.revealMode) ||
        !capabilities.Supports(request.revealUnit) ||
        !capabilities.Supports(request.timing))
        return false;

    // The Line renderer has a per-point/segment sequential Fade path. Its
    // geometric Grow/Sweep/CenterExpand helpers intentionally remain a single
    // curve-domain animation and ignore item timing.
    if ((capabilities.context.chartType == ChartType::Line ||
         capabilities.context.chartType == ChartType::Area ||
         capabilities.context.chartType == ChartType::StackedArea) &&
        request.timing == RevealTiming::Sequential &&
        request.revealMode != SemanticRevealMode::Fade)
        return false;
    return true;
}

float NormalizeAnimationProgress(float progress) noexcept
{
    return std::clamp(std::isfinite(progress) ? progress : 0.0f, 0.0f, 1.0f);
}

SemanticRevealMode ToSemanticRevealMode(AnimationStyle style) noexcept
{
    switch (style)
    {
    case AnimationStyle::Fade: return SemanticRevealMode::Fade;
    case AnimationStyle::Grow: return SemanticRevealMode::Grow;
    case AnimationStyle::Sweep: return SemanticRevealMode::Sweep;
    case AnimationStyle::CenterExpand: return SemanticRevealMode::CenterExpand;
    default: return SemanticRevealMode::None;
    }
}

RevealTiming ToRevealTiming(RevealMode mode) noexcept
{
    return mode == RevealMode::Sequential
        ? RevealTiming::Sequential : RevealTiming::Together;
}

AnimationRequest BuildAnimationRequest(
    const RuntimeSettings& settings, RevealUnit unit) noexcept
{
    const AnimationContext context = BuildAnimationContext(settings);
    const RenderState renderState = BuildRenderState(settings);
    return {
        settings.enabled && context.style != AnimationStyle::None,
        NormalizeAnimationProgress(renderState.progress),
        ToSemanticRevealMode(context.style),
        unit,
        ToRevealTiming(context.revealMode)};
}

}
