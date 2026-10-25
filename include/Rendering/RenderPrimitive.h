#pragma once

#include <cstddef>

// Host-neutral colored geometry submitted by ChartRenderer. Textured images
// use IImageRenderBackend, so the core drawing contract does not expose an
// AviUtl2 texture handle or SDK vertex type.
enum class RenderPrimitiveType
{
    TriangleList,
    QuadList
};

struct RenderColorVertex
{
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    float r = 0.0f;
    float g = 0.0f;
    float b = 0.0f;
    float a = 0.0f;
};

[[nodiscard]] constexpr bool IsValidRenderPrimitiveCount(
    RenderPrimitiveType type, std::size_t count) noexcept
{
    return count > 0 && (type == RenderPrimitiveType::TriangleList
        ? count % 3 == 0 : count % 4 == 0);
}
