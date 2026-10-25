#pragma once

#include "Rendering/RenderPrimitive.h"

class IRenderBackend
{
public:
    virtual ~IRenderBackend() = default;

    virtual void DrawColoredPrimitives(
        RenderPrimitiveType type,
        const RenderColorVertex* vertices,
        std::size_t vertexCount) = 0;
};
