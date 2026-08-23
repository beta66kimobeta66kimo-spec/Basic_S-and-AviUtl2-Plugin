#pragma once

#include <cstdint>
#include <windows.h>

#include "filter2.h"
#include "Color.h"
#include "Animation/AnimationTypes.h"
#include "ICanvas.h"
#include "Rendering/IRenderBackend.h"
class ITextRenderBackend;
class IImageRenderBackend;
struct ImageResource;
struct ImagePlacement;
class ChartRenderer
{
public:
    explicit ChartRenderer(IRenderBackend* backend);

    void SetRenderState(const Animation::RenderState& state);
    const Animation::RenderState& GetRenderState() const;
    [[nodiscard]] ITextRenderBackend* GetTextRenderBackend() const;
    bool DrawImage(const ImageResource& resource,
        const ImagePlacement& placement, double opacity);

    void DrawRectangle(
        float left,
        float top,
        float right,
        float bottom,
        Color color
    );

    void DrawLine(
        float x1,
        float y1,
        float x2,
        float y2,
        float thickness,
        Color color
    );
    void DrawTriangle(float x0, float y0, float x1, float y1, float x2, float y2, Color color);

private:
    IRenderBackend* backend;
    Animation::RenderState renderState;
};
