#include "Animation/AnimationUIPresentation.h"

#include <algorithm>

namespace Animation
{
namespace
{
constexpr int kHostModes[]{0, 3, 4, 5, 7};

SemanticRevealMode SemanticModeFromHost(int hostMode) noexcept
{
    switch (hostMode)
    {
    case 3: return SemanticRevealMode::Grow;
    case 4: return SemanticRevealMode::Sweep;
    case 5: return SemanticRevealMode::Fade;
    case 7: return SemanticRevealMode::CenterExpand;
    default: return SemanticRevealMode::None;
    }
}

RevealUnit PresentationUnit(CapabilityContext context,
    SemanticRevealMode mode) noexcept
{
    switch (context.chartType)
    {
    case ChartType::Bar: return RevealUnit::Bar;
    case ChartType::Line:
    case ChartType::Area:
    case ChartType::StackedArea:
        return mode == SemanticRevealMode::Fade
            ? RevealUnit::Point : RevealUnit::Curve;
    case ChartType::Scatter: return RevealUnit::Point;
    case ChartType::Polar: return RevealUnit::Sector;
    case ChartType::Heatmap:
        if (context.variant == CapabilityVariant::HeatmapRow)
            return RevealUnit::Row;
        if (context.variant == CapabilityVariant::HeatmapColumn)
            return RevealUnit::Column;
        return RevealUnit::Cell;
    case ChartType::NormalDistribution: return RevealUnit::Curve;
    default: return RevealUnit::Whole;
    }
}
}

bool AnimationUIPresentation::SupportsHostMode(int hostMode) const noexcept
{
    return std::find(hostModes.begin(), hostModes.end(), hostMode) !=
        hostModes.end();
}

AnimationUIPresentation BuildAnimationUIPresentation(
    CapabilityContext context, int storedHostMode)
{
    AnimationUIPresentation result;
    result.context = context;
    result.storedHostMode = storedHostMode;
    const ChartAnimationCapabilities capabilities =
        GetAnimationCapabilities(context);
    if (!capabilities.valid)
    {
        result.hostModes.push_back(0);
        result.displayedHostMode = 0;
        result.storedModeSupported = storedHostMode == 0;
        return result;
    }

    for (const int hostMode : kHostModes)
        if (hostMode == 0 || capabilities.Supports(
                SemanticModeFromHost(hostMode)))
            result.hostModes.push_back(hostMode);

    result.storedModeSupported = result.SupportsHostMode(storedHostMode);
    if (result.storedModeSupported)
        result.displayedHostMode = storedHostMode;
    else if (result.SupportsHostMode(5))
        result.displayedHostMode = 5; // Fade is the least geometric fallback.
    else
        result.displayedHostMode = result.hostModes.front();

    result.chartOwnsTiming = context.chartType == ChartType::Heatmap;
    const SemanticRevealMode displayedMode =
        SemanticModeFromHost(result.displayedHostMode);
    if (!result.chartOwnsTiming && displayedMode != SemanticRevealMode::None)
    {
        const AnimationRequest sequential{true, 1.0f, displayedMode,
            PresentationUnit(context, displayedMode),
            RevealTiming::Sequential};
        result.commonTimingVisible =
            IsAnimationRequestSupported(capabilities, sequential);
    }
    result.growModeVisible = context.chartType == ChartType::Bar &&
        displayedMode == SemanticRevealMode::Grow;
    return result;
}
}
