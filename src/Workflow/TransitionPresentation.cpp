#include "Workflow/TransitionPresentation.h"

#include <algorithm>
#include <array>
#include <cmath>

namespace Workflow
{
namespace
{
VisualTransitionStrategy SelectAutomatic(
    const UniversalVisualTransitionPlan& plan) noexcept
{
    if (plan.bridge.IsValid())
    {
        switch (plan.bridge.kind)
        {
        case RepresentationBridgeKind::Extrude:
            if (plan.Supports(VisualTransitionStrategy::Expand))
                return VisualTransitionStrategy::Expand;
            break;
        case RepresentationBridgeKind::Absorb:
            if (plan.Supports(VisualTransitionStrategy::Collapse))
                return VisualTransitionStrategy::Collapse;
            break;
        case RepresentationBridgeKind::Fuse:
            if (plan.Supports(VisualTransitionStrategy::RegionMorph))
                return VisualTransitionStrategy::RegionMorph;
            break;
        case RepresentationBridgeKind::None:
            break;
        }
    }
    const bool sourceRegion = HasRepresentation(plan.source.representations,
        VisualRepresentation::Regions2D);
    const bool targetRegion = HasRepresentation(plan.target.representations,
        VisualRepresentation::Regions2D);
    const bool sourceCurve = HasRepresentation(plan.source.representations,
        VisualRepresentation::Curves1D);
    const bool targetCurve = HasRepresentation(plan.target.representations,
        VisualRepresentation::Curves1D);
    const bool sourceChain = HasTopology(plan.source.topology,
        VisualTopology::ChainConnected);
    const bool targetChain = HasTopology(plan.target.topology,
        VisualTopology::ChainConnected);
    if (sourceRegion && targetRegion &&
        plan.Supports(VisualTransitionStrategy::RegionMorph))
        return VisualTransitionStrategy::RegionMorph;
    if (!sourceChain && targetChain &&
        plan.Supports(VisualTransitionStrategy::Connect))
        return VisualTransitionStrategy::Connect;
    if (sourceChain && !targetChain &&
        plan.Supports(VisualTransitionStrategy::Disconnect))
        return VisualTransitionStrategy::Disconnect;
    if (sourceCurve && targetCurve &&
        plan.Supports(VisualTransitionStrategy::CurveMorph))
        return VisualTransitionStrategy::CurveMorph;
    if (sourceRegion && !targetRegion &&
        plan.Supports(VisualTransitionStrategy::Collapse))
        return VisualTransitionStrategy::Collapse;
    if (!sourceRegion && targetRegion &&
        plan.Supports(VisualTransitionStrategy::Expand))
        return VisualTransitionStrategy::Expand;
    for (const auto strategy : {VisualTransitionStrategy::PositionMorph,
             VisualTransitionStrategy::DirectReassemble,
             VisualTransitionStrategy::Crossfade})
        if (plan.Supports(strategy)) return strategy;
    return VisualTransitionStrategy::Crossfade;
}
}

std::vector<TransitionMode> BuildCompatibleTransitionModes(
    const UniversalVisualTransitionPlan& plan)
{
    if (!plan.IsValid()) return {};
    const bool sourceFunction = plan.source.kind == VisualEndpointKind::Function;
    const bool targetFunction = plan.target.kind == VisualEndpointKind::Function;
    if (sourceFunction && targetFunction)
        return {TransitionMode::FunctionTransition,
            TransitionMode::TangentMotion, TransitionMode::Synchronized,
            TransitionMode::IntegralAnimation};
    if (sourceFunction != targetFunction)
        return {TransitionMode::FunctionChartTransition};
    return {TransitionMode::ChartTransition};
}

TransitionMode ResolveContextualTransitionMode(
    const UniversalVisualTransitionPlan& plan,
    TransitionMode requested) noexcept
{
    const auto compatible = BuildCompatibleTransitionModes(plan);
    if (std::find(compatible.begin(), compatible.end(), requested) !=
        compatible.end()) return requested;
    if (compatible.empty()) return requested;
    return compatible.front();
}

std::optional<VisualTransitionStrategy> StrategyForSelection(
    TransitionStrategySelection selection) noexcept
{
    switch (selection)
    {
    case TransitionStrategySelection::Automatic: return std::nullopt;
    case TransitionStrategySelection::PositionMorph:
        return VisualTransitionStrategy::PositionMorph;
    case TransitionStrategySelection::CurveMorph:
        return VisualTransitionStrategy::CurveMorph;
    case TransitionStrategySelection::RegionMorph:
        return VisualTransitionStrategy::RegionMorph;
    case TransitionStrategySelection::Collapse:
        return VisualTransitionStrategy::Collapse;
    case TransitionStrategySelection::Expand:
        return VisualTransitionStrategy::Expand;
    case TransitionStrategySelection::Connect:
        return VisualTransitionStrategy::Connect;
    case TransitionStrategySelection::Disconnect:
        return VisualTransitionStrategy::Disconnect;
    case TransitionStrategySelection::DirectReassemble:
        return VisualTransitionStrategy::DirectReassemble;
    case TransitionStrategySelection::Crossfade:
        return VisualTransitionStrategy::Crossfade;
    }
    return std::nullopt;
}

TransitionStrategySelection SelectionForStrategy(
    VisualTransitionStrategy strategy) noexcept
{
    switch (strategy)
    {
    case VisualTransitionStrategy::PositionMorph:
        return TransitionStrategySelection::PositionMorph;
    case VisualTransitionStrategy::CurveMorph:
        return TransitionStrategySelection::CurveMorph;
    case VisualTransitionStrategy::RegionMorph:
        return TransitionStrategySelection::RegionMorph;
    case VisualTransitionStrategy::Collapse:
        return TransitionStrategySelection::Collapse;
    case VisualTransitionStrategy::Expand:
        return TransitionStrategySelection::Expand;
    case VisualTransitionStrategy::Connect:
        return TransitionStrategySelection::Connect;
    case VisualTransitionStrategy::Disconnect:
        return TransitionStrategySelection::Disconnect;
    case VisualTransitionStrategy::DirectReassemble:
        return TransitionStrategySelection::DirectReassemble;
    case VisualTransitionStrategy::Crossfade:
        return TransitionStrategySelection::Crossfade;
    }
    return TransitionStrategySelection::Automatic;
}

std::vector<TransitionStrategySelection> BuildCompatibleStrategySelections(
    const UniversalVisualTransitionPlan& plan)
{
    std::vector<TransitionStrategySelection> result{
        TransitionStrategySelection::Automatic};
    if (!plan.IsValid()) return result;
    result.reserve(plan.strategies.size() + 1);
    for (const auto strategy : plan.strategies)
        result.push_back(SelectionForStrategy(strategy));
    return result;
}

std::optional<VisualTransitionStrategy> ResolveTransitionStrategy(
    const UniversalVisualTransitionPlan& plan,
    TransitionStrategySelection selection) noexcept
{
    if (!plan.IsValid()) return std::nullopt;
    if (selection == TransitionStrategySelection::Automatic)
        return SelectAutomatic(plan);
    const auto strategy = StrategyForSelection(selection);
    return strategy && plan.Supports(*strategy) ? strategy : std::nullopt;
}

std::size_t ResolveLiquidSampleBudget(LiquidQuality quality,
    std::size_t elementCount) noexcept
{
    switch (quality)
    {
    case LiquidQuality::Low: return 16;
    case LiquidQuality::Medium: return 32;
    case LiquidQuality::High: return 64;
    case LiquidQuality::Automatic:
        return elementCount <= 8 ? 48 : (elementCount <= 24 ? 32 : 16);
    }
    return 32;
}

bool SupportsLiquidAppearance(VisualTransitionStrategy strategy) noexcept
{
    return strategy == VisualTransitionStrategy::RegionMorph ||
        strategy == VisualTransitionStrategy::Collapse ||
        strategy == VisualTransitionStrategy::Expand ||
        strategy == VisualTransitionStrategy::DirectReassemble;
}

bool UseHorizontalTransitionEditorLayout(int contentWidth, int dpi) noexcept
{
    if (contentWidth <= 0 || dpi <= 0) return false;
    const long long threshold = (620ll * dpi + 95ll) / 96ll;
    return contentWidth >= threshold;
}

TransitionPreviewViewport CalculateTransitionPreviewViewport(
    int x, int contentTop, int width, int desiredHeight,
    int clientWidth, int clientHeight, int inset) noexcept
{
    TransitionPreviewViewport result;
    if (clientWidth <= 0 || clientHeight <= 0 || width <= 0 ||
        desiredHeight <= 0)
        return result;
    const int safeInset = (std::max)(inset, 0);
    const int left = (std::clamp)(x, safeInset,
        (std::max)(safeInset, clientWidth - safeInset));
    const int right = (std::clamp)(x + width, left,
        (std::max)(left, clientWidth - safeInset));
    const int top = (std::clamp)(contentTop, safeInset,
        (std::max)(safeInset, clientHeight - safeInset));
    const int bottom = (std::min)(clientHeight - safeInset,
        top + desiredHeight);
    result = {left, top, right - left, bottom - top};
    return result;
}
}
