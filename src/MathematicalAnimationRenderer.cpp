#include "MathematicalAnimationRenderer.h"

#include <algorithm>
#include <cmath>

namespace Mathematics
{
double MathematicalViewportTransform::MapX(double value) const noexcept
{
    return offsetX + value * scale;
}

double MathematicalViewportTransform::MapY(double value) const noexcept
{
    return offsetY + value * scale;
}

MathRectD MathematicalViewportTransform::MapRect(MathRectD value) const noexcept
{
    return {MapX(value.left), MapY(value.top),
        MapX(value.right), MapY(value.bottom)};
}

MathematicalViewportTransform CalculateMathematicalViewportTransform(
    MathRectD source, MathRectD viewport, double paddingFraction) noexcept
{
    MathematicalViewportTransform result;
    result.source = source;
    result.viewport = viewport;
    const auto finiteRect = [](const MathRectD& value)
    {
        return std::isfinite(value.left) && std::isfinite(value.top) &&
            std::isfinite(value.right) && std::isfinite(value.bottom) &&
            value.Width() > 0.0 && value.Height() > 0.0;
    };
    if (!finiteRect(source) || !finiteRect(viewport) ||
        !std::isfinite(paddingFraction) || paddingFraction < 0.0 ||
        paddingFraction >= 0.5)
        return result;

    const double insetX = viewport.Width() * paddingFraction;
    const double insetY = viewport.Height() * paddingFraction;
    const double availableWidth = viewport.Width() - insetX * 2.0;
    const double availableHeight = viewport.Height() - insetY * 2.0;
    result.scale = (std::min)(availableWidth / source.Width(),
        availableHeight / source.Height());
    if (!std::isfinite(result.scale) || result.scale <= 0.0) return {};
    result.offsetX = (viewport.left + viewport.right) * 0.5 -
        (source.left + source.right) * 0.5 * result.scale;
    result.offsetY = (viewport.top + viewport.bottom) * 0.5 -
        (source.top + source.bottom) * 0.5 * result.scale;
    result.valid = std::isfinite(result.offsetX) &&
        std::isfinite(result.offsetY);
    return result;
}

bool RenderEvaluatedMathematicalGeometry(
    const EvaluatedMathematicalGeometry& geometry,
    IMathematicalAnimationRenderBackend& backend,
    const MathematicalRenderStyle& style) noexcept
{
    if (!geometry.valid || !std::isfinite(style.globalOpacity) ||
        style.globalOpacity < 0.0 || style.globalOpacity > 1.0)
        return false;
    for (const auto& image : geometry.images)
    {
        const double opacity = (std::clamp)(image.opacity, 0.0, 1.0) *
            style.globalOpacity;
        if (!image.resourcePath.empty() && opacity > 0.0)
            backend.DrawMathematicalImage(image.resourcePath, image.quad,
                opacity);
    }
    for (const auto& element : geometry.elements)
    {
        if (element.drawable == MathDrawableKind::Group) continue;
        const double opacity = (std::clamp)(element.opacity, 0.0, 1.0) *
            style.globalOpacity;
        if (opacity <= 0.0) continue;
        const auto color = element.highlighted ? style.highlightColor : style.color;
        if (element.drawable == MathDrawableKind::Text)
            backend.DrawMathematicalText(element.text, element.bounds,
                element.baseline, color, opacity, element.scale);
        else if (!element.path.empty())
            backend.DrawMathematicalPath(element.path, color, opacity,
                (std::clamp)(element.revealFraction, 0.0, 1.0));
    }
    return true;
}
}
