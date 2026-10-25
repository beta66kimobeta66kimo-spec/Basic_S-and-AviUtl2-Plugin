#include "ChartRenderer.h"
#include "Chart.h"
#include "EditorState.h"
#include "EditorStateChartBuilder.h"
#include "ImageResource.h"
#include "Standalone/StandaloneSvgRenderBackend.h"

#include <cassert>
#include <string>

int main()
{
    Standalone::SvgRenderBackend backend(640, 360, 0x00182028u);
    EditorState state;
    state.chartType = 0;
    state.chartTitle = L"Sales & Profit";
    state.xAxisTitleEnabled = 1;
    state.xAxisTitleText = L"Year <time>";
    auto build = BuildEditorStateChart(state, 640, 360);
    assert(build.IsReady());
    ChartRenderer renderer(&backend);
    renderer.SetRenderState(build.renderState);
    build.chart->Draw(renderer);
    const auto svg = backend.Document();
    assert(svg.find("<svg") != std::string::npos);
    assert(svg.find("<polygon") != std::string::npos);
    assert(svg.find("<text") != std::string::npos);
    assert(svg.find("Sales &amp; Profit") != std::string::npos);
    assert(svg.find("Year &lt;time&gt;") != std::string::npos);
    assert(svg.find("<image") == std::string::npos);

    backend.SetViewport(320.0f, 180.0f, 300.0f, 160.0f);
    const RenderColorVertex triangle[]{{0,0,0,1,0,0,1},
        {20,0,0,1,0,0,1},{0,20,0,1,0,0,1}};
    backend.DrawColoredPrimitives(RenderPrimitiveType::TriangleList,
        triangle, std::size(triangle));
    const auto translated = backend.Document();
    assert(translated.find("320.000,180.000") != std::string::npos);
    assert(translated.find("clip-path=\"url(#clip2)\"") != std::string::npos);

    backend.SetViewportClipped(120.0f,40.0f,200.0f,30.0f,180.0f,100.0f);
    backend.DrawColoredPrimitives(RenderPrimitiveType::TriangleList,
        triangle,std::size(triangle));
    const auto independentlyClipped=backend.Document();
    assert(independentlyClipped.find("120.000,40.000")!=std::string::npos);
    assert(independentlyClipped.find(
        "x=\"200.000\" y=\"30.000\" width=\"180.000\" height=\"100.000\"")
        !=std::string::npos);

    ImageResource image;
    ImagePlacement placement;
    assert(!backend.DrawImageResource(image, placement, 1.0));
    assert(backend.HasUnsupportedImage());
}
