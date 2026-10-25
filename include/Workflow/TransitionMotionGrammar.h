#pragma once

#include "CrossVisualTransitionRuntime.h"

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace Workflow
{
enum class VisualMotionHint : std::uint16_t
{
    None = 0,
    BaselineAnchored = 1u << 0,
    Radial = 1u << 1,
    SharedCenter = 1u << 2,
    DiscreteElements = 1u << 3,
    Directional = 1u << 4,
    ContinuousFormation = 1u << 5
};

constexpr VisualMotionHint operator|(VisualMotionHint left,
    VisualMotionHint right) noexcept
{
    return static_cast<VisualMotionHint>(
        static_cast<std::uint16_t>(left) |
        static_cast<std::uint16_t>(right));
}

[[nodiscard]] constexpr bool HasMotionHint(VisualMotionHint value,
    VisualMotionHint flag) noexcept
{
    return (static_cast<std::uint16_t>(value) &
        static_cast<std::uint16_t>(flag)) != 0;
}

enum class PreferredMotionOrigin : std::uint8_t
{
    Center,
    Baseline,
    SharedCenter,
    Start
};

struct VisualMotionHints
{
    VisualMotionHint flags = VisualMotionHint::None;
    PreferredMotionOrigin preferredOrigin = PreferredMotionOrigin::Center;
    bool operator==(const VisualMotionHints&) const = default;
};

[[nodiscard]] VisualMotionHints ResolveVisualMotionHints(
    const VisualEndpointCapabilities& capabilities) noexcept;

enum class MotionPrimitive : std::uint8_t
{
    Split,
    Merge,
    Connect,
    Disconnect,
    Release,
    Collapse,
    Travel,
    Expand,
    Reassemble,
    Settle
};

enum class MotionProfile : std::uint8_t
{
    Direct,
    Balanced,
    Expressive
};

enum class MotionCurvePolicy : std::uint8_t
{
    Linear,
    Smooth,
    EaseIn,
    EaseOut,
    Settle
};

struct TransitionMotionSettings
{
    MotionProfile profile = MotionProfile::Balanced;
    double stagger = 0.15;
    double travelArc = 0.10;
    double settle = 0.08;
    bool operator==(const TransitionMotionSettings&) const = default;
};

[[nodiscard]] inline bool ValidateTransitionMotionSettings(
    const TransitionMotionSettings& settings) noexcept
{
    const int profile = static_cast<int>(settings.profile);
    return profile >= static_cast<int>(MotionProfile::Direct) &&
        profile <= static_cast<int>(MotionProfile::Expressive) &&
        std::isfinite(settings.stagger) && settings.stagger >= 0.0 &&
        settings.stagger <= 1.0 && std::isfinite(settings.travelArc) &&
        settings.travelArc >= 0.0 && settings.travelArc <= 1.0 &&
        std::isfinite(settings.settle) && settings.settle >= 0.0 &&
        settings.settle <= 1.0;
}

struct MotionPhase
{
    MotionPrimitive primitive = MotionPrimitive::Travel;
    double start = 0.0;
    double end = 1.0;
    MotionCurvePolicy curve = MotionCurvePolicy::Smooth;
    double strength = 1.0;
    bool operator==(const MotionPhase&) const = default;
};

struct MotionPlan
{
    VisualMotionHints sourceHints;
    VisualMotionHints targetHints;
    VisualTransitionStrategy strategy = VisualTransitionStrategy::Crossfade;
    TransitionMotionSettings settings;
    std::vector<MotionPhase> phases;
    RepresentationBridgePlan bridge;
    SpatialInteractionPlan spatialInteraction;
    std::size_t correspondenceCount = 0;
    bool fallbackToStandard = false;

    [[nodiscard]] bool IsValid() const noexcept;
    bool operator==(const MotionPlan&) const = default;
};

// Built when canonical transition inputs change, not once per frame.
[[nodiscard]] MotionPlan ResolveTransitionMotionPlan(
    const UniversalVisualTransitionPlan& transition,
    VisualTransitionStrategy strategy,
    const TransitionMotionSettings& settings) noexcept;

struct MotionEvaluation
{
    double progress = 0.0;
    double arcOffset = 0.0;
};

// Stateless and seek-order independent. Weight affects presentation timing
// only and never changes semantic endpoint values.
[[nodiscard]] MotionEvaluation EvaluateTransitionMotion(
    const MotionPlan& plan, double progress, std::size_t correspondenceIndex,
    double correspondenceWeight = 1.0) noexcept;
}
