#pragma once

#include "MathematicalAnimation.h"

#include <cstdint>
#include <span>
#include <string_view>

namespace Mathematics
{
struct MathematicalRenderStyle
{
    std::uint32_t color = 0x00ffffff;
    std::uint32_t highlightColor = 0x0000c8ff;
    double globalOpacity = 1.0;
};

// Renderer-neutral authority for fitting one mathematical group into a
// Preview or Formal viewport.  The layout remains in mathematical local
// coordinates; backends only map those coordinates through this transform.
struct MathematicalViewportTransform
{
    bool valid = false;
    MathRectD source;
    MathRectD viewport;
    double scale = 1.0;
    double offsetX = 0.0;
    double offsetY = 0.0;

    [[nodiscard]] double MapX(double value) const noexcept;
    [[nodiscard]] double MapY(double value) const noexcept;
    [[nodiscard]] MathRectD MapRect(MathRectD value) const noexcept;
};

[[nodiscard]] MathematicalViewportTransform
CalculateMathematicalViewportTransform(MathRectD source, MathRectD viewport,
    double paddingFraction = 0.09) noexcept;

class IMathematicalAnimationRenderBackend
{
public:
    virtual ~IMathematicalAnimationRenderBackend() = default;
    virtual void DrawMathematicalText(std::wstring_view text,
        MathRectD bounds, double baseline, std::uint32_t color,
        double opacity, double scale) = 0;
    virtual void DrawMathematicalPath(
        std::span<const std::pair<double, double>> path,
        std::uint32_t color, double opacity, double revealFraction) = 0;
    virtual void DrawMathematicalImage(std::wstring_view resourcePath,
        std::span<const std::pair<double, double>, 4> quad,
        double opacity) = 0;
};

// Single renderer-neutral consumer for Preview and Formal adapters. All
// semantic time/layout decisions have already happened in the evaluated
// geometry; adapters only submit text, vector and affine-image primitives.
[[nodiscard]] bool RenderEvaluatedMathematicalGeometry(
    const EvaluatedMathematicalGeometry& geometry,
    IMathematicalAnimationRenderBackend& backend,
    const MathematicalRenderStyle& style = {}) noexcept;
}
