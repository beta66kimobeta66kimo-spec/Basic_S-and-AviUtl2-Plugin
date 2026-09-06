#pragma once

#include "CompositeSnapshot.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace CompositeFormal
{
struct CanvasTransform
{
    double scale = 0.0;
    double left = 0.0;
    double top = 0.0;
    double width = 0.0;
    double height = 0.0;

    [[nodiscard]] bool IsValid() const noexcept
    {
        return std::isfinite(scale) && scale > 0.0 &&
            std::isfinite(left) && std::isfinite(top) &&
            std::isfinite(width) && width > 0.0 &&
            std::isfinite(height) && height > 0.0;
    }
};

struct ElementViewport
{
    std::size_t elementIndex = 0;
    std::uint64_t stableId = 0;
    std::int32_t zOrder = 0;
    int logicalWidth = 0;
    int logicalHeight = 0;
    double outputX = 0.0;
    double outputY = 0.0;
    double outputWidth = 0.0;
    double outputHeight = 0.0;
};

struct PixelClipRect
{
    long left = 0;
    long top = 0;
    long right = 0;
    long bottom = 0;

    [[nodiscard]] bool IsValid() const noexcept
    {
        return right > left && bottom > top;
    }
};

[[nodiscard]] inline PixelClipRect CalculateClipRect(
    const ElementViewport& viewport, int outputWidth, int outputHeight) noexcept
{
    PixelClipRect result;
    if (outputWidth <= 0 || outputHeight <= 0) return result;
    result.left = (std::max)(0L,
        static_cast<long>(std::floor(viewport.outputX)));
    result.top = (std::max)(0L,
        static_cast<long>(std::floor(viewport.outputY)));
    result.right = (std::min)(static_cast<long>(outputWidth),
        static_cast<long>(std::ceil(viewport.outputX + viewport.outputWidth)));
    result.bottom = (std::min)(static_cast<long>(outputHeight),
        static_cast<long>(std::ceil(viewport.outputY + viewport.outputHeight)));
    return result;
}

struct RenderPlan
{
    bool valid = false;
    CanvasTransform canvas{};
    std::vector<ElementViewport> elements;
};

[[nodiscard]] inline ElementViewport CalculateElementViewport(
    const CanvasTransform& canvas, std::size_t elementIndex,
    std::uint64_t stableId, std::int32_t zOrder, double x, double y,
    double width, double height) noexcept
{
    ElementViewport viewport;
    viewport.elementIndex = elementIndex;
    viewport.stableId = stableId;
    viewport.zOrder = zOrder;
    viewport.logicalWidth = (std::max)(1,
        static_cast<int>(std::lround(width)));
    viewport.logicalHeight = (std::max)(1,
        static_cast<int>(std::lround(height)));
    viewport.outputX = canvas.left + x * canvas.scale;
    viewport.outputY = canvas.top + y * canvas.scale;
    viewport.outputWidth = width * canvas.scale;
    viewport.outputHeight = height * canvas.scale;
    return viewport;
}

[[nodiscard]] inline ElementViewport CalculateElementViewport(
    const CanvasTransform& canvas, std::size_t elementIndex,
    const CompositeTransport::Element& element) noexcept
{
    return CalculateElementViewport(canvas, elementIndex, element.stableId,
        element.zOrder, element.x, element.y, element.width, element.height);
}

[[nodiscard]] inline CanvasTransform CalculateCanvasTransform(
    int canvasWidth, int canvasHeight, int outputWidth, int outputHeight) noexcept
{
    CanvasTransform result;
    if (canvasWidth <= 0 || canvasHeight <= 0 ||
        outputWidth <= 0 || outputHeight <= 0)
        return result;
    result.scale = (std::min)(
        static_cast<double>(outputWidth) / canvasWidth,
        static_cast<double>(outputHeight) / canvasHeight);
    result.width = canvasWidth * result.scale;
    result.height = canvasHeight * result.scale;
    result.left = (outputWidth - result.width) * 0.5;
    result.top = (outputHeight - result.height) * 0.5;
    return result;
}

[[nodiscard]] inline RenderPlan BuildRenderPlan(
    const CompositeTransport::Snapshot& snapshot,
    int outputWidth, int outputHeight)
{
    RenderPlan result;
    if (CompositeTransport::Validate(snapshot) !=
        CompositeTransport::ValidationError::None)
        return result;
    result.canvas = CalculateCanvasTransform(snapshot.canvasWidth,
        snapshot.canvasHeight, outputWidth, outputHeight);
    if (!result.canvas.IsValid()) return result;
    result.elements.reserve(snapshot.elementCount);
    for (std::size_t index = 0; index < snapshot.elementCount; ++index)
    {
        const auto& element = snapshot.elements[index];
        if (element.visible == 0) continue;
        result.elements.push_back(CalculateElementViewport(
            result.canvas, index, element));
    }
    std::stable_sort(result.elements.begin(), result.elements.end(),
        [](const ElementViewport& left, const ElementViewport& right)
        {
            if (left.zOrder != right.zOrder)
                return left.zOrder < right.zOrder;
            return left.elementIndex < right.elementIndex;
        });
    result.valid = true;
    return result;
}
}
