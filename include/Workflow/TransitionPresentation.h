#pragma once

#include "UniversalVisualTransition.h"

#include <cstddef>
#include <cstdint>
#include <cmath>
#include <optional>
#include <vector>

namespace Workflow
{
enum class TransitionMode : std::uint8_t
{
    FunctionTransition,
    TangentMotion,
    Synchronized,
    IntegralAnimation,
    ChartTransition,
    FunctionChartTransition
};

// UI selection is deliberately distinct from VisualTransitionStrategy.
// Automatic is a policy choice, not a runtime geometry strategy.
enum class TransitionStrategySelection : std::uint8_t
{
    Automatic,
    PositionMorph,
    CurveMorph,
    RegionMorph,
    Collapse,
    Expand,
    Connect,
    Disconnect,
    DirectReassemble,
    Crossfade
};

enum class TransitionAppearanceMode : std::uint8_t
{
    Standard,
    Liquid
};

enum class LiquidQuality : std::uint8_t
{
    Automatic,
    Low,
    Medium,
    High
};

enum class SpatialColorInteractionMode : std::uint8_t
{
    None,
    Blend,
    GradientFuse
};

// Presentation-only color policy. Endpoint colors remain owned by the
// canonical VisualOutput/Style state; this immutable plan only controls how
// those already-resolved colors are presented between exact endpoints.
struct SpatialColorInteractionPlan
{
    SpatialColorInteractionMode mode =
        SpatialColorInteractionMode::Blend;
    double strength = 0.8;
    double interactionRange = 0.35;
    double propagation = 0.5;

    bool operator==(const SpatialColorInteractionPlan&) const = default;
};

struct TransitionAppearanceSettings
{
    TransitionAppearanceMode mode = TransitionAppearanceMode::Standard;
    double fluidity = 0.5;
    LiquidQuality quality = LiquidQuality::Automatic;
    double splitMergeEventProgress = 0.5;
    SpatialColorInteractionPlan colorInteraction;
};

[[nodiscard]] std::optional<VisualTransitionStrategy>
StrategyForSelection(TransitionStrategySelection selection) noexcept;
[[nodiscard]] TransitionStrategySelection SelectionForStrategy(
    VisualTransitionStrategy strategy) noexcept;
[[nodiscard]] std::vector<TransitionStrategySelection>
BuildCompatibleStrategySelections(const UniversalVisualTransitionPlan& plan);
[[nodiscard]] std::optional<VisualTransitionStrategy>
ResolveTransitionStrategy(const UniversalVisualTransitionPlan& plan,
    TransitionStrategySelection selection) noexcept;
[[nodiscard]] std::vector<TransitionMode> BuildCompatibleTransitionModes(
    const UniversalVisualTransitionPlan& plan);
[[nodiscard]] TransitionMode ResolveContextualTransitionMode(
    const UniversalVisualTransitionPlan& plan,
    TransitionMode requested) noexcept;
[[nodiscard]] inline bool ValidateTransitionAppearanceSettings(
    const TransitionAppearanceSettings& settings) noexcept
{
    return std::isfinite(settings.fluidity) && settings.fluidity >= 0.0 &&
        settings.fluidity <= 1.0 &&
        std::isfinite(settings.splitMergeEventProgress) &&
        settings.splitMergeEventProgress >= 0.0 &&
        settings.splitMergeEventProgress <= 1.0 &&
        static_cast<unsigned>(settings.colorInteraction.mode) <=
            static_cast<unsigned>(SpatialColorInteractionMode::GradientFuse) &&
        std::isfinite(settings.colorInteraction.strength) &&
        settings.colorInteraction.strength >= 0.0 &&
        settings.colorInteraction.strength <= 1.0 &&
        std::isfinite(settings.colorInteraction.interactionRange) &&
        settings.colorInteraction.interactionRange >= 0.0 &&
        settings.colorInteraction.interactionRange <= 1.0 &&
        std::isfinite(settings.colorInteraction.propagation) &&
        settings.colorInteraction.propagation >= 0.0 &&
        settings.colorInteraction.propagation <= 1.0;
}
[[nodiscard]] inline double ClampLiquidFluidity(double value) noexcept
{
    if (!std::isfinite(value)) return 0.0;
    return value < 0.0 ? 0.0 : (value > 1.0 ? 1.0 : value);
}
[[nodiscard]] std::size_t ResolveLiquidSampleBudget(LiquidQuality quality,
    std::size_t elementCount) noexcept;
[[nodiscard]] bool SupportsLiquidAppearance(
    VisualTransitionStrategy strategy) noexcept;
[[nodiscard]] bool UseHorizontalTransitionEditorLayout(
    int contentWidth, int dpi) noexcept;

struct TransitionPreviewViewport
{
    int x = 0;
    int y = 0;
    int width = 0;
    int height = 0;

    [[nodiscard]] constexpr bool IsValid() const noexcept
    {
        return width > 0 && height > 0;
    }
};

// A side-by-side Transition Preview belongs to the visible page viewport,
// not to the vertically scrolling property extent.
[[nodiscard]] TransitionPreviewViewport CalculateTransitionPreviewViewport(
    int x, int contentTop, int width, int desiredHeight,
    int clientWidth, int clientHeight, int inset) noexcept;
}
