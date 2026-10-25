#include "Workflow/GeneratedVisualSurfaceRenderer.h"

#include "MathematicalAnimationRenderer.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <utility>
#include <vector>

namespace Workflow {
namespace {

Rendering::Rgba8 Unpack(std::uint32_t color) noexcept {
    return {static_cast<std::uint8_t>((color >> 16u) & 0xffu),
        static_cast<std::uint8_t>((color >> 8u) & 0xffu),
        static_cast<std::uint8_t>(color & 0xffu), 255};
}

bool ValidViewport(const Rendering::RgbaSurface& target,
    Rendering::IntRect viewport) noexcept {
    return !viewport.Empty() && viewport.left >= 0 && viewport.top >= 0 &&
        viewport.right <= target.Width() && viewport.bottom <= target.Height();
}

std::pair<double, double> MapNormalized(TransitionPoint2D point,
    Rendering::IntRect viewport) noexcept {
    return {viewport.left + point.x * (viewport.right - viewport.left),
        viewport.top + point.y * (viewport.bottom - viewport.top)};
}

class MathematicalSurfaceBackend final
    : public Mathematics::IMathematicalAnimationRenderBackend {
public:
    MathematicalSurfaceBackend(Rendering::RgbaSurface& target,
        Rendering::IntRect viewport, Mathematics::MathRectD source,
        std::uint32_t normalColor, std::uint32_t highlightColor,
        IGeneratedSurfaceResourceAdapter* resources)
        : target_(target), normalColor_(normalColor),
          highlightColor_(highlightColor), resources_(resources) {
        transform_ = Mathematics::CalculateMathematicalViewportTransform(source,
            {static_cast<double>(viewport.left), static_cast<double>(viewport.top),
             static_cast<double>(viewport.right), static_cast<double>(viewport.bottom)});
    }

    void DrawMathematicalText(std::wstring_view text, Mathematics::MathRectD bounds,
        double, std::uint32_t color, double opacity, double scale) override {
        if (!resources_ || !resources_->DrawText(target_, text,
            transform_.MapRect(bounds), color, opacity, scale))
            unsupportedText_ = true;
        else ++rendered_;
    }

    void DrawMathematicalPath(
        std::span<const std::pair<double, double>> path,
        std::uint32_t color, double opacity, double revealFraction) override {
        if (!transform_.valid || path.size() < 2) return;
        const auto count = std::clamp<std::size_t>(
            static_cast<std::size_t>(std::ceil(path.size() *
                std::clamp(revealFraction, 0.0, 1.0))), 2, path.size());
        std::vector<std::pair<double, double>> mapped;
        mapped.reserve(count);
        for (std::size_t index = 0; index < count; ++index)
            mapped.emplace_back(transform_.MapX(path[index].first),
                transform_.MapY(path[index].second));
        target_.StrokePath(mapped, Unpack(color), opacity);
        ++rendered_;
    }

    void DrawMathematicalImage(std::wstring_view path,
        std::span<const std::pair<double, double>, 4> quad, double opacity) override {
        std::array<std::pair<double, double>, 4> mapped{};
        for (std::size_t index = 0; index < mapped.size(); ++index)
            mapped[index] = {transform_.MapX(quad[index].first),
                transform_.MapY(quad[index].second)};
        if (!resources_ || !resources_->DrawImage(target_, path, mapped, opacity))
            unsupportedImage_ = true;
        else ++rendered_;
    }

    [[nodiscard]] GeneratedSurfaceRenderResult Result(bool semanticSuccess) const noexcept {
        if (!semanticSuccess || !transform_.valid)
            return {GeneratedSurfaceRenderStatus::InvalidFrame, rendered_};
        if (unsupportedText_)
            return {GeneratedSurfaceRenderStatus::UnsupportedText, rendered_};
        if (unsupportedImage_)
            return {GeneratedSurfaceRenderStatus::UnsupportedImage, rendered_};
        return {GeneratedSurfaceRenderStatus::Rendered, rendered_};
    }

    std::uint32_t normalColor_{};
    std::uint32_t highlightColor_{};

private:
    Rendering::RgbaSurface& target_;
    Mathematics::MathematicalViewportTransform transform_{};
    std::size_t rendered_{};
    bool unsupportedText_{};
    bool unsupportedImage_{};
    IGeneratedSurfaceResourceAdapter* resources_{};
};

} // namespace

GeneratedSurfaceRenderResult RenderGeneratedTransitionFrame(
    const CrossVisualTransitionFrame& frame, Rendering::RgbaSurface& target,
    Rendering::IntRect viewport) noexcept {
    if (!frame.valid || !ValidViewport(target, viewport))
        return {GeneratedSurfaceRenderStatus::InvalidFrame, 0};
    std::size_t rendered = 0;
    for (const auto& element : frame.elements) {
        if (element.points.size() < 2 || !std::isfinite(element.opacity)) continue;
        std::vector<std::pair<double, double>> mapped;
        mapped.reserve(element.points.size());
        for (const auto point : element.points) {
            if (!std::isfinite(point.x) || !std::isfinite(point.y))
                return {GeneratedSurfaceRenderStatus::InvalidFrame, rendered};
            mapped.push_back(MapNormalized(point, viewport));
        }
        if (element.closed && mapped.size() >= 3)
            target.FillPolygon(mapped, Unpack(element.color), element.opacity);
        else
            target.StrokePath(mapped, Unpack(element.color), element.opacity,
                element.closed);
        ++rendered;
    }
    return {GeneratedSurfaceRenderStatus::Rendered, rendered};
}

GeneratedSurfaceRenderResult RenderGeneratedMathematicalFrame(
    const Mathematics::EvaluatedMathematicalGeometry& geometry,
    Rendering::RgbaSurface& target, Rendering::IntRect viewport,
    std::uint32_t color, std::uint32_t highlightColor,
    IGeneratedSurfaceResourceAdapter* resources) noexcept {
    if (!geometry.valid || !ValidViewport(target, viewport))
        return {GeneratedSurfaceRenderStatus::InvalidFrame, 0};
    MathematicalSurfaceBackend backend(target, viewport, geometry.bounds,
        color, highlightColor, resources);
    const Mathematics::MathematicalRenderStyle style{
        color, highlightColor, 1.0};
    const bool rendered = Mathematics::RenderEvaluatedMathematicalGeometry(
        geometry, backend, style);
    return backend.Result(rendered);
}

} // namespace Workflow
