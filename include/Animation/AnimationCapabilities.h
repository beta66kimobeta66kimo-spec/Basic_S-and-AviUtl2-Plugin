#pragma once

#include "AnimationRuntime.h"
#include "ChartType.h"

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace Animation
{
    // Semantic vocabulary only. Existing Host SELECT values continue to be
    // decoded by AnimationRuntime; these values are never persisted directly.
    enum class SemanticRevealMode : std::uint8_t
    {
        None,
        Fade,
        Grow,
        Sweep,
        CenterExpand
    };

    enum class RevealUnit : std::uint8_t
    {
        Whole,
        Series,
        Bar,
        Point,
        Sector,
        Cell,
        Row,
        Column,
        Curve,
        Region
    };

    enum class RevealTiming : std::uint8_t
    {
        Together,
        Sequential
    };

    enum class SemanticLayer : std::uint8_t
    {
        Data,
        Fit,
        Region,
        Annotation
    };

    // Element vocabulary keeps the query usable by a future composite chart
    // without introducing VisualElement in PR #42.
    enum class ElementKind : std::uint8_t
    {
        Bar,
        Point,
        Sector,
        Cell,
        Curve,
        StatisticalRegion,
        Annotation
    };

    enum class CapabilityVariant : std::uint8_t
    {
        Default,
        PolarPie,
        PolarRose,
        HeatmapCell,
        HeatmapRow,
        HeatmapColumn,
        DistributionNormal,
        DistributionKde,
        DistributionOverlay
    };

    struct CapabilityContext
    {
        ChartType chartType = ChartType::Bar;
        CapabilityVariant variant = CapabilityVariant::Default;
    };

    struct ChartAnimationCapabilities
    {
        bool valid = false;
        CapabilityContext context{};
        std::uint32_t modeMask = 0;
        std::uint32_t unitMask = 0;
        std::uint32_t timingMask = 0;

        [[nodiscard]] bool Supports(SemanticRevealMode mode) const noexcept;
        [[nodiscard]] bool Supports(RevealUnit unit) const noexcept;
        [[nodiscard]] bool Supports(RevealTiming timing) const noexcept;
    };

    struct AnimationRequest
    {
        bool enabled = false;
        float progress = 1.0f;
        SemanticRevealMode revealMode = SemanticRevealMode::None;
        RevealUnit revealUnit = RevealUnit::Whole;
        RevealTiming timing = RevealTiming::Together;
    };

    [[nodiscard]] ChartAnimationCapabilities GetAnimationCapabilities(
        CapabilityContext context) noexcept;
    [[nodiscard]] bool IsAnimationRequestSupported(
        const ChartAnimationCapabilities& capabilities,
        const AnimationRequest& request) noexcept;

    [[nodiscard]] float NormalizeAnimationProgress(float progress) noexcept;
    [[nodiscard]] SemanticRevealMode ToSemanticRevealMode(
        AnimationStyle style) noexcept;
    [[nodiscard]] RevealTiming ToRevealTiming(RevealMode mode) noexcept;
    [[nodiscard]] AnimationRequest BuildAnimationRequest(
        const RuntimeSettings& settings, RevealUnit unit) noexcept;

    // Statistical/presentation layers use the chart's already-eased
    // RenderState. Data geometry remains authoritative in each chart; these
    // helpers only synchronize overlay visibility and alpha composition.
    [[nodiscard]] inline float CalculateSemanticLayerProgress(
        const RenderState& state, SemanticLayer layer) noexcept
    {
        if (layer == SemanticLayer::Data ||
            state.style == AnimationStyle::None ||
            state.style == AnimationStyle::Fade)
            return 1.0f;
        return std::clamp(std::isfinite(state.progress) ? state.progress : 0.0f,
            0.0f, 1.0f);
    }

    [[nodiscard]] inline float ComposeSemanticLayerAlpha(float sourceAlpha,
        const RenderState& state, SemanticLayer layer) noexcept
    {
        const float base = std::clamp(
            std::isfinite(sourceAlpha) ? sourceAlpha : 0.0f, 0.0f, 1.0f);
        const float global = std::clamp(
            std::isfinite(state.alpha) ? state.alpha : 0.0f, 0.0f, 1.0f);
        return base * global * CalculateSemanticLayerProgress(state, layer);
    }
}
