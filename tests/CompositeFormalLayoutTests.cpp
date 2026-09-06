#include "CompositeFormalLayout.h"
#include "CompositeFormalState.h"
#include "CompositeEditorView.h"
#include "Workflow/WorkflowInstanceState.h"

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <string>

namespace
{
void Require(bool condition, const std::string& message)
{
    if (!condition)
    {
        std::cerr << "FAILED: " << message << '\n';
        std::exit(1);
    }
}

bool Near(double left, double right, double epsilon = 1e-9)
{
    return std::abs(left - right) <= epsilon;
}

CompositeTransport::Snapshot MakeSnapshot()
{
    CompositeTransport::Snapshot value;
    value.elementCount = 4;
    value.canvasWidth = 1920;
    value.canvasHeight = 1080;
    for (std::size_t index = 0; index < value.elementCount; ++index)
    {
        auto& element = value.elements[index];
        element.stableId = 100 + index;
        element.x = (index % 2) * 960.0;
        element.y = (index / 2) * 540.0;
        element.width = 960.0;
        element.height = 540.0;
        element.zOrder = static_cast<int>(index);
        element.visible = 1;
        element.visual.valueCount = 1;
        element.visual.values[0].value = static_cast<float>(index + 1);
        element.visual.xData.count = 1;
    }
    return value;
}

void TestAspectFitAndPlacement()
{
    const auto wide = CompositeFormal::CalculateCanvasTransform(
        1920, 1080, 1000, 1000);
    Require(wide.IsValid(), "wide canvas transform valid");
    Require(Near(wide.width, 1000.0) && Near(wide.height, 562.5),
        "aspect ratio preserved");
    Require(Near(wide.left, 0.0) && Near(wide.top, 218.75),
        "unused output is centered");
    const auto plan = CompositeFormal::BuildRenderPlan(MakeSnapshot(),
        1920, 1080);
    Require(plan.valid && plan.elements.size() == 4,
        "four visible elements planned");
    Require(Near(plan.elements[0].outputX, 0.0) &&
        Near(plan.elements[0].outputY, 0.0) &&
        Near(plan.elements[0].outputWidth, 960.0) &&
        Near(plan.elements[0].outputHeight, 540.0),
        "placement maps directly at matching aspect");
    Require(plan.elements[0].logicalWidth == 960 &&
        plan.elements[0].logicalHeight == 540,
        "element owns a local logical viewport");
}

void TestStableZOrderAndVisibility()
{
    auto snapshot = MakeSnapshot();
    snapshot.elements[0].zOrder = 5;
    snapshot.elements[1].zOrder = -2;
    snapshot.elements[2].zOrder = 5;
    snapshot.elements[3].visible = 0;
    const auto plan = CompositeFormal::BuildRenderPlan(snapshot, 1920, 1080);
    Require(plan.valid && plan.elements.size() == 3,
        "hidden element is omitted completely");
    Require(plan.elements[0].elementIndex == 1 &&
        plan.elements[1].elementIndex == 0 &&
        plan.elements[2].elementIndex == 2,
        "low z first and equal-z uses stable element index");
    Require(plan.elements.back().elementIndex == 2,
        "the highest z item is rendered last and is therefore topmost");
}

void TestResizeAndBounds()
{
    auto snapshot = MakeSnapshot();
    snapshot.elementCount = 1;
    snapshot.elements[0].x = 240;
    snapshot.elements[0].y = 135;
    snapshot.elements[0].width = 480;
    snapshot.elements[0].height = 270;
    const auto plan = CompositeFormal::BuildRenderPlan(snapshot, 3840, 2160);
    Require(plan.valid && plan.elements.size() == 1,
        "resized element plans");
    const auto& viewport = plan.elements[0];
    Require(Near(viewport.outputX, 480) && Near(viewport.outputY, 270) &&
        Near(viewport.outputWidth, 960) && Near(viewport.outputHeight, 540),
        "position and size use one canvas transform");
    Require(viewport.outputX >= 0 && viewport.outputY >= 0 &&
        viewport.outputX + viewport.outputWidth <= 3840 &&
        viewport.outputY + viewport.outputHeight <= 2160,
        "element clip bounds remain inside output");
    const auto clip = CompositeFormal::CalculateClipRect(viewport, 3840, 2160);
    Require(clip.IsValid() && clip.left == 480 && clip.top == 270 &&
        clip.right == 1440 && clip.bottom == 810,
        "scissor rectangle uses the exact projected element bounds");
}

void TestInvalidFailsClosed()
{
    auto snapshot = MakeSnapshot();
    snapshot.elements[0].width = -1;
    Require(!CompositeFormal::BuildRenderPlan(snapshot, 1920, 1080).valid,
        "invalid placement fails closed");
    snapshot = MakeSnapshot();
    Require(!CompositeFormal::BuildRenderPlan(snapshot, 0, 1080).valid,
        "invalid output fails closed");
}

void TestMixedVisualsAndAnimationIsolation()
{
    auto snapshot = MakeSnapshot();
    snapshot.elements[0].visual.chartType = static_cast<int>(ChartType::Bar);
    snapshot.elements[1].visual.chartType = static_cast<int>(ChartType::Line);
    snapshot.elements[2].visual.chartType = static_cast<int>(ChartType::Heatmap);
    snapshot.elements[3].visual.chartType = static_cast<int>(
        ChartType::NormalDistribution);
    snapshot.elements[0].visual.animationMode = 3;
    snapshot.elements[0].visual.animationEasing = 1;
    snapshot.elements[1].visual.animationMode = 7;
    snapshot.elements[1].visual.animationEasing = 3;
    const auto first = CompositeFormal::BuildAnimationSettings(
        snapshot.elements[0].visual, .42f);
    const auto second = CompositeFormal::BuildAnimationSettings(
        snapshot.elements[1].visual, .42f);
    Require(Near(first.rawProgress, .42f, 1e-6) &&
        Near(second.rawProgress, .42f, 1e-6),
        "all children use the same Host Progress");
    Require(first.mode == 3 && first.easing == 1 &&
        second.mode == 7 && second.easing == 3,
        "animation mode and easing remain per-element");
    Require(!first.lineChart && second.lineChart,
        "chart-specific animation capabilities remain isolated");
    const auto plan = CompositeFormal::BuildRenderPlan(snapshot, 1920, 1080);
    Require(plan.valid && plan.elements.size() == 4,
        "four mixed visual kinds share one render plan");
}

void TestEditorFormalViewportParity()
{
    const auto verify = [](int canvasWidth, int canvasHeight,
        int destinationWidth, int destinationHeight, double x, double y,
        double width, double height)
    {
        auto snapshot = MakeSnapshot();
        snapshot.canvasWidth = canvasWidth;
        snapshot.canvasHeight = canvasHeight;
        snapshot.elementCount = 1;
        auto& element = snapshot.elements[0];
        element.x = x; element.y = y;
        element.width = width; element.height = height;
        CompositeEditorView::ViewState editorView;
        const auto editorCanvas = CompositeEditorView::CalculateCanvasTransform(
            canvasWidth, canvasHeight, 0, 0, destinationWidth,
            destinationHeight, 1.0, editorView);
        const auto editorElement = CompositeFormal::CalculateElementViewport(
            editorCanvas, 0, element);
        const auto formal = CompositeFormal::BuildRenderPlan(snapshot,
            destinationWidth, destinationHeight);
        Require(formal.valid && formal.elements.size() == 1,
            "parity fixture produces formal element");
        const auto& output = formal.elements[0];
        Require(Near(editorCanvas.left, formal.canvas.left) &&
            Near(editorCanvas.top, formal.canvas.top) &&
            Near(editorCanvas.width, formal.canvas.width) &&
            Near(editorCanvas.height, formal.canvas.height),
            "editor and formal share the same canvas aspect fit");
        Require(Near(editorElement.outputX, output.outputX) &&
            Near(editorElement.outputY, output.outputY) &&
            Near(editorElement.outputWidth, output.outputWidth) &&
            Near(editorElement.outputHeight, output.outputHeight),
            "editor and formal share exact element viewport geometry");
    };
    verify(1920, 1080, 1920, 1080, 0, 0, 1920, 1080);
    verify(1920, 1080, 1200, 900, 0, 0, 480, 270);
    verify(1920, 1080, 900, 1200, 720, 405, 480, 270);
    verify(640, 480, 1600, 900, 0, 0, 320, 240);
    verify(640, 480, 900, 1600, 320, 240, 320, 240);
}

void TestEditorOnlyViewControls()
{
    CompositeEditorView::ViewState state;
    auto fit = CompositeEditorView::CalculateCanvasTransform(
        1920, 1080, 20, 30, 1000, 800, 1.0, state);
    Require(fit.IsValid() && Near(fit.width / fit.height, 16.0 / 9.0) &&
        Near(fit.left + fit.width * .5, 520.0) &&
        Near(fit.top + fit.height * .5, 430.0),
        "Fit Canvas preserves aspect ratio and centers the canvas");
    CompositeEditorView::SetZoom(state, 1.0);
    auto oneToOne = CompositeEditorView::CalculateCanvasTransform(
        640, 480, 0, 0, 1000, 800, 1.5, state);
    Require(Near(oneToOne.scale, 1.5),
        "100 percent is one DPI-aware pixel per logical unit");
    for (int index = 0; index < 20; ++index) CompositeEditorView::ZoomOut(state);
    Require(Near(state.zoom, CompositeEditorView::kMinimumZoom),
        "zoom out is bounded");
    for (int index = 0; index < 20; ++index) CompositeEditorView::ZoomIn(state);
    Require(Near(state.zoom, CompositeEditorView::kMaximumZoom),
        "zoom in is bounded");
    state.panX = 42; state.panY = -19;
    CompositeEditorView::Center(state);
    Require(Near(state.panX, 0) && Near(state.panY, 0),
        "Center changes editor view only");
    Require(CompositeEditorView::ClampOpacity(-1) == 0 &&
        CompositeEditorView::ClampOpacity(35) == 35 &&
        CompositeEditorView::ClampOpacity(101) == 100,
        "opacity numeric values clamp to the supported range");
    int opacity = 77;
    Require(CompositeEditorView::TryParseOpacity(L"35", false, opacity) &&
        opacity == 35, "valid numeric opacity synchronizes the slider");
    Require(CompositeEditorView::TryParseOpacity(L"-9", true, opacity) &&
        opacity == 0 &&
        CompositeEditorView::TryParseOpacity(L"150", true, opacity) &&
        opacity == 100, "committed opacity clamps both bounds");
    opacity = 64;
    Require(!CompositeEditorView::TryParseOpacity(L"bad", true, opacity) &&
        opacity == 64, "malformed opacity preserves the last valid value");
}

void TestElementTransformCommands()
{
    using CompositeEditorView::Alignment;
    using CompositeEditorView::ElementRect;
    const ElementRect source{15, 20, 200, 100};
    const auto fit = CompositeEditorView::FitElementToCanvas(source, 600, 400);
    Require(Near(fit.x, 0) && Near(fit.y, 50) && Near(fit.width, 600) &&
        Near(fit.height, 300), "Fit to Canvas preserves ratio and centers");
    const auto wideIntoTall = CompositeEditorView::FitElementToCanvas(
        {0, 0, 400, 100}, 200, 600);
    Require(Near(wideIntoTall.width, 200) && Near(wideIntoTall.height, 50) &&
        Near(wideIntoTall.x, 0) && Near(wideIntoTall.y, 275),
        "wide element aspect-fits and centers in tall canvas");
    const auto tallIntoWide = CompositeEditorView::FitElementToCanvas(
        {0, 0, 100, 400}, 600, 200);
    Require(Near(tallIntoWide.width, 50) && Near(tallIntoWide.height, 200) &&
        Near(tallIntoWide.x, 275) && Near(tallIntoWide.y, 0),
        "tall element aspect-fits and centers in wide canvas");
    const auto fill = CompositeEditorView::FillCanvas(600, 400);
    Require(Near(fill.x, 0) && Near(fill.y, 0) && Near(fill.width, 600) &&
        Near(fill.height, 400), "Fill Canvas uses the exact canvas bounds");
    const auto left = CompositeEditorView::AlignElement(source, 600, 400,
        Alignment::Left);
    const auto hCenter = CompositeEditorView::AlignElement(source, 600, 400,
        Alignment::HorizontalCenter);
    const auto right = CompositeEditorView::AlignElement(source, 600, 400,
        Alignment::Right);
    Require(Near(left.x, 0) && Near(hCenter.x, 200) && Near(right.x, 400) &&
        Near(left.y, source.y) && Near(hCenter.y, source.y) &&
        Near(right.y, source.y),
        "horizontal alignment is deterministic and preserves Y");
    const auto top = CompositeEditorView::AlignElement(source, 600, 400,
        Alignment::Top);
    const auto vCenter = CompositeEditorView::AlignElement(source, 600, 400,
        Alignment::VerticalCenter);
    const auto bottom = CompositeEditorView::AlignElement(source, 600, 400,
        Alignment::Bottom);
    Require(Near(top.y, 0) && Near(vCenter.y, 150) && Near(bottom.y, 300) &&
        Near(top.x, source.x) && Near(vCenter.x, source.x) &&
        Near(bottom.x, source.x),
        "vertical alignment is deterministic and preserves X");
    const auto widthResize = CompositeEditorView::ResizeWithAspect(source,
        300, true, 2.0);
    const auto heightResize = CompositeEditorView::ResizeWithAspect(source,
        150, false, 2.0);
    Require(Near(widthResize.width, 300) && Near(widthResize.height, 150) &&
        Near(heightResize.width, 300) && Near(heightResize.height, 150),
        "locked W and H edits use one stable aspect ratio");
    const auto invalidResize = CompositeEditorView::ResizeWithAspect(source,
        0, true, 2.0);
    Require(Near(invalidResize.width, source.width) &&
        Near(invalidResize.height, source.height),
        "invalid locked dimension is safely rejected");
    const auto nudged = CompositeEditorView::NudgeElement(source, -1, 10);
    Require(Near(nudged.x, 14) && Near(nudged.y, 30) &&
        Near(nudged.width, source.width) && Near(nudged.height, source.height),
        "keyboard nudge changes position only");
    const auto initial = Workflow::DefaultCompositeElementRect(4);
    Require(Near(initial.x, 210) && Near(initial.y, 140) &&
        Near(initial.width, 170) && Near(initial.height, 100),
        "Reset Transform reuses the authoritative add-element placement");
    CompositeEditorView::ViewState view;
    const auto before = source;
    CompositeEditorView::SetZoom(view, 2.0);
    CompositeEditorView::Center(view);
    Require(Near(before.x, source.x) && Near(before.y, source.y) &&
        Near(before.width, source.width) && Near(before.height, source.height),
        "Fit/Center View cannot mutate element transform state");
}
}

int main()
{
    TestAspectFitAndPlacement();
    TestStableZOrderAndVisibility();
    TestResizeAndBounds();
    TestInvalidFailsClosed();
    TestMixedVisualsAndAnimationIsolation();
    TestEditorFormalViewportParity();
    TestEditorOnlyViewControls();
    TestElementTransformCommands();
    std::cout << "CompositeFormalLayoutTests PASS\n";
}
