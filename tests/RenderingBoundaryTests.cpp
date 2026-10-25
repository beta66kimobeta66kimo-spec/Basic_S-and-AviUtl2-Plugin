#include "ChartRenderer.h"
#include "Rendering/IRenderBackend.h"

#include <cassert>
#include <cmath>
#include <vector>

namespace
{
bool Near(float left, float right)
{
    return std::fabs(left - right) < 1.0e-6f;
}

class RecordingBackend final : public IRenderBackend
{
public:
    void DrawColoredPrimitives(RenderPrimitiveType submittedType,
        const RenderColorVertex* submittedVertices,
        std::size_t submittedCount) override
    {
        type = submittedType;
        vertices.assign(submittedVertices,
            submittedVertices + submittedCount);
    }

    RenderPrimitiveType type = RenderPrimitiveType::TriangleList;
    std::vector<RenderColorVertex> vertices;
};
}

int main()
{
    static_assert(sizeof(RenderColorVertex) == sizeof(float) * 7);
    static_assert(IsValidRenderPrimitiveCount(
        RenderPrimitiveType::TriangleList, 3));
    static_assert(IsValidRenderPrimitiveCount(
        RenderPrimitiveType::QuadList, 4));
    static_assert(!IsValidRenderPrimitiveCount(
        RenderPrimitiveType::QuadList, 3));

    RecordingBackend backend;
    ChartRenderer renderer(&backend);
    Animation::RenderState state{};
    state.alpha = 0.5f;
    renderer.SetRenderState(state);

    renderer.DrawRectangle(1.0f, 2.0f, 11.0f, 12.0f,
        {0.25f, 0.5f, 0.75f, 0.8f});
    assert(backend.type == RenderPrimitiveType::QuadList);
    assert(backend.vertices.size() == 4);
    assert(Near(backend.vertices.front().x, 1.0f));
    assert(Near(backend.vertices.front().y, 2.0f));
    assert(Near(backend.vertices.front().a, 0.4f));
    assert(Near(backend.vertices[2].x, 11.0f));
    assert(Near(backend.vertices[2].y, 12.0f));

    renderer.DrawTriangle(0.0f, 1.0f, 2.0f, 3.0f, 4.0f, 5.0f,
        {1.0f, 0.0f, 0.0f, 1.0f});
    assert(backend.type == RenderPrimitiveType::TriangleList);
    assert(backend.vertices.size() == 3);
    assert(Near(backend.vertices[2].x, 4.0f));
    assert(Near(backend.vertices[2].y, 5.0f));
    assert(Near(backend.vertices[2].a, 0.5f));
}
