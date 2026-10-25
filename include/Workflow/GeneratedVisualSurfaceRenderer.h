#pragma once

#include "MathematicalAnimation.h"
#include "Rendering/RgbaSurface.h"
#include "Workflow/CrossVisualTransitionRuntime.h"

#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>

namespace Workflow {

class IGeneratedSurfaceResourceAdapter {
public:
    virtual ~IGeneratedSurfaceResourceAdapter() = default;
    virtual bool DrawText(Rendering::RgbaSurface& target,
        std::wstring_view text, Mathematics::MathRectD pixelBounds,
        std::uint32_t color, double opacity, double scale) = 0;
    virtual bool DrawImage(Rendering::RgbaSurface& target,
        std::wstring_view resourcePath,
        std::span<const std::pair<double, double>, 4> pixelQuad,
        double opacity) = 0;
};

enum class GeneratedSurfaceRenderStatus {
    Rendered,
    InvalidFrame,
    UnsupportedText,
    UnsupportedImage,
};

struct GeneratedSurfaceRenderResult {
    GeneratedSurfaceRenderStatus status = GeneratedSurfaceRenderStatus::InvalidFrame;
    std::size_t primitivesRendered = 0;
    [[nodiscard]] bool IsRendered() const noexcept {
        return status == GeneratedSurfaceRenderStatus::Rendered;
    }
};

// Host-independent presentation of already-evaluated Generated geometry.
// Evaluation/time ownership remains in Workflow; this layer only maps the
// immutable frame into an RGBA viewport.
[[nodiscard]] GeneratedSurfaceRenderResult RenderGeneratedTransitionFrame(
    const CrossVisualTransitionFrame& frame, Rendering::RgbaSurface& target,
    Rendering::IntRect viewport) noexcept;

[[nodiscard]] GeneratedSurfaceRenderResult RenderGeneratedMathematicalFrame(
    const Mathematics::EvaluatedMathematicalGeometry& geometry,
    Rendering::RgbaSurface& target, Rendering::IntRect viewport,
    std::uint32_t color = 0x00FFFFFFu,
    std::uint32_t highlightColor = 0x0000C8FFu,
    IGeneratedSurfaceResourceAdapter* resources = nullptr) noexcept;

} // namespace Workflow
