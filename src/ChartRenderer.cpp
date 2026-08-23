#include <windows.h>
#include <array>
#include <cmath>
#include "filter2.h"
#include "ChartRenderer.h"
#include "TextRenderer.h"
#include "ImageRenderer.h"
#include "DebugLog.h"
ChartRenderer::ChartRenderer(IRenderBackend* backend)
    : backend(backend)
{
}

void ChartRenderer::SetRenderState(const Animation::RenderState& state)
{
    renderState = state;
}

const Animation::RenderState& ChartRenderer::GetRenderState() const
{
    return renderState;
}


void ChartRenderer::DrawRectangle(
    float left,
    float top,
    float right,
    float bottom,
    Color color
)
{
    
    
    Color finalColor = color;
    finalColor.a *= renderState.alpha;

    std::array<VERTEX_COLOR, 4> vertex =
    {{
        { left,  top,    0.0f, finalColor.r, finalColor.g, finalColor.b, finalColor.a },
        { right, top,    0.0f, finalColor.r, finalColor.g, finalColor.b, finalColor.a },
        { right, bottom, 0.0f, finalColor.r, finalColor.g, finalColor.b, finalColor.a },
        { left,  bottom, 0.0f, finalColor.r, finalColor.g, finalColor.b, finalColor.a },
    }};

    backend->DrawPolygon(
    VERTEX_TYPE::QUAD_COLOR,
    vertex.data(),
    static_cast<int>(vertex.size()),
    nullptr
);
}
void ChartRenderer::DrawLine(
    
    float x1,
    float y1,
    float x2,
    float y2,
    float thickness,
    Color color
)
{
    Color finalColor = color;
    finalColor.a *= renderState.alpha;
    
float dx = x2 - x1;
float dy = y2 - y1;

float length = std::sqrt(dx * dx + dy * dy);

if (length == 0.0f)
{
    return;
}

dx /= length;
dy /= length;
float half = thickness * 0.5f;

float ox = -dy * half;
float oy =  dx * half;
std::array<VERTEX_COLOR, 4> vertex =
{{
    {
        x1 + ox,
        y1 + oy,
        0.0f,
        finalColor.r,
        finalColor.g,
        finalColor.b,
        finalColor.a
    },

    {
        x2 + ox,
        y2 + oy,
        0.0f,
        finalColor.r,
        finalColor.g,
        finalColor.b,
        finalColor.a
    },

    {
        x2 - ox,
        y2 - oy,
        0.0f,
        finalColor.r,
        finalColor.g,
        finalColor.b,
        finalColor.a
    },

    {
        x1 - ox,
        y1 - oy,
        0.0f,
        finalColor.r,
        finalColor.g,
        finalColor.b,
        finalColor.a
    },
}};
backend->DrawPolygon(
    VERTEX_TYPE::QUAD_COLOR,
    vertex.data(),
    static_cast<int>(vertex.size()),
    nullptr
);
}

ITextRenderBackend* ChartRenderer::GetTextRenderBackend() const
{
    return dynamic_cast<ITextRenderBackend*>(backend);
}

bool ChartRenderer::DrawImage(const ImageResource& resource,
    const ImagePlacement& placement, double opacity)
{
    auto* imageBackend = dynamic_cast<IImageRenderBackend*>(backend);
    if (!imageBackend) return false;
    return imageBackend->DrawImageResource(resource, placement,
        ComposeBackgroundImageAlpha(opacity, renderState.alpha));
}

void ChartRenderer::DrawTriangle(float x0, float y0, float x1, float y1, float x2, float y2, Color color)
{
    color.a *= renderState.alpha;
    const std::array<VERTEX_COLOR, 3> vertices = {{{ x0, y0, 0.0f, color.r, color.g, color.b, color.a }, { x1, y1, 0.0f, color.r, color.g, color.b, color.a }, { x2, y2, 0.0f, color.r, color.g, color.b, color.a }}};
    backend->DrawPolygon(VERTEX_TYPE::TRIANGLE_COLOR, vertices.data(), static_cast<int>(vertices.size()), nullptr);
}
