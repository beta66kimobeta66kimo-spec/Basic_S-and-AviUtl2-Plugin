#include "BarChart.h"
#include "ChartRenderer.h"
#include "EditorState.h"
#include "EditorStateChartBuilder.h"
#include "Standalone/StandaloneRenderBackend.h"

#include <algorithm>
#include <cassert>
#include <cstdint>
#include <string>

int main()
{
    const auto vertex = [](float x, float y, float r, float g, float b,
        float a)
    { return RenderColorVertex{x, y, 0.0f, r, g, b, a}; };
    {
        StandaloneRenderBackend pixels(8, 8);
        pixels.Clear(0x00102030u);
        const RenderColorVertex opaque[]{vertex(1, 1, 1, 0, 0, 1),
            vertex(7, 1, 1, 0, 0, 1), vertex(1, 7, 1, 0, 0, 1)};
        pixels.DrawColoredPrimitives(RenderPrimitiveType::TriangleList,
            opaque, std::size(opaque));
        assert((pixels.Pixels()[2 * 8 + 2] & 0x00FFFFFFu) == 0x00FF0000u);
        assert(pixels.Profile().opaquePixels > 0);
        assert(pixels.Profile().triangles == 1);
        assert(pixels.Profile().testedPixels >= pixels.Profile().coveredPixels);

        const auto beforeTransparent = pixels.Pixels();
        const RenderColorVertex transparent[]{vertex(0, 0, 0, 1, 0, 0),
            vertex(8, 0, 0, 1, 0, 0), vertex(0, 8, 0, 1, 0, 0)};
        pixels.DrawColoredPrimitives(RenderPrimitiveType::TriangleList,
            transparent, std::size(transparent));
        assert(pixels.Pixels() == beforeTransparent);

        const RenderColorVertex translucent[]{vertex(0, 0, 0, 0, 1, 0.5f),
            vertex(8, 0, 0, 0, 1, 0.5f), vertex(0, 8, 0, 0, 1, 0.5f)};
        pixels.DrawColoredPrimitives(RenderPrimitiveType::TriangleList,
            translucent, std::size(translucent));
        assert(pixels.Profile().translucentPixels > 0);

        const auto beforeRejected = pixels.Pixels();
        const RenderColorVertex offscreen[]{vertex(-20, -20, 1, 1, 1, 1),
            vertex(-10, -20, 1, 1, 1, 1), vertex(-20, -10, 1, 1, 1, 1),
            vertex(2, 2, 1, 1, 1, 1), vertex(2, 2, 1, 1, 1, 1),
            vertex(2, 2, 1, 1, 1, 1)};
        pixels.DrawColoredPrimitives(RenderPrimitiveType::TriangleList,
            offscreen, std::size(offscreen));
        assert(pixels.Pixels() == beforeRejected);
        assert(pixels.Profile().rejectedTriangles >= 2);

        const RenderColorVertex rectangle[]{vertex(1, 1, 0, 1, 0, 1),
            vertex(6, 1, 0, 1, 0, 1), vertex(6, 5, 0, 1, 0, 1),
            vertex(1, 5, 0, 1, 0, 1)};
        pixels.DrawColoredPrimitives(RenderPrimitiveType::QuadList,
            rectangle, std::size(rectangle));
        assert(pixels.Profile().axisAlignedOpaqueQuads == 1);
        assert((pixels.Pixels()[2 * 8 + 2] & 0x00FFFFFFu) == 0x0000FF00u);
        assert((pixels.Pixels()[0] & 0x00FFFFFFu) != 0x0000FF00u);

        // A partially clipped primitive must affect only the framebuffer
        // intersection.  This guards the pre-loop bounding-box clamp used by
        // the optimized rasterizer.
        StandaloneRenderBackend clipped(8, 8);
        clipped.Clear(0x00000000u);
        const RenderColorVertex clippedTriangle[]{
            vertex(-4, -4, 1, 1, 0, 1), vertex(6, 0, 1, 1, 0, 1),
            vertex(0, 6, 1, 1, 0, 1)};
        clipped.DrawColoredPrimitives(RenderPrimitiveType::TriangleList,
            clippedTriangle, std::size(clippedTriangle));
        assert(clipped.Profile().coveredPixels > 0);
        assert(clipped.Profile().testedPixels <= 8u * 8u);
        assert((clipped.Pixels()[0] & 0x00FFFFFFu) == 0x00FFFF00u);

        // Overlap keeps the established source-over ordering.  The opaque
        // first layer may use direct writes, but the translucent second layer
        // still has to consume the destination color.
        StandaloneRenderBackend overlap(8, 8);
        overlap.Clear(0x00000000u);
        const RenderColorVertex redRectangle[]{vertex(1, 1, 1, 0, 0, 1),
            vertex(7, 1, 1, 0, 0, 1), vertex(7, 7, 1, 0, 0, 1),
            vertex(1, 7, 1, 0, 0, 1)};
        overlap.DrawColoredPrimitives(RenderPrimitiveType::QuadList,
            redRectangle, std::size(redRectangle));
        const RenderColorVertex blueOverlay[]{vertex(2, 2, 0, 0, 1, 0.5f),
            vertex(6, 2, 0, 0, 1, 0.5f), vertex(2, 6, 0, 0, 1, 0.5f)};
        overlap.DrawColoredPrimitives(RenderPrimitiveType::TriangleList,
            blueOverlay, std::size(blueOverlay));
        const auto mixed = overlap.Pixels()[3 * 8 + 3] & 0x00FFFFFFu;
        assert(mixed != 0x00FF0000u && mixed != 0x000000FFu);
        assert(overlap.Profile().opaquePixels > 0 &&
            overlap.Profile().translucentPixels > 0);
    }

    constexpr std::uint32_t background = 0x00112233u;
    StandaloneRenderBackend backend(320, 240);
    backend.Clear(background);

    BarChart chart;
    chart.SetPosition(12.0f, 12.0f);
    chart.SetSize(296.0f, 216.0f);
    chart.SetBackgroundVisible(true);
    chart.SetBackgroundColor({0.08f, 0.10f, 0.14f, 1.0f});
    chart.SetGridVisible(true);
    chart.SetGridRows(4);
    chart.SetGridColumns(4);
    chart.AddValue(10.0f, {1.0f, 0.0f, 0.0f, 1.0f});
    chart.AddValue(25.0f, {0.0f, 1.0f, 0.0f, 1.0f});
    chart.AddValue(15.0f, {0.0f, 0.0f, 1.0f, 1.0f});
    chart.AddValue(30.0f, {1.0f, 0.6f, 0.0f, 1.0f});

    ChartRenderer renderer(&backend);
    Animation::RenderState state;
    state.progress = 1.0f;
    state.alpha = 1.0f;
    renderer.SetRenderState(state);
    chart.Draw(renderer);

    const auto changed = std::count_if(backend.Pixels().begin(),
        backend.Pixels().end(), [](std::uint32_t pixel)
        { return pixel != background; });
    assert(changed > 10000);
    assert(backend.Profile().primitiveMilliseconds >= 0.0);
    assert(backend.Profile().blendedPixels > 0);
    backend.ResetProfile();
    assert(backend.Profile().blendedPixels == 0);
    assert(backend.Profile().primitiveMilliseconds == 0.0);

    backend.Resize(640, 360);
    assert(backend.Width() == 640);
    assert(backend.Height() == 360);
    assert(backend.Pixels().size() == 640u * 360u);

    // Invalid primitive payloads are ignored rather than indexing beyond the
    // caller's buffer.
    const RenderColorVertex invalidVertex{};
    backend.DrawColoredPrimitives(RenderPrimitiveType::QuadList,
        &invalidVertex, 1);

    TextStyle textStyle;
    textStyle.fontSize = 18.0f;
    const auto metrics = backend.MeasureText(L"Basic_S", textStyle);
    assert(metrics.width > 0.0f && metrics.height > 0.0f);
    TextDrawCommand command{L"Basic_S", {20.0f, 20.0f}, textStyle};
    assert(backend.DrawFormalText(command));

    ImageResource image;
    image.error = ImageResourceError::None;
    image.width = 1;
    image.height = 1;
    image.pixels = {255, 0, 0, 255};
    ImagePlacement placement;
    placement.valid = true;
    placement.source = {0.0, 0.0, 1.0, 1.0};
    placement.destination = {0.0, 0.0, 10.0, 10.0};
    assert(backend.DrawImageResource(image, placement, 1.0));
    assert((backend.Pixels().front() & 0x00FFFFFFu) == 0x00FF0000u);

    const auto renderEditorState = [](EditorState state)
    {
        StandaloneRenderBackend surface(360, 240);
        surface.Clear(0x00101010u);
        auto built = BuildEditorStateChart(state, 360, 240);
        assert(built.IsReady());
        ChartRenderer stateRenderer(&surface);
        stateRenderer.SetRenderState(built.renderState);
        built.chart->Draw(stateRenderer);
        return surface.Pixels();
    };
    EditorState editor;
    editor.chartType = 0;
    editor.colorRule.mode = ColorRules::ColorMode::Unified;
    editor.opacityRule.mode = ColorRules::OpacityMode::Unified;
    editor.colorRule.unifiedColor = 0x00FF0000u;
    editor.opacityRule.unifiedOpacity = 100;
    const auto red = renderEditorState(editor);
    editor.colorRule.unifiedColor = 0x000000FFu;
    const auto blue = renderEditorState(editor);
    assert(red != blue); // typed color candidate reaches the shared renderer
    editor.opacityRule.unifiedOpacity = 25;
    const auto translucent = renderEditorState(editor);
    assert(blue != translucent); // typed opacity uses the same semantic path
}
