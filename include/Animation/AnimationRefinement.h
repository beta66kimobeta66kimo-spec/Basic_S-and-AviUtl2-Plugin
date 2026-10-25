#pragma once

#include "Animation/AnimationCapabilities.h"
#include "ChartType.h"

#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <vector>

namespace Rendering { class RgbaSurface; }

namespace Animation
{
enum class AnimationScope { DataGeometry, WholeVisual };

enum class MorphCompatibility
{
    Compatible,
    UnsupportedChart,
    IdentityMismatch,
    GeometryMismatch
};

struct StableMorphPoint
{
    std::string identity;
    double x = 0.0;
    double y = 0.0;
};

struct AnimationCompatibilityEntry
{
    ChartType chart = ChartType::Bar;
    ChartAnimationCapabilities capabilities{};
    bool supportsStagger = false;
    bool supportsDirectionalMask = false;
    bool supportsMorph = false;
};

[[nodiscard]] double NormalizeAngleDegrees(double angle) noexcept;

// Applies a resolution-independent half-plane reveal to opaque 0x00RRGGBB
// pixels. Hidden pixels become the supplied background; the chart renderer
// remains the sole geometry authority.
[[nodiscard]] bool ApplyDirectionalReveal(
    std::span<std::uint32_t> pixels, int width, int height,
    double progress, double angleDegrees,
    std::uint32_t hiddenBackground) noexcept;

// Alpha-preserving counterpart used by the shared Workflow/PNG frame path.
// Hidden pixels become transparent so composition remains authoritative at
// the caller's existing RGBA surface boundary.
[[nodiscard]] bool ApplyDirectionalReveal(
    Rendering::RgbaSurface& surface, double progress,
    double angleDegrees) noexcept;

// Selects between a fully static chart frame and a fully rendered chart
// frame at the directional frontier. Unlike WholeVisual masking, this keeps
// background/axes/grid/text visible while progressively exposing data marks.
[[nodiscard]] bool ComposeDirectionalDataReveal(
    std::span<const std::uint32_t> staticPixels,
    std::span<const std::uint32_t> fullPixels,
    std::span<std::uint32_t> output, int width, int height,
    double progress, double angleDegrees) noexcept;
[[nodiscard]] bool ComposeDirectionalDataReveal(
    const Rendering::RgbaSurface& staticFrame,
    const Rendering::RgbaSurface& fullFrame,
    Rendering::RgbaSurface& output, double progress,
    double angleDegrees) noexcept;

[[nodiscard]] MorphCompatibility InterpolateStableMorph(
    ChartType chart, std::span<const StableMorphPoint> source,
    std::span<const StableMorphPoint> destination, double progress,
    std::vector<StableMorphPoint>& output) noexcept;

[[nodiscard]] std::vector<AnimationCompatibilityEntry>
BuildAnimationCompatibilityMatrix();
}
