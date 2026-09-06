#include "Workflow/WorkflowCanvasModel.h"
#include "Workflow/WorkflowCanvasExport.h"
#include "Workflow/WorkflowCanvasPresentation.h"
#include "Workflow/WorkflowCanvasScene.h"
#include "Workflow/WorkflowWorkspaceTabs.h"
#include "Workflow/WorkflowProjectionPageModel.h"
#include "Workflow/WorkflowPreviewGeometry.h"
#include "Workflow/WorkflowWorkspaceUI.h"
#include "Workflow/WorkflowNodeLibrary.h"
#include "Workflow/DataWorkflowNode.h"
#include "Workflow/OutputWorkflowNode.h"
#include "Workflow/VisualModifierWorkflowNode.h"
#include "Workflow/VisualModifierDraft.h"
#include "Workflow/VisualTargetSelection.h"
#include "Workflow/FunctionWorkflowNode.h"
#include "Workflow/TransitionWorkflowNode.h"
#include "Workflow/GeneratedVisualResolver.h"
#include "Workflow/PreviewRuntime.h"
#include "FunctionEditorCore.h"
#include "UIStrings.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <limits>
#include <string>
#include <tuple>
#include <vector>

namespace
{
using namespace Workflow;

void Require(bool condition, const char* message)
{
    if (condition) return;
    std::cerr << "FAILED: " << message << '\n';
    std::exit(1);
}

bool Near(double left, double right, double epsilon = 1e-9)
{
    return std::abs(left - right) <= epsilon;
}

WorkflowNode TypedTarget(const char* id, ValueType type)
{
    const NodeId nodeId{id};
    WorkflowNode node(nodeId, "transform", "Transform", id);
    Require(node.AddPort({PortId{"in"}, nodeId, PortDirection::Input,
        type, true, ConnectionCardinality::Single}), "add typed target port");
    return node;
}

void TestViewportAndPresentationIsolation()
{
    WorkflowCanvasModel model(WorkflowId{"workflow.canvas"});
    const auto data = model.CreateNode(WorkflowNodeFactoryKind::Data, {10, 20});
    const auto chart = model.CreateNode(WorkflowNodeFactoryKind::Chart, {360, 220});
    Require(data && chart && *data != *chart, "factory creates unique nodes");
    Require(data->Value() == "workflow.data.1" && chart->Value() == "workflow.chart.1",
        "factory IDs are stable and deterministic");
    Require(model.Runtime().Graph().FindNode(*data)->Name() == "Data 1" &&
        model.Runtime().Graph().FindNode(*chart)->Name() == "Chart 1",
        "factory names are readable and deterministic");
    Require(model.InstanceStore().FindDataForNode(*data) &&
        model.InstanceStore().FindVisual(*chart),
        "node factory registers authoritative instance state");

    const auto statusBefore = model.Runtime().Status(*data);
    Require(model.MoveNode(*data, {25, -5}), "move existing node");
    const auto& moved = model.Presentations().at(*data);
    Require(Near(moved.position.x, 35) && Near(moved.position.y, 15),
        "node moves in world space");
    Require(model.Runtime().Status(*data) == statusBefore,
        "presentation move does not dirty runtime");
    Require(model.Runtime().Graph().Connections().empty(),
        "presentation move does not change graph");
    Require(model.InstanceStore().FindDataForNode(*data)->revision == 0,
        "presentation move does not mutate instance state");

    const auto world = WorkflowPoint{17.5, -4.25};
    model.Viewport().SetView({30, 50}, 1.5);
    const auto screen = model.Viewport().WorldToScreen(world);
    const auto roundTrip = model.Viewport().ScreenToWorld(screen);
    Require(Near(roundTrip.x, world.x) && Near(roundTrip.y, world.y),
        "world/screen transform round-trips");
    model.Viewport().PanBy({12, -7});
    Require(model.Runtime().Status(*data) == statusBefore &&
        model.Runtime().Graph().Connections().empty(),
        "pan changes viewport only");
    const auto anchorWorld = model.Viewport().ScreenToWorld({100, 80});
    Require(model.Viewport().ZoomAt({100, 80}, 1.25), "valid zoom accepted");
    const auto anchoredAgain = model.Viewport().ScreenToWorld({100, 80});
    Require(Near(anchorWorld.x, anchoredAgain.x) && Near(anchorWorld.y, anchoredAgain.y),
        "zoom remains cursor anchored");
    Require(!model.Viewport().ZoomAt({0, 0}, 0) &&
        !model.Viewport().ZoomAt({0, 0}, std::nan("")), "invalid zoom rejected");
    model.Viewport().SetView({0, 0}, 100);
    Require(Near(model.Viewport().Zoom(), WorkflowViewport::kMaximumZoom),
        "zoom clamps to maximum");
    model.Viewport().SetView({0, 0}, .001);
    Require(Near(model.Viewport().Zoom(), WorkflowViewport::kMinimumZoom),
        "zoom clamps to minimum");
    Require(model.Runtime().Status(*data) == statusBefore,
        "repeated pan/zoom never dirties runtime");

    const auto bounds = model.ContentBounds();
    Require(bounds && Near(bounds->left, 35) && Near(bounds->top, 15) &&
        Near(bounds->right, 550) && Near(bounds->bottom, 330),
        "content bounds derive from node presentation");
    Require(model.FitAll(900, 600), "Fit All succeeds for valid content");
}

void TestZoomLodAndScreenSpacePolicy()
{
    const auto full = ResolveWorkflowCanvasPresentation(0.75);
    const auto compact = ResolveWorkflowCanvasPresentation(0.50);
    const auto overview = ResolveWorkflowCanvasPresentation(0.25);
    Require(full.lod == WorkflowCanvasLod::Full && full.showSecondaryLine &&
        full.showPortLabels, "full LOD preserves node details");
    Require(compact.lod == WorkflowCanvasLod::Compact &&
        compact.showSecondaryLine && ShouldShowWorkflowPortLabels(compact, 2) &&
        !ShouldShowWorkflowPortLabels(compact, 4),
        "compact LOD keeps concise content and suppresses crowded ports");
    Require(ShouldShowWorkflowPortLabels(full, 4, 260) &&
        !ShouldShowWorkflowPortLabels(full, 4, 80),
        "node content reflow suppresses port labels when resized too narrow");
    Require(overview.lod == WorkflowCanvasLod::Overview &&
        !overview.showSecondaryLine && !overview.showPortLabels,
        "overview LOD keeps identity without microscopic details");
    Require(ResolveWorkflowCanvasPresentation(0.749).lod ==
        WorkflowCanvasLod::Compact &&
        ResolveWorkflowCanvasPresentation(0.399).lod ==
        WorkflowCanvasLod::Overview,
        "LOD threshold boundaries are deterministic");
    const auto highDpi = ResolveWorkflowCanvasPresentation(0.25, 1.5);
    Require(highDpi.portHitRadius == 15 && highDpi.connectionWidth == 3 &&
        highDpi.selectionWidth == 5 && highDpi.connectionHitRadius == 9,
        "screen-space interaction and emphasis metrics are DPI aware");
    Require(IsWithinWorkflowHitRadius(10, 0, full.portHitRadius) &&
        IsWithinWorkflowHitRadius(6, 8, full.portHitRadius) &&
        !IsWithinWorkflowHitRadius(11, 0, full.portHitRadius),
        "port endpoint hit target remains deterministic at every LOD");
    Require(full.gridStepMultiplier == 1 && compact.gridStepMultiplier == 2 &&
        overview.gridStepMultiplier == 4,
        "low zoom reduces grid density");
}

void TestPresentationBudgetAndExportContract()
{
    const auto full = ResolveWorkflowCanvasPresentation(1.0);
    const auto compact = ResolveWorkflowCanvasPresentation(0.5);
    const auto overview = ResolveWorkflowCanvasPresentation(0.25);
    const WorkflowPixelRect small{0, 0, 140, 80};
    const auto smallFull = ResolveWorkflowNodeContentLayout(small, full, 1, 1);
    Require(smallFull.showTitle && smallFull.showSecondary &&
        !smallFull.showStatus,
        "small Full-LOD node drops lower-priority status detail first");
    Require(!WorkflowPixelRectsOverlap(
        smallFull.inputLabels, smallFull.outputLabels),
        "input and output label columns never overlap");

    const WorkflowPixelRect wide{0, 0, 360, 180};
    const auto wideFull = ResolveWorkflowNodeContentLayout(wide, full, 1, 1);
    Require(wideFull.showTitle && wideFull.showSecondary && wideFull.showStatus &&
        wideFull.showInputLabels && wideFull.showOutputLabels,
        "wide Full-LOD node exposes the complete detail budget");
    const auto shortNode = ResolveWorkflowNodeContentLayout(
        {0, 0, 140, 40}, full, 1, 1);
    Require(shortNode.showTitle && !shortNode.showSecondary &&
        !shortNode.showStatus && !shortNode.showInputLabels &&
        !shortNode.showOutputLabels,
        "short node obeys explicit vertical line budget");
    const auto compactNarrow = ResolveWorkflowNodeContentLayout(
        {0, 0, 70, 80}, compact, 2, 2);
    Require(compactNarrow.showTitle &&
        (!compactNarrow.showInputLabels || !compactNarrow.showOutputLabels ||
            !WorkflowPixelRectsOverlap(compactNarrow.inputLabels,
                compactNarrow.outputLabels)),
        "Compact narrow nodes never collide left/right labels");
    const auto overviewLayout = ResolveWorkflowNodeContentLayout(
        wide, overview, 4, 4);
    Require(overviewLayout.showTitle && !overviewLayout.showSecondary &&
        !overviewLayout.showStatus && !overviewLayout.showInputLabels &&
        !overviewLayout.showOutputLabels,
        "Overview renders identity and glyphs without microscopic detail");
    Require(smallFull.title.left >= small.left && smallFull.title.right <= small.right &&
        smallFull.title.top >= small.top && smallFull.title.bottom <= small.bottom,
        "title ellipsis rectangle remains clipped inside node bounds");
    const auto manyPorts = ResolveWorkflowNodeContentLayout(
        {0, 0, 240, 240}, full, 8, 8);
    Require(!manyPorts.showSecondary &&
        !WorkflowPixelRectsOverlap(manyPorts.inputLabels, manyPorts.outputLabels),
        "many-port nodes reserve collision-free columns and drop secondary text");
    const auto section = ResolveWorkflowSectionContentLayout(
        {0, 0, 220, 140}, WorkflowCanvasLod::Full);
    Require(section.showTitle && section.title.left >= section.header.left &&
        section.title.right <= section.header.right &&
        section.title.bottom <= section.header.bottom,
        "Section title is ellipsized within its clipped header");
    Require(ShouldDrawWorkflowEditorDecorations(WorkflowPresentationTarget::Editor) &&
        !ShouldDrawWorkflowEditorDecorations(WorkflowPresentationTarget::Export),
        "export excludes selection/resize/editor-only decoration");

    Require(!ValidateWorkflowExportRaster(0, 100).valid &&
        !ValidateWorkflowExportRaster(20000, 100).valid &&
        !ValidateWorkflowExportRaster(10000, 10000).valid &&
        !ValidateWorkflowExportRaster(std::numeric_limits<double>::infinity(), 1).valid,
        "export raster validation rejects empty, excessive, and non-finite sizes");
    const auto raster = ValidateWorkflowExportRaster(640, 480);
    Require(raster.valid && raster.width == 640 && raster.height == 480 &&
        raster.stride == 2560 && raster.bytes == 1228800,
        "export raster sizing is deterministic and overflow safe");
}

void TestWorkflowExportBoundsAndPng()
{
    WorkflowCanvasModel empty(WorkflowId{"workflow.export.empty"});
    Require(CalculateWorkflowExportPlan(empty).status ==
        WorkflowExportPlanStatus::Empty,
        "empty workflow produces no invalid export bitmap");

    WorkflowCanvasModel model(WorkflowId{"workflow.export"});
    const auto target = model.CreateNode(WorkflowNodeFactoryKind::Chart, {-120, -40});
    const auto source = model.CreateNode(WorkflowNodeFactoryKind::Data, {520, 180});
    Require(target && source && model.ResizeNode(*target, 320, 180) &&
        model.ResizeNode(*source, 260, 150),
        "create resized export geometry across negative/positive coordinates");
    Require(model.BeginConnectionDrag(*source, PortId{"series.out"}) &&
        model.CompleteConnectionDrag(*target, PortId{"series.in"}).IsValid(),
        "create reversed connection with outward Bezier control points");
    const auto section = model.CreateSection({-300, -220});
    Require(section && model.ResizeSection(*section, 420, 190),
        "Section extends export bounds beyond nodes");
    const WorkflowExportPlan first = CalculateWorkflowExportPlan(model, 1.0, 48.0);
    Require(first.status == WorkflowExportPlanStatus::Ready &&
        first.worldBounds.left <= -440 && first.worldBounds.top <= -220 &&
        first.raster.width == static_cast<int>(std::ceil(
            (first.worldBounds.right - first.worldBounds.left) + 96.0)),
        "full export includes Section, connection control hull, and outer padding");
    const ConnectionId reversedConnection =
        model.Runtime().Graph().Connections().begin()->first;
    Require(model.SetConnectionStyle(reversedConnection,
        WorkflowConnectionStyle::Orthogonal),
        "set reversed export connection to Orthogonal");
    const WorkflowExportPlan orthogonal = CalculateWorkflowExportPlan(model, 1.0, 48.0);
    Require(orthogonal.worldBounds.left <= -160.0 &&
        orthogonal.worldBounds.right >= 820.0,
        "full export bounds include both backward Orthogonal outward offsets");
    Require(model.SetConnectionStyle(reversedConnection,
        WorkflowConnectionStyle::Curve), "restore export fixture Curve style");
    model.Viewport().SetView({9999, -7777}, 0.25);
    const WorkflowExportPlan cameraIndependent =
        CalculateWorkflowExportPlan(model, 1.0, 48.0);
    Require(cameraIndependent.worldBounds.left == first.worldBounds.left &&
        cameraIndependent.worldBounds.right == first.worldBounds.right &&
        cameraIndependent.raster.width == first.raster.width &&
        cameraIndependent.raster.height == first.raster.height,
        "full Workflow export ignores editor pan and zoom");

    std::vector<std::uint8_t> pixels(4u * 3u * 4u, 0);
    for (std::size_t offset = 0; offset < pixels.size(); offset += 4)
    {
        pixels[offset] = 40;
        pixels[offset + 1] = 80;
        pixels[offset + 2] = 160;
        pixels[offset + 3] = 255;
    }
    const auto path = std::filesystem::temp_directory_path() /
        L"BasicS_WorkflowCanvasExportTest.png";
    std::error_code ignored;
    std::filesystem::remove(path, ignored);
    Require(EncodeWorkflowPngBgra(path.wstring(), 4, 3, pixels.data(), 16),
        "WIC PNG encoder produces an image");
    std::ifstream input(path, std::ios::binary);
    std::vector<unsigned char> bytes((std::istreambuf_iterator<char>(input)), {});
    Require(bytes.size() > 24 && bytes[0] == 0x89 && bytes[1] == 'P' &&
        bytes[2] == 'N' && bytes[3] == 'G' && bytes[16] == 0 &&
        bytes[17] == 0 && bytes[18] == 0 && bytes[19] == 4 &&
        bytes[20] == 0 && bytes[21] == 0 && bytes[22] == 0 && bytes[23] == 3 &&
        bytes[25] == 6,
        "PNG signature, IHDR dimensions, and RGBA color type are valid");
    std::filesystem::remove(path, ignored);
}

WorkflowScene BuildTestExportScene(const WorkflowCanvasModel& model,
    const WorkflowExportPlan& plan, const WorkflowExportOptions& options)
{
    const double scale = options.format == WorkflowExportFormat::Png
        ? static_cast<double>(EffectiveWorkflowExportRasterScale(options)) : 1.0;
    WorkflowSceneBuildOptions build;
    build.transform = {{(plan.padding - plan.worldBounds.left) * scale,
        (plan.padding - plan.worldBounds.top) * scale}, {}, scale};
    build.clip = {0, 0, plan.logicalWidth * scale, plan.logicalHeight * scale};
    build.dpiScale = scale;
    build.showGrid = options.showGrid;
    build.target = WorkflowPresentationTarget::Export;
    WorkflowSceneTextProvider text;
    text.secondaryLabel = [](const WorkflowNode& node) { return node.Label(); };
    text.statusText = [](const NodeExecutionStatus*) { return std::string("Ready"); };
    return BuildWorkflowScene(model, build, text);
}

std::size_t CountCommands(const WorkflowScene& scene,
    WorkflowScenePrimitive primitive)
{
    return static_cast<std::size_t>(std::count_if(scene.commands.begin(),
        scene.commands.end(), [primitive](const WorkflowSceneCommand& command)
        {
            return command.primitive == primitive;
        }));
}

void TestWorkflowExportOptionsAndAlpha()
{
    WorkflowExportOptions defaults;
    Require(defaults.format == WorkflowExportFormat::Png &&
        defaults.background == WorkflowExportBackground::Editor &&
        defaults.showGrid && defaults.rasterScale == 1 &&
        defaults.range == WorkflowExportRange::FullWorkflow,
        "default export options reproduce PR #52 PNG behavior");
    Require(IsWorkflowExportRasterScaleEnabled(defaults) &&
        EffectiveWorkflowExportRasterScale(defaults) == 1,
        "PNG defaults use raster scale 1x");
    WorkflowExportOptions svg = defaults;
    svg.format = WorkflowExportFormat::Svg;
    svg.rasterScale = 2;
    Require(!IsWorkflowExportRasterScaleEnabled(svg) &&
        EffectiveWorkflowExportRasterScale(svg) == 1,
        "SVG disables and safely ignores raster scale");
    Require(WorkflowExportExtension(WorkflowExportFormat::Png) == L"png" &&
        WorkflowExportExtension(WorkflowExportFormat::Svg) == L"svg" &&
        EnsureWorkflowExportExtension(L"result.svg", WorkflowExportFormat::Png) ==
            L"result.png" &&
        EnsureWorkflowExportExtension(L"result.png", WorkflowExportFormat::Svg) ==
            L"result.svg",
        "format selection owns the final file extension");

    WorkflowCanvasModel model(WorkflowId{"workflow.export.options"});
    Require(model.CreateNode(WorkflowNodeFactoryKind::Data, {0, 0}).has_value(),
        "create export options test node");
    const WorkflowExportPlan one = CalculateWorkflowExportPlan(model, defaults);
    WorkflowExportOptions twoOptions = defaults;
    twoOptions.rasterScale = 2;
    const WorkflowExportPlan two = CalculateWorkflowExportPlan(model, twoOptions);
    WorkflowExportOptions svgOne = defaults;
    svgOne.format = WorkflowExportFormat::Svg;
    WorkflowExportOptions svgTwo = svgOne;
    svgTwo.rasterScale = 2;
    const WorkflowExportPlan svgOnePlan = CalculateWorkflowExportPlan(model, svgOne);
    const WorkflowExportPlan svgTwoPlan = CalculateWorkflowExportPlan(model, svgTwo);
    Require(one.status == WorkflowExportPlanStatus::Ready &&
        two.status == WorkflowExportPlanStatus::Ready &&
        two.raster.width == one.raster.width * 2 &&
        two.raster.height == one.raster.height * 2 &&
        Near(two.logicalWidth, one.logicalWidth) &&
        Near(two.logicalHeight, one.logicalHeight),
        "PNG 2x doubles raster dimensions without changing logical bounds");
    Require(svgOnePlan.status == WorkflowExportPlanStatus::Ready &&
        svgTwoPlan.status == WorkflowExportPlanStatus::Ready &&
        Near(svgOnePlan.logicalWidth, svgTwoPlan.logicalWidth) &&
        Near(svgOnePlan.logicalHeight, svgTwoPlan.logicalHeight) &&
        !svgOnePlan.raster.valid && !svgTwoPlan.raster.valid,
        "SVG remains vector and ignores stale raster-scale selection");
    const WorkflowScene oneScene = BuildTestExportScene(model, one, defaults);
    const WorkflowScene twoScene = BuildTestExportScene(model, two, twoOptions);
    Require(twoScene.commands.size() == oneScene.commands.size(),
        "PNG 1x and 2x share the same semantic command stream");
    for (std::size_t index = 0; index < oneScene.commands.size(); ++index)
    {
        const auto& low = oneScene.commands[index];
        const auto& high = twoScene.commands[index];
        Require(low.primitive == high.primitive && low.role == high.role &&
            Near(high.rectangle.left, low.rectangle.left * 2.0) &&
            Near(high.rectangle.top, low.rectangle.top * 2.0) &&
            Near(high.rectangle.right, low.rectangle.right * 2.0) &&
            Near(high.rectangle.bottom, low.rectangle.bottom * 2.0),
            "PNG 2x consistently scales shared command geometry and padding");
        if (low.primitive == WorkflowScenePrimitive::Grid ||
            low.primitive == WorkflowScenePrimitive::StrokedRectangle ||
            low.primitive == WorkflowScenePrimitive::CubicBezier)
            Require(Near(high.strokeWidth, low.strokeWidth * 2.0),
                "PNG 2x scales grid and scene strokes");
        if (low.primitive == WorkflowScenePrimitive::Circle)
            Require(Near(high.radius, low.radius * 2.0),
                "PNG 2x scales port glyphs");
        if (low.primitive == WorkflowScenePrimitive::Text)
            Require(Near(high.fontSize, low.fontSize * 2.0),
                "PNG 2x scales text presentation");
    }
    Require(CountCommands(oneScene, WorkflowScenePrimitive::Grid) == 1,
        "grid ON emits one shared grid command");
    WorkflowExportOptions noGrid = defaults;
    noGrid.showGrid = false;
    const WorkflowScene noGridScene = BuildTestExportScene(
        model, CalculateWorkflowExportPlan(model, noGrid), noGrid);
    Require(CountCommands(noGridScene, WorkflowScenePrimitive::Grid) == 0 &&
        noGrid.background == WorkflowExportBackground::Editor,
        "background and grid options are independent");

    WorkflowExportPlan rasterPlan;
    rasterPlan.status = WorkflowExportPlanStatus::Ready;
    rasterPlan.logicalWidth = 64;
    rasterPlan.logicalHeight = 64;
    rasterPlan.raster = ValidateWorkflowExportRaster(64, 64);
    WorkflowScene rasterScene;
    WorkflowSceneCommand grid;
    grid.primitive = WorkflowScenePrimitive::Grid;
    grid.role = WorkflowSceneRole::Grid;
    grid.rectangle = {0, 0, 64, 64};
    grid.gridOrigin = {0, 0};
    grid.gridSpacing = 16;
    grid.color = {42, 45, 53, 1};
    rasterScene.commands.push_back(grid);
    WorkflowSceneCommand node;
    node.primitive = WorkflowScenePrimitive::FilledRectangle;
    node.role = WorkflowSceneRole::Node;
    node.rectangle = {20, 20, 44, 44};
    node.color = {50, 54, 64, 1};
    rasterScene.commands.push_back(node);
    std::vector<std::uint8_t> pixels;
    Require(RasterizeWorkflowSceneBgra(rasterPlan, defaults, rasterScene, pixels),
        "opaque raster export succeeds");
    bool allOpaque = true;
    for (std::size_t offset = 3; offset < pixels.size(); offset += 4)
        allOpaque = allOpaque && pixels[offset] == 255;
    Require(allOpaque, "Editor Background PNG is fully opaque");

    WorkflowExportOptions transparent = defaults;
    transparent.background = WorkflowExportBackground::Transparent;
    Require(RasterizeWorkflowSceneBgra(
        rasterPlan, transparent, rasterScene, pixels),
        "transparent PNG rasterization succeeds");
    const auto alphaAt = [&](int x, int y)
    {
        return pixels[(static_cast<std::size_t>(y) * 64u +
            static_cast<std::size_t>(x)) * 4u + 3u];
    };
    Require(alphaAt(3, 3) == 0 && alphaAt(24, 24) != 0 &&
        alphaAt(16, 3) != 0,
        "transparent canvas keeps alpha zero while Node and Grid remain visible");

    WorkflowCanvasModel wide(WorkflowId{"workflow.export.large"});
    Require(wide.CreateNode(WorkflowNodeFactoryKind::Data, {0, 0}) &&
        wide.CreateNode(WorkflowNodeFactoryKind::Chart, {8300, 0}),
        "create 2x safety-limit workflow");
    Require(CalculateWorkflowExportPlan(wide, defaults).status ==
        WorkflowExportPlanStatus::Ready &&
        CalculateWorkflowExportPlan(wide, twoOptions).status ==
        WorkflowExportPlanStatus::TooLarge,
        "PNG safety limits are applied after raster scale");
}

void TestWorkflowSvgStructureAndParity()
{
    WorkflowCanvasModel model(WorkflowId{"workflow.export.svg"});
    const auto data = model.CreateNode(WorkflowNodeFactoryKind::Data, {-80, 30});
    const auto chart = model.CreateNode(WorkflowNodeFactoryKind::Chart, {300, 190});
    Require(data && chart && model.ResizeNode(*chart, 300, 170),
        "create resized SVG nodes");
    const std::string cjk = "\xE7\xAF\x80\xE9\xBB\x9E";
    Require(model.RenameNode(*data, cjk + " & <test> \"quote\" 'apostrophe'") &&
        model.BeginConnectionDrag(*data, PortId{"series.out"}) &&
        model.CompleteConnectionDrag(*chart, PortId{"series.in"}).IsValid(),
        "create UTF-8 text and Bezier connection for SVG");
    const auto section = model.CreateSection({-180, -100});
    Require(section && model.ResizeSection(*section, 760, 520) &&
        model.RenameSection(*section, cjk + " Section"),
        "create SVG Section");

    WorkflowExportOptions svg;
    svg.format = WorkflowExportFormat::Svg;
    const WorkflowExportPlan svgPlan = CalculateWorkflowExportPlan(model, svg);
    const WorkflowScene svgScene = BuildTestExportScene(model, svgPlan, svg);
    const bool resizedNodePreserved = std::any_of(svgScene.commands.begin(),
        svgScene.commands.end(), [](const WorkflowSceneCommand& command)
        {
            return command.role == WorkflowSceneRole::Node &&
                command.primitive == WorkflowScenePrimitive::FilledRectangle &&
                Near(command.rectangle.Width(), 300.0) &&
                Near(command.rectangle.Height(), 170.0);
        });
    Require(resizedNodePreserved, "SVG scene preserves user-resized Node geometry");
    std::string document;
    Require(svgPlan.status == WorkflowExportPlanStatus::Ready &&
        BuildWorkflowSvgDocument(svgPlan, svg, svgScene, document),
        "build standards-oriented SVG document");
    Require(document.find("<svg xmlns=\"http://www.w3.org/2000/svg\"") !=
            std::string::npos && document.find("viewBox=\"0 0 ") != std::string::npos,
        "SVG root, namespace, and viewBox are present");
    Require(document.find("data-role=\"background\"") != std::string::npos &&
        document.find("data-role=\"grid\"") != std::string::npos,
        "Editor Background and Grid are independently emitted");
    Require(document.find("data-role=\"section\"") != std::string::npos &&
        document.find("data-role=\"node\"") != std::string::npos &&
        document.find("-port\"") != std::string::npos &&
        document.find("<path data-role=\"connection\" d=\"M ") != std::string::npos,
        "Sections, Nodes, ports, and cubic connections are vector primitives");
    Require(document.find(" C ") != std::string::npos &&
        document.find("<text ") != std::string::npos &&
        document.find("<clipPath ") != std::string::npos &&
        document.find(cjk) != std::string::npos,
        "Bezier controls, clipped labels, and CJK text remain editable vector content");
    Require(document.find("&amp;") != std::string::npos &&
        document.find("&lt;test&gt;") != std::string::npos &&
        document.find("&quot;quote&quot;") != std::string::npos &&
        document.find("&apos;apostrophe&apos;") != std::string::npos &&
        document.find("<image") == std::string::npos,
        "XML special characters are escaped and SVG embeds no raster image");
    bool orderingValid = true;
    WorkflowSceneRole previous = WorkflowSceneRole::Grid;
    for (const auto& command : svgScene.commands)
    {
        orderingValid = orderingValid &&
            static_cast<int>(command.role) >= static_cast<int>(previous);
        previous = command.role;
        if (command.primitive == WorkflowScenePrimitive::CubicBezier)
        {
            const auto expected = CalculateWorkflowConnectionBezier(
                command.points[0], command.points[3]);
            orderingValid = orderingValid &&
                Near(command.points[1].x, expected[1].x) &&
                Near(command.points[1].y, expected[1].y) &&
                Near(command.points[2].x, expected[2].x) &&
                Near(command.points[2].y, expected[2].y);
        }
    }
    Require(orderingValid,
        "shared commands preserve Background/Grid/Section/Connection/Node order and Bezier authority");

    const auto svgPath = std::filesystem::temp_directory_path() /
        L"BasicS_WorkflowCanvasExportTest.svg";
    std::error_code ignored;
    std::filesystem::remove(svgPath, ignored);
    Require(WriteWorkflowSvgUtf8(svgPath.wstring(), document),
        "UTF-8 SVG writer creates a file");
    std::ifstream svgInput(svgPath, std::ios::binary);
    const std::string written((std::istreambuf_iterator<char>(svgInput)), {});
    Require(written == document && written.find(cjk) != std::string::npos,
        "Traditional Chinese round-trips through UTF-8 SVG file output");
    std::filesystem::remove(svgPath, ignored);

    WorkflowExportOptions transparent = svg;
    transparent.background = WorkflowExportBackground::Transparent;
    transparent.showGrid = false;
    const WorkflowScene transparentScene = BuildTestExportScene(
        model, CalculateWorkflowExportPlan(model, transparent), transparent);
    std::string transparentDocument;
    Require(BuildWorkflowSvgDocument(CalculateWorkflowExportPlan(model, transparent),
        transparent, transparentScene, transparentDocument) &&
        transparentDocument.find("data-role=\"background\"") == std::string::npos &&
        transparentDocument.find("data-role=\"grid\"") == std::string::npos,
        "transparent SVG omits background and Grid OFF emits no grid primitive");
    transparent.showGrid = true;
    const WorkflowExportPlan transparentGridPlan =
        CalculateWorkflowExportPlan(model, transparent);
    const WorkflowScene transparentGridScene = BuildTestExportScene(
        model, transparentGridPlan, transparent);
    Require(BuildWorkflowSvgDocument(transparentGridPlan, transparent,
        transparentGridScene, transparentDocument) &&
        transparentDocument.find("data-role=\"background\"") == std::string::npos &&
        transparentDocument.find("data-role=\"grid\"") != std::string::npos,
        "transparent SVG supports Grid ON without an opaque canvas rect");

    WorkflowExportOptions png;
    const WorkflowExportPlan pngPlan = CalculateWorkflowExportPlan(model, png);
    const WorkflowScene pngScene = BuildTestExportScene(model, pngPlan, png);
    Require(svgScene.sectionCount == pngScene.sectionCount &&
        svgScene.nodeCount == pngScene.nodeCount &&
        svgScene.connectionCount == pngScene.connectionCount &&
        svgScene.commands.size() == pngScene.commands.size() &&
        Near(svgPlan.logicalWidth, pngPlan.logicalWidth) &&
        Near(svgPlan.logicalHeight, pngPlan.logicalHeight),
        "PNG and SVG consume identical bounds and shared scene command counts");
    for (std::size_t index = 0; index < svgScene.commands.size(); ++index)
    {
        const auto& left = svgScene.commands[index];
        const auto& right = pngScene.commands[index];
        Require(left.primitive == right.primitive && left.role == right.role &&
            Near(left.rectangle.left, right.rectangle.left) &&
            Near(left.rectangle.top, right.rectangle.top) &&
            left.text == right.text,
            "PNG/SVG command geometry, label visibility, and ordering match");
    }
    Require(model.AddNodesToSection(*section, {*data, *chart}),
        "assign nodes to Section for rendering-independence regression");
    const WorkflowScene memberScene = BuildTestExportScene(
        model, CalculateWorkflowExportPlan(model, svg), svg);
    Require(memberScene.nodeCount == svgScene.nodeCount &&
        memberScene.sectionCount == svgScene.sectionCount &&
        memberScene.connectionCount == svgScene.connectionCount &&
        memberScene.commands.size() == svgScene.commands.size(),
        "Section membership metadata does not alter export rendering semantics");

    WorkflowScene invalid = svgScene;
    WorkflowSceneCommand malformed;
    malformed.primitive = WorkflowScenePrimitive::Text;
    malformed.rectangle = {0, 0, 10, 10};
    malformed.text = "\xC0\xAF";
    invalid.commands.push_back(malformed);
    Require(!BuildWorkflowSvgDocument(svgPlan, svg, invalid, document),
        "malformed UTF-8 is rejected instead of producing invalid XML");
    invalid = svgScene;
    invalid.commands.front().rectangle.left = std::numeric_limits<double>::infinity();
    Require(!BuildWorkflowSvgDocument(svgPlan, svg, invalid, document),
        "non-finite SVG geometry fails closed");

    model.Viewport().SetView({9000, -8000}, 0.25);
    const WorkflowExportPlan cameraIndependent = CalculateWorkflowExportPlan(model, svg);
    Require(Near(cameraIndependent.logicalWidth, svgPlan.logicalWidth) &&
        Near(cameraIndependent.logicalHeight, svgPlan.logicalHeight),
        "SVG Full Workflow export remains camera independent");
}

void TestWorkflowWindowClientLayout()
{
    for (const auto [width, height, dpi] : {
        std::tuple{1040, 680, 1.0}, std::tuple{760, 520, 1.0},
        std::tuple{1500, 900, 1.5}})
    {
        const auto layout = CalculateWorkflowWindowLayout(width, height, dpi);
        Require(layout.left.left == 0 && layout.left.bottom == height &&
            layout.right.right == width && layout.right.bottom == height,
            "workflow panels use the actual client rectangle");
        Require(layout.canvas.left <= layout.canvas.right &&
            layout.upperAction.Width() > 0 && layout.upperAction.Height() > 0 &&
            layout.lowerAction.Width() > 0 && layout.lowerAction.Height() > 0,
            "workflow controls retain positive geometry");
        Require(layout.upperAction.bottom <= layout.lowerAction.top &&
            layout.lowerAction.bottom < height &&
            layout.upperAction.left >= layout.right.left &&
            layout.lowerAction.right <= layout.right.right,
            "inspector actions remain stacked inside client bounds");
    }

    const auto oneButton = CalculateWorkflowWindowLayout(760, 180, 1.0, 1);
    const auto twoButtons = CalculateWorkflowWindowLayout(760, 180, 1.0, 2);
    Require(oneButton.upperAction.Width() == 0 &&
        oneButton.lowerAction.Height() == 30 && oneButton.lowerAction.bottom == 168,
        "single action remains bottom anchored inside a short client");
    Require(twoButtons.upperAction.Height() == 30 &&
        twoButtons.upperAction.bottom <= twoButtons.lowerAction.top &&
        twoButtons.lowerAction.bottom == 168,
        "entire two-button action stack remains inside a short client");

    const auto bottomTaskbar = CalculateWorkflowMaximizedBounds(
        {0, 0, 1920, 1080}, {0, 0, 1920, 1040});
    Require(bottomTaskbar.positionX == 0 && bottomTaskbar.positionY == 0 &&
        bottomTaskbar.width == 1920 && bottomTaskbar.height == 1040,
        "maximized window uses monitor work area above a bottom taskbar");
    const auto leftTaskbar = CalculateWorkflowMaximizedBounds(
        {-1920, 0, 0, 1080}, {-1872, 0, 0, 1080});
    Require(leftTaskbar.positionX == 48 && leftTaskbar.positionY == 0 &&
        leftTaskbar.width == 1872 && leftTaskbar.height == 1080,
        "maximized work-area constraint supports taskbars on other edges");
}

void TestResizableGeometryAndSections()
{
    WorkflowCanvasModel model(WorkflowId{"workflow.layout"});
    const auto data = model.CreateNode(WorkflowNodeFactoryKind::Data, {20, 60});
    const auto chart = model.CreateNode(WorkflowNodeFactoryKind::Chart, {320, 180});
    Require(data && chart, "create layout fixtures");
    const auto defaultData = model.Presentations().at(*data);
    Require(Near(defaultData.width, NodePresentation::kDefaultWidth) &&
        Near(defaultData.height, NodePresentation::kDefaultHeight),
        "legacy-compatible node defaults remain deterministic");

    const NodeExecutionStatus dataStatus = *model.Runtime().Status(*data);
    const auto formalStatus = model.Runtime().FormalApplication().Status();
    const std::size_t connectionCount = model.Runtime().Graph().Connections().size();
    Require(model.ResizeNode(*data, 360, 220), "resize both node dimensions");
    Require(Near(model.Presentations().at(*data).width, 360) &&
        Near(model.Presentations().at(*data).height, 220),
        "node resize updates presentation geometry");
    Require(model.ResizeNode(*data, 1, 99999), "resize clamps valid finite request");
    Require(Near(model.Presentations().at(*data).width,
        NodePresentation::kMinimumWidth) &&
        Near(model.Presentations().at(*data).height,
            NodePresentation::kMaximumHeight),
        "node resize clamps minimum and maximum bounds");
    Require(!model.ResizeNode(*data, std::nan(""), 100),
        "non-finite node geometry is rejected");
    const auto resizedStatus = model.Runtime().Status(*data);
    Require(resizedStatus && resizedStatus->state == dataStatus.state &&
        resizedStatus->failure == dataStatus.failure &&
        resizedStatus->evaluationCount == dataStatus.evaluationCount &&
        model.Runtime().FormalApplication().Status() == formalStatus &&
        model.Runtime().Graph().Connections().size() == connectionCount,
        "node resize does not dirty runtime, graph, or Formal application");

    NodePresentation legacy{*data, {5, 7}, 0, -1};
    const auto legacyBounds = NodePresentationBounds(legacy);
    Require(Near(legacyBounds.right - legacyBounds.left,
        NodePresentation::kDefaultWidth) &&
        Near(legacyBounds.bottom - legacyBounds.top,
            NodePresentation::kDefaultHeight),
        "invalid legacy dimensions use deterministic defaults");
    NodePresentation ports{*data, {10, 20}, 200, 120};
    const auto inputBefore = CalculateNodePortAnchor(
        ports, PortDirection::Input, 0, 2);
    const auto outputBefore = CalculateNodePortAnchor(
        ports, PortDirection::Output, 1, 2);
    ports.width = 400;
    ports.height = 240;
    const auto inputAfter = CalculateNodePortAnchor(
        ports, PortDirection::Input, 0, 2);
    const auto outputAfter = CalculateNodePortAnchor(
        ports, PortDirection::Output, 1, 2);
    Require(Near(inputBefore.x, inputAfter.x) &&
        Near(outputAfter.x, 410) && inputAfter.y > inputBefore.y &&
        outputAfter.y > outputBefore.y,
        "port and connection anchors update from resized node bounds");

    const auto section = model.CreateSection({0, 0});
    Require(section && model.Sections().at(*section).title == "Section 1",
        "section identity and default title are deterministic");
    Require(model.ResizeSection(*section, 10, 9000) &&
        Near(model.Sections().at(*section).width,
            WorkflowSectionPresentation::kMinimumWidth) &&
        Near(model.Sections().at(*section).height,
            WorkflowSectionPresentation::kMaximumHeight),
        "section dimensions clamp safely");
    Require(model.RenameSection(*section, "Analysis") &&
        !model.RenameSection(*section, " \t"),
        "section rename accepts visible titles only");
    Require(model.AddNodesToSection(*section, {*data, *chart}) &&
        model.SectionForNode(*data) == section,
        "explicit section membership accepts multiple nodes");
    const auto dataPosition = model.Presentations().at(*data).position;
    const auto chartPosition = model.Presentations().at(*chart).position;
    Require(model.MoveSection(*section, {40, -15}), "move section with members");
    Require(Near(model.Presentations().at(*data).position.x, dataPosition.x + 40) &&
        Near(model.Presentations().at(*chart).position.y, chartPosition.y - 15) &&
        model.Runtime().Graph().Connections().size() == connectionCount,
        "section move preserves member offsets and graph semantics");
    Require(model.MoveNode(*data, {500, 0}) &&
        model.SectionForNode(*data) == section,
        "moving a member outside section bounds does not silently remove membership");
    Require(model.FitSectionToContents(*section),
        "fit section computes member union bounds");
    const auto fitted = SectionPresentationBounds(model.Sections().at(*section));
    Require(WorkflowRectContains(fitted,
        model.Presentations().at(*data).position) &&
        WorkflowRectContains(fitted,
            {model.Presentations().at(*chart).position.x +
                model.Presentations().at(*chart).width,
             model.Presentations().at(*chart).position.y +
                model.Presentations().at(*chart).height}),
        "fitted section contains complete member bounds");
    const auto content = model.ContentBounds();
    Require(content && content->left <= fitted.left &&
        content->right >= fitted.right,
        "FitAll content bounds include sections");
    Require(model.RemoveNodeFromSection(*section, *data) &&
        !model.SectionForNode(*data), "membership removal preserves node");
    Require(model.DeleteSection(*section) &&
        model.Runtime().Graph().FindNode(*data) &&
        model.Runtime().Graph().FindNode(*chart),
        "deleting a section preserves nodes and graph");

    const auto firstSection = model.CreateSection({-200, -100});
    const auto secondSection = model.CreateSection({-100, -50});
    Require(firstSection && secondSection &&
        model.ResizeSection(*firstSection, 500, 300) &&
        model.ResizeSection(*secondSection, 500, 300) &&
        WorkflowRectsIntersect(SectionPresentationBounds(
            model.Sections().at(*firstSection)), SectionPresentationBounds(
                model.Sections().at(*secondSection))),
        "overlapping sections retain independent valid geometry");
    Require(model.AddNodesToSection(*firstSection, {*data}) &&
        model.AddNodesToSection(*secondSection, {*data}) &&
        model.SectionForNode(*data) == secondSection &&
        !model.Sections().at(*firstSection).members.contains(*data),
        "explicit membership transfers a node without duplicate ownership");

    Require(model.ResizeNode(*data, 333, 177), "prepare clone geometry");
    const auto clones = model.CloneNodes({*data}, {24, 24});
    Require(clones.size() == 1 &&
        Near(model.Presentations().at(clones.front()).width, 333) &&
        Near(model.Presentations().at(clones.front()).height, 177),
        "node clone safely copies presentation dimensions");

    WorkflowCanvasModel large(WorkflowId{"workflow.large-layout"});
    std::vector<NodeId> many;
    for (int index = 0; index < 120; ++index)
    {
        const auto node = large.CreateNode(WorkflowNodeFactoryKind::Data,
            {static_cast<double>((index % 20) * 210),
             static_cast<double>((index / 20) * 130)});
        Require(node.has_value(), "large workflow node creation");
        many.push_back(*node);
    }
    const auto largeSection = large.CreateSection({0, 0});
    Require(largeSection && large.AddNodesToSection(*largeSection, many) &&
        large.FitSectionToContents(*largeSection) && large.ContentBounds(),
        "large workflow section geometry remains deterministic");
}

void TestSelectionRenameAndDelete()
{
    WorkflowCanvasModel model(WorkflowId{"workflow.context"});
    const auto first = model.CreateNode(WorkflowNodeFactoryKind::Data, {0, 0});
    const auto second = model.CreateNode(WorkflowNodeFactoryKind::Data, {220, 0});
    const auto chart = model.CreateNode(WorkflowNodeFactoryKind::Chart, {440, 0});
    Require(first && second && chart, "create context fixtures");

    Require(model.SelectNode(*first), "select first data");
    const auto firstContext = model.Session().Current();
    Require(firstContext.IsActive() && firstContext.activeResourceId &&
        firstContext.activeResourceId->Value() == "workflow.resource.1",
        "selection resolves first resource identity");
    Require(model.Runtime().Generation() == 0,
        "selection does not execute runtime");
    const auto firstStatus = model.Runtime().Status(*first);
    Require(model.SelectNode(*second), "switch same-label data selection");
    const auto secondContext = model.Session().Current();
    Require(secondContext.IsActive() && secondContext.activeResourceId &&
        secondContext.activeResourceId->Value() == "workflow.resource.2" &&
        secondContext.activeResourceId != firstContext.activeResourceId,
        "same-label nodes retain distinct resources");

    Require(model.BeginConnectionDrag(*second, PortId{"series.out"}) &&
        model.CompleteConnectionDrag(*chart, PortId{"series.in"}).IsValid(),
        "create rename connection fixture");
    const std::size_t connectionsBeforeRename =
        model.Runtime().Graph().Connections().size();
    const NodeExecutionStatus secondStatus = *model.Runtime().Status(*second);
    const ResourceId resourceBefore = *secondContext.activeResourceId;
    Require(model.RenameNode(*second, "Temperature"), "valid rename succeeds");
    const auto renamed = model.Session().Display();
    Require(renamed.name == "Temperature" &&
        model.Session().Current().activeNodeId == second &&
        model.Session().ActiveResource() == resourceBefore,
        "rename updates context and preserves identity/resource");
    Require(model.Runtime().Status(*first) == firstStatus,
        "rename does not alter unrelated runtime status");
    Require(model.InstanceStore().FindDataForNode(*second)->resourceId == resourceBefore,
        "rename preserves instance-store ResourceId authority");
    const NodeExecutionStatus* renamedStatus = model.Runtime().Status(*second);
    Require(renamedStatus && renamedStatus->state == secondStatus.state &&
        renamedStatus->failure == secondStatus.failure &&
        renamedStatus->evaluationCount == secondStatus.evaluationCount &&
        model.Runtime().Graph().Connections().size() == connectionsBeforeRename,
        "rename preserves runtime state and connections");
    Require(!model.RenameNode(*second, " \t\r\n"), "blank rename rejected");
    Require(model.Runtime().Graph().FindNode(*second)->Name() == "Temperature",
        "invalid rename preserves name");

    Require(model.DeleteNode(*first), "delete inactive node");
    Require(!model.InstanceStore().FindDataForNode(*first),
        "node deletion cleans its owned instance state");
    Require(model.Session().Current().activeNodeId == second &&
        model.Runtime().Graph().Connections().size() == connectionsBeforeRename,
        "inactive deletion preserves context and unrelated connections");
    Require(model.DeleteNode(*second), "delete active node");
    Require(model.Runtime().Graph().Connections().empty() &&
        !model.Session().Current().IsActive() &&
        !model.Session().Current().activeNodeId,
        "active deletion removes connections and safely clears context");
}

void TestConnectionAdapter()
{
    WorkflowCanvasModel model(WorkflowId{"workflow.connections"});
    const auto sourceA = model.CreateNode(WorkflowNodeFactoryKind::Data, {0, 0});
    const auto sourceB = model.CreateNode(WorkflowNodeFactoryKind::Data, {0, 160});
    const auto targetA = model.CreateNode(WorkflowNodeFactoryKind::Chart, {300, 0});
    const auto targetB = model.CreateNode(WorkflowNodeFactoryKind::Chart, {300, 160});
    Require(sourceA && sourceB && targetA && targetB, "create connection fixtures");

    Require(!model.BeginConnectionDrag(*targetA, PortId{"series.in"}),
        "input-origin gesture is deterministically rejected");
    Require(model.BeginConnectionDrag(*sourceA, PortId{"series.out"}),
        "output-origin gesture accepted");
    Require(model.CompleteConnectionDrag(*sourceB, PortId{"series.out"}).error ==
        ConnectionError::TargetPortNotInput, "output to output rejected");

    Require(model.BeginConnectionDrag(*sourceA, PortId{"series.out"}), "begin compatible");
    Require(model.CompleteConnectionDrag(*targetA, PortId{"series.in"}).IsValid(),
        "compatible drag creates graph connection");
    Require(model.InstanceStore().FindVisual(*targetA)->dataBinding &&
        model.InstanceStore().FindVisual(*targetA)->dataBinding->resourceId ==
            model.InstanceStore().FindDataForNode(*sourceA)->resourceId,
        "graph connection is authoritative for visual data binding");
    Require(model.BeginConnectionDrag(*sourceB, PortId{"series.out"}), "begin cardinality");
    Require(model.CompleteConnectionDrag(*targetA, PortId{"series.in"}).error ==
        ConnectionError::SingleInputCardinalityViolation, "single input cardinality protected");
    Require(model.BeginConnectionDrag(*sourceA, PortId{"series.out"}), "begin fanout");
    Require(model.CompleteConnectionDrag(*targetB, PortId{"series.in"}).IsValid(),
        "one output supports multiple consumers");

    Require(model.Runtime().AddNode(TypedTarget("scalar.target", ValueType::Scalar)) ==
        NodeAddError::None, "add incompatible target");
    Require(model.BeginConnectionDrag(*sourceB, PortId{"series.out"}), "begin incompatible");
    Require(model.CompleteConnectionDrag(NodeId{"scalar.target"}, PortId{"in"}).error ==
        ConnectionError::IncompatibleDataType, "incompatible value type rejected");

    const std::size_t beforeCancel = model.Runtime().Graph().Connections().size();
    Require(model.BeginConnectionDrag(*sourceB, PortId{"series.out"}), "begin cancel");
    model.CancelConnectionDrag();
    Require(!model.IsConnectionDragActive() &&
        model.Runtime().Graph().Connections().size() == beforeCancel,
        "cancel leaves graph unchanged");

    const ConnectionId firstConnection =
        model.Runtime().Graph().Connections().begin()->first;
    Require(model.Disconnect(firstConnection), "individual disconnect succeeds");
    Require(model.Runtime().Graph().Connections().size() == beforeCancel - 1,
        "individual disconnect updates graph");
    Require(model.DisconnectAll(*sourceA) == beforeCancel - 1 &&
        model.Runtime().Graph().Connections().empty(), "disconnect all uses real IDs");
}

void TestConnectionBindingAuthority()
{
    WorkflowCanvasModel model(WorkflowId{"workflow.binding-authority"});
    const auto sourceA = model.CreateNode(WorkflowNodeFactoryKind::Data, {0, 0});
    const auto sourceB = model.CreateNode(WorkflowNodeFactoryKind::Data, {0, 160});
    const auto target = model.CreateNode(WorkflowNodeFactoryKind::Chart, {300, 0});
    Require(sourceA && sourceB && target, "create binding-authority fixtures");

    Require(model.BeginConnectionDrag(*sourceA, PortId{"series.out"}),
        "begin first binding");
    const auto first = model.CompleteConnectionDrag(*target, PortId{"series.in"});
    Require(first.IsValid(), "first graph edge binds visual data");
    const ConnectionId firstConnection =
        model.Runtime().Graph().Connections().begin()->first;
    const auto resourceA = model.InstanceStore().FindDataForNode(*sourceA)->resourceId;
    Require(model.InstanceStore().FindVisual(*target)->dataBinding &&
        model.InstanceStore().FindVisual(*target)->dataBinding->resourceId == resourceA,
        "first edge selects source A resource");

    Require(model.Disconnect(firstConnection), "disconnect first binding");
    Require(!model.InstanceStore().FindVisual(*target)->dataBinding,
        "disconnect clears visual data reference");

    Require(model.BeginConnectionDrag(*sourceB, PortId{"series.out"}),
        "begin replacement binding");
    const auto replacement = model.CompleteConnectionDrag(*target, PortId{"series.in"});
    Require(replacement.IsValid(), "replacement graph edge binds visual data");
    const auto resourceB = model.InstanceStore().FindDataForNode(*sourceB)->resourceId;
    Require(model.InstanceStore().FindVisual(*target)->dataBinding &&
        model.InstanceStore().FindVisual(*target)->dataBinding->resourceId == resourceB,
        "replacement edge selects source B resource without copying data");

    Require(model.DeleteNode(*sourceB), "delete bound data node");
    Require(model.InstanceStore().FindVisual(*target)->dataBinding &&
        model.InstanceStore().FindVisual(*target)->dataBinding->resourceId == resourceB &&
        !model.InstanceStore().FindData(resourceB),
        "deleted source leaves an explicit unresolved reference for safe preview handling");
}

void TestCloneSelection()
{
    WorkflowCanvasModel model(WorkflowId{"workflow.clone"});
    const auto data = model.CreateNode(WorkflowNodeFactoryKind::Data, {0, 0});
    const auto chart = model.CreateNode(WorkflowNodeFactoryKind::Chart, {240, 0});
    const auto external = model.CreateNode(WorkflowNodeFactoryKind::Chart, {480, 0});
    Require(data && chart && external, "create clone fixtures");
    Require(model.BeginConnectionDrag(*data, PortId{"series.out"}) &&
        model.CompleteConnectionDrag(*chart, PortId{"series.in"}).IsValid(),
        "create internal clone edge");
    Require(model.BeginConnectionDrag(*data, PortId{"series.out"}) &&
        model.CompleteConnectionDrag(*external, PortId{"series.in"}).IsValid(),
        "create external clone edge");

    const auto cloned = model.CloneNodes({*data, *chart}, {24, 24});
    Require(cloned.size() == 2, "clone creates selected nodes only");
    Require(cloned[0] != *data && cloned[1] != *chart,
        "clone assigns fresh node IDs");
    Require(model.InstanceStore().FindDataForNode(cloned[0]) != nullptr,
        "clone owns an independent data resource");
    Require(model.InstanceStore().FindDataForNode(cloned[0])->resourceId !=
        model.InstanceStore().FindDataForNode(*data)->resourceId,
        "clone data resource identity is isolated");
    const auto& connections = model.Runtime().Graph().Connections();
    bool remapped = false, externalCopied = false;
    for (const auto& [id, connection] : connections)
    {
        (void)id;
        if (connection.sourceNodeId == cloned[0] && connection.targetNodeId == cloned[1])
            remapped = true;
        if (connection.sourceNodeId == *data && connection.targetNodeId == cloned[1])
            externalCopied = true;
    }
    Require(remapped, "internal connection is remapped");
    Require(!externalCopied, "external connection is not copied");
    const auto output = model.CreateNode(WorkflowNodeFactoryKind::Output, {700, 0});
    Require(output && model.CloneNodes({*output}, {24, 24}).empty(),
        "output is never duplicated");
}

void TestSectionAndConnectionPresentationStyles()
{
    WorkflowCanvasModel model(WorkflowId{"workflow.presentation.styles"});
    const auto source = model.CreateNode(WorkflowNodeFactoryKind::Data, {0, 20});
    const auto target = model.CreateNode(WorkflowNodeFactoryKind::Chart, {420, 180});
    const auto sectionId = model.CreateSection({-80, -60});
    Require(source && target && sectionId,
        "create Section and connection presentation fixtures");
    const WorkflowSectionStyle defaults = model.Sections().at(*sectionId).style;
    Require(defaults.backgroundColor == WorkflowPresentationColor{31, 35, 42} &&
        Near(defaults.backgroundOpacity, 1.0) &&
        defaults.borderColor == WorkflowPresentationColor{72, 80, 94} &&
        Near(defaults.borderOpacity, 1.0) && Near(defaults.borderWidth, 1.0) &&
        defaults.titleColor == WorkflowPresentationColor{205, 212, 224},
        "legacy Section style defaults preserve the existing appearance");

    const NodeExecutionStatus* sourceStatus = model.Runtime().Status(*source);
    WorkflowSectionStyle transparent = defaults;
    transparent.backgroundOpacity = 0.0;
    Require(model.SetSectionStyle(*sectionId, transparent) &&
        Near(model.Sections().at(*sectionId).style.backgroundOpacity, 0.0),
        "Section fill accepts fully transparent opacity");
    WorkflowSectionStyle opaque = defaults;
    opaque.backgroundOpacity = 1.0;
    Require(model.SetSectionStyle(*sectionId, opaque) &&
        Near(model.Sections().at(*sectionId).style.backgroundOpacity, 1.0),
        "Section fill accepts fully opaque opacity");
    WorkflowSectionStyle styled = defaults;
    styled.backgroundColor = {12, 90, 180};
    styled.backgroundOpacity = 0.3;
    styled.borderColor = {230, 70, 20};
    styled.borderOpacity = 0.6;
    styled.borderWidth = 4.5;
    styled.titleColor = {255, 240, 100};
    Require(model.SetSectionStyle(*sectionId, styled) &&
        model.Sections().at(*sectionId).style == styled,
        "Section background, opacity, border, width, and title color update together");
    Require(model.Runtime().Status(*source) == sourceStatus,
        "Section style does not dirty Workflow runtime state");
    WorkflowSectionStyle invalid = styled;
    invalid.backgroundOpacity = -0.1;
    Require(!model.SetSectionStyle(*sectionId, invalid) &&
        model.Sections().at(*sectionId).style == styled,
        "invalid Section opacity is rejected without partial mutation");
    invalid = styled;
    invalid.borderWidth = WorkflowSectionStyle::kMaximumBorderWidth + 1.0;
    Require(!model.SetSectionStyle(*sectionId, invalid),
        "negative or excessive Section border widths are rejected");

    Require(model.BeginConnectionDrag(*source, PortId{"series.out"}) &&
        model.CompleteConnectionDrag(*target, PortId{"series.in"}).IsValid(),
        "create styled connection");
    const auto& connections = model.Runtime().Graph().Connections();
    Require(connections.size() == 1, "connection fixture has one stable identity");
    const ConnectionId connectionId = connections.begin()->first;
    const WorkflowConnection semantic = connections.begin()->second;
    Require(model.ConnectionStyle(connectionId) == WorkflowConnectionStyle::Curve,
        "legacy connections default to Curve");
    const auto curve = CalculateWorkflowConnectionRoute(
        {0, 0}, {240, 100}, WorkflowConnectionStyle::Curve);
    const auto existingCurve = CalculateWorkflowConnectionBezier({0, 0}, {240, 100});
    Require(curve.pointCount == 4 &&
        std::equal(existingCurve.begin(), existingCurve.end(), curve.points.begin()),
        "Curve style reuses the existing Bezier control-point authority");
    Require(model.SetConnectionStyle(connectionId,
        WorkflowConnectionStyle::Orthogonal) &&
        model.ConnectionStyle(connectionId) == WorkflowConnectionStyle::Orthogonal,
        "per-connection Orthogonal style updates presentation only");
    Require(model.Runtime().Graph().Connections().at(connectionId).sourceNodeId ==
            semantic.sourceNodeId &&
        model.Runtime().Graph().Connections().at(connectionId).targetNodeId ==
            semantic.targetNodeId &&
        model.Runtime().Status(*source) == sourceStatus,
        "connection style preserves endpoints and runtime dirty state");

    const auto forward = CalculateWorkflowConnectionRoute(
        {0, 20}, {300, 140}, WorkflowConnectionStyle::Orthogonal);
    Require(forward.pointCount == 4, "forward Orthogonal route uses one middle channel");
    for (std::size_t index = 1; index < forward.pointCount; ++index)
        Require(Near(forward.points[index - 1].x, forward.points[index].x) ||
            Near(forward.points[index - 1].y, forward.points[index].y),
            "forward Orthogonal route contains no diagonal segment");
    const auto backward = CalculateWorkflowConnectionRoute(
        {300, 140}, {0, 20}, WorkflowConnectionStyle::Orthogonal);
    Require(backward.pointCount == 6 && backward.points[1].x > backward.points[0].x &&
        backward.points[4].x < backward.points[5].x,
        "backward Orthogonal route exits right and enters the left input horizontally");
    for (std::size_t index = 1; index < backward.pointCount; ++index)
        Require(Near(backward.points[index - 1].x, backward.points[index].x) ||
            Near(backward.points[index - 1].y, backward.points[index].y),
            "backward Orthogonal fallback contains no diagonal segment");
    Require(HitTestWorkflowConnectionRoute(forward, {150, 80}, 4.0) &&
        !HitTestWorkflowConnectionRoute(forward, {80, 80}, 4.0) &&
        HitTestWorkflowConnectionRoute(curve, {120, 50}, 20.0),
        "screen-space connection hit testing supports Orthogonal and Curve routes");

    WorkflowExportOptions png;
    png.background = WorkflowExportBackground::Transparent;
    png.showGrid = false;
    const WorkflowExportPlan pngPlan = CalculateWorkflowExportPlan(model, png);
    const WorkflowScene pngScene = BuildTestExportScene(model, pngPlan, png);
    Require(CountCommands(pngScene, WorkflowScenePrimitive::Polyline) == 1 &&
        CountCommands(pngScene, WorkflowScenePrimitive::CubicBezier) == 0,
        "shared WorkflowScene preserves the selected Orthogonal route for PNG");
    WorkflowSceneBuildOptions editorOptions;
    editorOptions.transform = {{0, 0}, {}, 1.0};
    editorOptions.clip = {-1000, -1000, 2000, 2000};
    editorOptions.target = WorkflowPresentationTarget::Editor;
    const std::optional<ConnectionId> selectedConnection = connectionId;
    editorOptions.selectedConnection = &selectedConnection;
    const WorkflowScene selectedScene = BuildWorkflowScene(model, editorOptions);
    const auto selectedRoute = std::find_if(selectedScene.commands.begin(),
        selectedScene.commands.end(), [](const WorkflowSceneCommand& command)
        {
            return command.role == WorkflowSceneRole::Connection;
        });
    const auto exportRoute = std::find_if(pngScene.commands.begin(),
        pngScene.commands.end(), [](const WorkflowSceneCommand& command)
        {
            return command.role == WorkflowSceneRole::Connection;
        });
    Require(selectedRoute != selectedScene.commands.end() &&
        exportRoute != pngScene.commands.end() &&
        selectedRoute->strokeWidth > exportRoute->strokeWidth &&
        selectedRoute->color != exportRoute->color,
        "selected connection highlight is Editor-only and absent from export");
    const auto sectionFill = std::find_if(pngScene.commands.begin(),
        pngScene.commands.end(), [](const WorkflowSceneCommand& command)
        {
            return command.role == WorkflowSceneRole::Section &&
                command.primitive == WorkflowScenePrimitive::FilledRectangle &&
                command.color.red == 12 && command.color.green == 90 &&
                command.color.blue == 180;
        });
    Require(sectionFill != pngScene.commands.end() &&
        Near(sectionFill->color.opacity, 0.3),
        "shared WorkflowScene carries the exact Section fill color and opacity");
    const auto sectionStroke = std::find_if(pngScene.commands.begin(),
        pngScene.commands.end(), [](const WorkflowSceneCommand& command)
        {
            return command.role == WorkflowSceneRole::Section &&
                command.primitive == WorkflowScenePrimitive::StrokedRectangle;
        });
    Require(sectionStroke != pngScene.commands.end() &&
        sectionStroke->color.red == 230 && Near(sectionStroke->color.opacity, 0.6) &&
        Near(sectionStroke->strokeWidth, 4.5),
        "shared WorkflowScene carries Section border color, opacity, and width");

    std::vector<std::uint8_t> pixels;
    Require(RasterizeWorkflowSceneBgra(pngPlan, png, pngScene, pixels),
        "transparent PNG rasterizes styled Section and Orthogonal connection");
    const int bodyX = static_cast<int>(std::lround(
        pngPlan.padding + 300.0));
    const int bodyY = static_cast<int>(std::lround(
        pngPlan.padding + 100.0));
    const std::size_t pixel = (static_cast<std::size_t>(bodyY) *
        pngPlan.raster.width + static_cast<std::size_t>(bodyX)) * 4u;
    Require(pixel + 3 < pixels.size() && pixels[pixel + 3] >= 75 &&
        pixels[pixel + 3] <= 78,
        "transparent PNG preserves 30 percent Section alpha");

    WorkflowExportOptions svg = png;
    svg.format = WorkflowExportFormat::Svg;
    const WorkflowExportPlan svgPlan = CalculateWorkflowExportPlan(model, svg);
    const WorkflowScene svgScene = BuildTestExportScene(model, svgPlan, svg);
    const auto svgRoute = std::find_if(svgScene.commands.begin(),
        svgScene.commands.end(), [](const WorkflowSceneCommand& command)
        {
            return command.role == WorkflowSceneRole::Connection;
        });
    Require(exportRoute != pngScene.commands.end() &&
        svgRoute != svgScene.commands.end() &&
        exportRoute->primitive == svgRoute->primitive &&
        exportRoute->pointCount == svgRoute->pointCount &&
        std::equal(exportRoute->points.begin(),
            exportRoute->points.begin() + exportRoute->pointCount,
            svgRoute->points.begin()),
        "PNG and SVG consume identical shared Orthogonal geometry");
    std::string document;
    Require(BuildWorkflowSvgDocument(svgPlan, svg, svgScene, document) &&
        document.find("fill=\"#0C5AB4\" fill-opacity=\"0.3\"") !=
            std::string::npos &&
        document.find("stroke=\"#E64614\" stroke-width=\"4.5\" stroke-opacity=\"0.6\"") !=
            std::string::npos &&
        document.find("data-role=\"connection\" d=\"M ") != std::string::npos &&
        document.find(" L ") != std::string::npos,
        "transparent SVG preserves Section fill/stroke opacity and vector Orthogonal path");
    Require(model.SetConnectionStyle(connectionId, WorkflowConnectionStyle::Curve) &&
        model.ConnectionStyle(connectionId) == WorkflowConnectionStyle::Curve &&
        model.Disconnect(connectionId) &&
        model.ConnectionStyle(connectionId) == WorkflowConnectionStyle::Curve,
        "switching back and disconnecting clears presentation-only routing state");
}

void TestWorkflowWorkspaceTabs()
{
    WorkflowWorkspaceTabs tabs("Workflow");
    Require(tabs.Tabs().size() == 1 && tabs.IsWorkflowActive() &&
        !tabs.Tabs().front().closable,
        "Workflow workspace has one permanent non-closable tab");

    const NodeId matrix{"matrix.workspace"};
    const NodeId composite{"composite.workspace"};
    const auto matrixTab = tabs.OpenOrActivate(
        matrix, EditorTarget::Matrix, "Matrix A");
    Require(tabs.Tabs().size() == 2 && tabs.ActiveId() == matrixTab &&
        tabs.ActiveTab() && tabs.ActiveTab()->nodeId == matrix,
        "opening an editor creates and activates a stable NodeId tab");
    Require(tabs.OpenOrActivate(matrix, EditorTarget::Matrix, "Matrix A") ==
        matrixTab && tabs.Tabs().size() == 2,
        "duplicate open activates the existing node/page tab");

    const auto compositeTab = tabs.OpenOrActivate(
        composite, EditorTarget::Composite, "Composite A");
    Require(tabs.Tabs().size() == 3 && tabs.ActiveId() == compositeTab,
        "different node/page opens a distinct editor tab");
    Require(tabs.ActivateNext() && tabs.IsWorkflowActive() &&
        tabs.ActivateNext(true) && tabs.ActiveId() == compositeTab,
        "next and previous tab traversal wraps deterministically");
    Require(!tabs.Close(WorkflowWorkspaceTabs::kWorkflowTabId),
        "permanent Workflow tab cannot be closed");

    Require(tabs.RenameNode(matrix, "Renamed Matrix") == 1 &&
        tabs.Tabs()[1].title == "Renamed Matrix",
        "node rename updates matching tab title without changing identity");
    Require(tabs.RemoveNode(composite) == 1 && tabs.Tabs().size() == 2 &&
        tabs.ActiveId() == matrixTab,
        "node deletion closes matching tab and selects a live replacement");
    Require(tabs.Close(matrixTab) && tabs.IsWorkflowActive() &&
        tabs.Tabs().size() == 1,
        "closing the active editor returns to the Workflow tab");

    const auto reopened = tabs.OpenOrActivate(
        matrix, EditorTarget::Matrix, "Renamed Matrix");
    Require(reopened != matrixTab && tabs.ActiveId() == reopened,
        "closed editor tab can be safely reopened with a new tab identity");

    WorkflowWorkspaceTabs pageKinds("Workflow");
    const auto matrixPage = pageKinds.OpenOrActivate(
        matrix, EditorTarget::Matrix, "Matrix");
    const auto stylePage = pageKinds.OpenOrActivate(
        matrix, EditorTarget::Style, "Style");
    Require(matrixPage != stylePage && pageKinds.Tabs().size() == 3,
        "workspace tab identity includes both stable NodeId and page kind");

    const NodeId function{"function.workspace"};
    const auto functionPage = pageKinds.OpenOrActivate(
        function, EditorTarget::Function, "Function");
    Require(functionPage != stylePage && pageKinds.ActiveTab() &&
        pageKinds.ActiveTab()->nodeId == function &&
        IsWorkflowProjectionEditorTarget(EditorTarget::Function),
        "Function uses the same hosted projection tab lifecycle as Chart and Style");

    const NodeId transition{"transition.workspace"};
    const auto transitionPage = pageKinds.OpenOrActivate(
        transition, EditorTarget::Transition, "Transition");
    Require(transitionPage != functionPage && pageKinds.ActiveTab() &&
        pageKinds.ActiveTab()->nodeId == transition &&
        IsWorkflowProjectionEditorTarget(EditorTarget::Transition),
        "Transition uses the shared hosted projection tab allowlist");
    Require(pageKinds.Close(transitionPage) &&
        pageKinds.OpenOrActivate(transition, EditorTarget::Transition,
            "Transition") != transitionPage,
        "Transition hosted tab closes and reopens with a live tab identity");

    WorkflowCanvasModel canvas(WorkflowId{"workflow.workspace.tabs"});
    canvas.Viewport().SetView({321.0, -87.0}, 1.75);
    const auto panBefore = canvas.Viewport().Pan();
    const auto zoomBefore = canvas.Viewport().Zoom();
    Require(pageKinds.Activate(matrixPage) &&
        pageKinds.Activate(WorkflowWorkspaceTabs::kWorkflowTabId) &&
        Near(canvas.Viewport().Pan().x, panBefore.x) &&
        Near(canvas.Viewport().Pan().y, panBefore.y) &&
        Near(canvas.Viewport().Zoom(), zoomBefore),
        "editor tab switching preserves Workflow canvas pan and zoom state");
}

WorkflowEditorContext PageContext(const WorkflowId& workflowId,
    const NodeId& nodeId, NodeKind kind, EditorTarget target,
    std::optional<ResourceId> resource = std::nullopt)
{
    WorkflowEditorContext context;
    context.workflowId = workflowId;
    context.activeNodeId = nodeId;
    context.activeNodeKind = kind;
    context.activeResourceId = std::move(resource);
    context.editorTarget = target;
    context.status = EditorContextStatus::Active;
    return context;
}

void TestWorkflowProjectionPages()
{
    const auto wideLayout = CalculateProjectionPageLayout(1920, 96);
    const auto minimumLayout = CalculateProjectionPageLayout(420, 96);
    const auto highDpiLayout = CalculateProjectionPageLayout(1920, 144);
    Require(wideLayout.contentWidth == 1920 - wideLayout.pageMargin * 2 &&
        wideLayout.propertyControlWidth <= 360 &&
        wideLayout.numericControlWidth <= 168,
        "wide Workflow pages use the workspace while property controls remain readable");
    Require(minimumLayout.contentWidth <= 420 - minimumLayout.pageMargin * 2 &&
        minimumLayout.labelWidth + 14 + minimumLayout.propertyControlWidth <=
            minimumLayout.contentWidth,
        "minimum Workflow page width keeps label and control columns in bounds");
    Require(highDpiLayout.contentWidth == 1920 - highDpiLayout.pageMargin * 2 &&
        highDpiLayout.pageMargin == 36 && highDpiLayout.labelWidth <= 252,
        "shared Workflow projection layout scales its logical width contract by DPI");
    const auto responsiveWide = CalculateProjectionResponsiveLayout(1400, 96);
    const auto responsiveMedium = CalculateProjectionResponsiveLayout(900, 96);
    const auto responsiveNarrow = CalculateProjectionResponsiveLayout(620, 96);
    const auto responsiveHighDpi = CalculateProjectionResponsiveLayout(2100, 144);
    Require(responsiveWide.wide && responsiveWide.propertyGroupColumns == 2 &&
        responsiveMedium.previewBesideProperties &&
        responsiveMedium.propertyGroupColumns == 1 &&
        !responsiveNarrow.previewBesideProperties &&
        responsiveWide.propertiesWidth + responsiveWide.columnGap +
            responsiveWide.previewWidth == 1400,
        "projection pages expose deterministic Wide, Medium and Narrow tiers");
    Require(responsiveHighDpi.wide && responsiveHighDpi.propertyGroupColumns == 2 &&
        responsiveHighDpi.columnGap == responsiveWide.columnGap * 3 / 2 &&
        responsiveHighDpi.previewHeight == responsiveWide.previewHeight * 3 / 2,
        "responsive projection geometry preserves its logical contract at high DPI");

    const auto chartSpatial = CalculateProjectionSpatialLayout(
        1400, 520, 900, false, false, 96);
    const auto styleSpatial = CalculateProjectionSpatialLayout(
        1400, 680, 900, false, false, 96);
    const auto analysisSpatial = CalculateProjectionSpatialLayout(
        1400, 460, 900, false, false, 96);
    const auto animationSpatial = CalculateProjectionSpatialLayout(
        1400, 440, 1000, true, true, 96);
    const auto mediumSpatial = CalculateProjectionSpatialLayout(
        900, 680, 900, false, false, 96);
    const auto narrowSpatial = CalculateProjectionSpatialLayout(
        620, 680, 1100, false, false, 96);
    const auto highDpiSpatial = CalculateProjectionSpatialLayout(
        2100, 780, 1350, true, true, 144);
    const auto noOverlap = [](const ProjectionSpatialRect& a,
        const ProjectionSpatialRect& b)
    {
        return a.Right() <= b.x || b.Right() <= a.x ||
            a.Bottom() <= b.y || b.Bottom() <= a.y;
    };
    for (const auto& layout : {chartSpatial, styleSpatial, analysisSpatial})
        Require(layout.properties.width > 0 && layout.preview.width > 0 &&
            layout.preview.height >= 300 &&
            noOverlap(layout.properties, layout.preview),
            "wide visual pages reserve non-overlapping Properties and Preview regions");
    Require(mediumSpatial.tier ==
            ProjectionResponsiveLayoutContract::Tier::Medium &&
        noOverlap(mediumSpatial.properties, mediumSpatial.preview) &&
        narrowSpatial.tier ==
            ProjectionResponsiveLayoutContract::Tier::Narrow &&
        narrowSpatial.preview.y >= narrowSpatial.properties.Bottom(),
        "Medium remains side-by-side and Narrow stacks Preview after Properties");
    Require(animationSpatial.progress.width == 1400 &&
        animationSpatial.editorSurface.width == 1400 &&
        animationSpatial.editorSurface.y >= animationSpatial.progress.Bottom() &&
        noOverlap(animationSpatial.preview, animationSpatial.editorSurface) &&
        animationSpatial.editorSurface.height >= 150 &&
        animationSpatial.editorSurface.height <= 220 &&
        highDpiSpatial.editorSurface.height >= 225 &&
        highDpiSpatial.editorSurface.height <= 330,
        "Animation reserves a full-width but compact Preview Position and Curve Editor surface");
    const auto roundTripNarrow = CalculateProjectionSpatialLayout(
        620, 520, 1000, true, true, 96);
    const auto roundTripWide = CalculateProjectionSpatialLayout(
        1400, 520, 1000, true, true, 96);
    Require(roundTripNarrow.preview.y >= roundTripNarrow.properties.Bottom() &&
        roundTripWide.preview.y == roundTripWide.properties.y &&
        roundTripWide.editorSurface.width == 1400,
        "wide to narrow to wide responsive geometry is deterministic");

    for (const auto& spatial : {chartSpatial, mediumSpatial, narrowSpatial,
        highDpiSpatial})
    {
        const PreviewRect contentPreview{spatial.preview.x,
            spatial.preview.y + 480, spatial.preview.width,
            spatial.preview.height};
        const auto initialPreview = BuildHostedPreviewGeometry(contentPreview, 0);
        const auto scrolledPreview = BuildHostedPreviewGeometry(contentPreview, 240);
        const auto restoredPreview = BuildHostedPreviewGeometry(contentPreview, 0);
        Require(initialPreview.IsValid() && scrolledPreview.IsValid() &&
            scrolledPreview.viewport.y == contentPreview.y - 240 &&
            scrolledPreview.client.x == 0 && scrolledPreview.client.y == 0 &&
            scrolledPreview.client.width == contentPreview.width &&
            scrolledPreview.client.height == contentPreview.height &&
            restoredPreview.viewport.y == initialPreview.viewport.y,
            "Wide, Medium, Narrow and DPI Preview geometry keeps scroll in the parent viewport and child rendering local");
    }

    WorkspaceUI::SemanticToggleState meanToggle{false, true};
    WorkspaceUI::SemanticToggleState disabledToggle{true, false};
    Require(WorkspaceUI::ActivateSemanticToggle(meanToggle) && meanToggle.value &&
        WorkspaceUI::ActivateSemanticToggle(meanToggle) && !meanToggle.value,
        "typed semantic toggles support pointer and keyboard activation round-trip");
    Require(!WorkspaceUI::ActivateSemanticToggle(disabledToggle) &&
        disabledToggle.value,
        "disabled semantic toggle cannot mutate its typed draft value");
    std::wstring backgroundPath = L"original.png";
    int backgroundEnabled = 0;
    Require(!WorkspaceUI::ApplyBackgroundImageSelection(backgroundPath,
            backgroundEnabled, L"replacement.png", false) &&
        backgroundPath == L"original.png" && backgroundEnabled == 0,
        "cancelled Background picker preserves typed draft state");
    Require(WorkspaceUI::ApplyBackgroundImageSelection(backgroundPath,
            backgroundEnabled, L"replacement.png", true) &&
        backgroundPath == L"replacement.png" && backgroundEnabled == 1,
        "accepted Background picker updates the typed draft path and enable state");
    std::array<WorkspaceUI::SemanticToggleState, 7> projectionToggles{{
        {false, true}, // Statistical Mean
        {false, true}, // Statistical Deviation
        {false, true}, // Regression
        {false, true}, // Animation Enabled
        {false, true}, // Axis visibility
        {false, true}, // Heatmap label
        {false, true}  // Background Image
    }};
    Require(std::all_of(projectionToggles.begin(), projectionToggles.end(),
        [](auto& toggle)
        {
            return WorkspaceUI::ActivateSemanticToggle(toggle) && toggle.value;
        }),
        "all shared Statistical/Animation/Axis/Heatmap/Background toggles use typed activation");
    Require(WorkspaceUI::CanvasOwnsMiddleGesture(true, true) &&
        !WorkspaceUI::CanvasOwnsMiddleGesture(false, true) &&
        !WorkspaceUI::CanvasOwnsMiddleGesture(true, false),
        "middle-button pan belongs only to the active Workflow canvas");
    Require(Near(ProjectionPreviewTime(0), 0.0) &&
        Near(ProjectionPreviewTime(50), 0.5) &&
        Near(ProjectionPreviewTime(100), 1.0) &&
        ClampProjectionPreviewPosition(-1) == 0 &&
        ClampProjectionPreviewPosition(101) == 100,
        "Workflow Preview Position is a bounded editor-local 0-100 time source");

    const WorkflowId workflowId{"workflow.projection.pages"};
    WorkflowCanvasModel canvas(workflowId);
    const auto data = canvas.CreateNode(WorkflowNodeFactoryKind::Data, {0, 0});
    const auto chart = canvas.CreateNode(WorkflowNodeFactoryKind::Chart, {200, 0});
    const auto style = canvas.CreateNode(WorkflowNodeFactoryKind::Style, {400, 0});
    const auto analysis = canvas.CreateNode(
        WorkflowNodeFactoryKind::StatisticalAnalysis, {500, 0});
    const auto animation = canvas.CreateNode(WorkflowNodeFactoryKind::Animation,
        {600, 0});
    Require(data && chart && style && analysis && animation,
        "projection fixture creates Data/Chart/Style/Analysis/Animation nodes");
    auto& runtime = canvas.Runtime();
    Require(runtime.AddConnection({ConnectionId{"projection.data.chart"},
        *data, kDataSeriesOutputPortId, *chart, kChartSeriesInputPortId}).IsValid(),
        "projection fixture connects Data to Chart");
    Require(runtime.AddConnection({ConnectionId{"projection.chart.analysis"},
        *chart, kVisualOutputPortId, *analysis,
        kVisualModifierInputPortId}).IsValid(),
        "projection fixture connects Chart to Analysis");
    Require(runtime.AddConnection({ConnectionId{"projection.analysis.style"},
        *analysis, kVisualModifierOutputPortId, *style,
        kVisualModifierInputPortId}).IsValid() &&
        runtime.AddConnection({ConnectionId{"projection.style.animation"},
        *style, kVisualModifierOutputPortId, *animation,
        kVisualModifierInputPortId}).IsValid(),
        "projection fixture connects Analysis through Style to Animation");

    const auto* dataState = canvas.InstanceStore().FindDataForNode(*data);
    Require(dataState != nullptr, "Data projection resolves canonical Data state");
    const auto dataPage = BuildWorkflowProjectionPageModel(
        PageContext(workflowId, *data, NodeKind::Data, EditorTarget::Data,
            dataState->resourceId), canvas.InstanceStore(), runtime.Graph());
    Require(dataPage.CanMutate() &&
        HasProjectionControlGroup(dataPage.controls,
            ProjectionControlGroup::DataValues),
        "Data node resolves a native Data page bound to existing data authority");

    const auto chartPage = BuildWorkflowProjectionPageModel(
        PageContext(workflowId, *chart, NodeKind::Chart, EditorTarget::Chart),
        canvas.InstanceStore(), runtime.Graph());
    Require(chartPage.CanMutate() && chartPage.canonicalVisualOwner == chart &&
        chartPage.relatedDataNode == data &&
        HasProjectionControlGroup(chartPage.controls,
            ProjectionControlGroup::ChartType),
        "Chart page resolves VisualNodeState::chart and its Data navigation");

    const auto stylePage = BuildWorkflowProjectionPageModel(
        PageContext(workflowId, *style, NodeKind::Style, EditorTarget::Style),
        canvas.InstanceStore(), runtime.Graph());
    const auto animationPage = BuildWorkflowProjectionPageModel(
        PageContext(workflowId, *animation, NodeKind::Animation,
            EditorTarget::Animation), canvas.InstanceStore(), runtime.Graph());
    const auto analysisPage = BuildWorkflowProjectionPageModel(
        PageContext(workflowId, *analysis, NodeKind::Statistics,
            EditorTarget::Analysis), canvas.InstanceStore(), runtime.Graph());
    Require(stylePage.CanMutate() && stylePage.canonicalVisualOwner == chart &&
        analysisPage.CanMutate() && analysisPage.canonicalVisualOwner == chart &&
        animationPage.CanMutate() &&
        animationPage.canonicalVisualOwner == chart &&
        animationPage.previousModifierNode == style,
        "Style and Animation pages share resolver-selected canonical Visual owner");
    Require(canvas.InstanceStore().FindVisual(*style) == nullptr &&
        canvas.InstanceStore().FindVisual(*analysis) == nullptr &&
        canvas.InstanceStore().FindVisual(*animation) == nullptr &&
        canvas.InstanceStore().VisualCount() == 1,
        "modifier projection pages create no duplicate canonical visual state");

    const VisualNodeState* canonicalVisual =
        canvas.InstanceStore().FindVisual(*chart);
    Require(canonicalVisual != nullptr,
        "projection fixture exposes one canonical VisualNodeState");
    AnimationInstanceState customAnimation = canonicalVisual->animation;
    customAnimation.curve = DefaultAnimationCurve();
    customAnimation.curve.nodes[0].outDx = 0.16f;
    customAnimation.curve.nodes[0].outDy = 0.02f;
    customAnimation.curve.nodes[1].inDx = -0.22f;
    customAnimation.curve.nodes[1].inDy = -0.62f;
    Require(IsValidAnimationCurve(customAnimation.curve) &&
        canvas.InstanceStore().SetAnimationState(*chart, customAnimation) ==
            InstanceStateError::None,
        "Workflow curve edits update the existing canonical animation authority");
    const VisualNodeState* curveOwner = canvas.InstanceStore().FindVisual(*chart);
    Require(curveOwner && IsValidAnimationCurve(curveOwner->animation.curve) &&
        Near(EvaluateAnimationCurve(curveOwner->animation.curve, 0.5f),
            EvaluateAnimationCurve(customAnimation.curve, 0.5f)) &&
        canvas.InstanceStore().FindVisual(*animation) == nullptr,
        "Workflow curve preview and persisted animation share one curve representation");

    WorkflowCanvasModel missing(WorkflowId{"workflow.projection.missing"});
    const auto disconnectedStyle = missing.CreateNode(
        WorkflowNodeFactoryKind::Style, {0, 0});
    const auto disconnectedAnimation = missing.CreateNode(
        WorkflowNodeFactoryKind::Animation, {200, 0});
    const auto missingStylePage = BuildWorkflowProjectionPageModel(
        PageContext(WorkflowId{"workflow.projection.missing"}, *disconnectedStyle,
            NodeKind::Style, EditorTarget::Style), missing.InstanceStore(),
        missing.Runtime().Graph());
    const auto missingAnimationPage = BuildWorkflowProjectionPageModel(
        PageContext(WorkflowId{"workflow.projection.missing"},
            *disconnectedAnimation, NodeKind::Animation,
            EditorTarget::Animation), missing.InstanceStore(),
        missing.Runtime().Graph());
    Require(missingStylePage.status == ProjectionPageStatus::Missing &&
        missingAnimationPage.status == ProjectionPageStatus::Missing &&
        !missingStylePage.CanMutate() && !missingAnimationPage.CanMutate(),
        "disconnected modifier pages fail closed without mutation authority");

    WorkflowGraph ambiguousGraph;
    WorkflowInstanceStore ambiguousStore;
    const NodeId ownerA{"ambiguous.chart.a"};
    const NodeId ownerB{"ambiguous.chart.b"};
    const NodeId ambiguousStyle{"ambiguous.style"};
    for (const NodeId& owner : {ownerA, ownerB})
    {
        WorkflowNode node(owner, "chart", "Chart", owner.Value());
        Require(node.AddPort({kVisualOutputPortId, owner, PortDirection::Output,
            ValueType::VisualOutput, false, ConnectionCardinality::Multiple}) &&
            ambiguousGraph.AddNode(std::move(node)) == NodeAddError::None &&
            ambiguousStore.RegisterVisualNode(owner) == InstanceStateError::None,
            "ambiguous fixture registers canonical chart owner");
    }
    WorkflowNode modifier(ambiguousStyle, "style", "Style", "Ambiguous Style");
    Require(modifier.AddPort({kVisualModifierInputPortId, ambiguousStyle,
        PortDirection::Input, ValueType::VisualOutput, true,
        ConnectionCardinality::Multiple}) &&
        modifier.AddPort({kVisualModifierOutputPortId, ambiguousStyle,
        PortDirection::Output, ValueType::VisualOutput, false,
        ConnectionCardinality::Multiple}) &&
        ambiguousGraph.AddNode(std::move(modifier)) == NodeAddError::None,
        "ambiguous fixture registers multi-input modifier");
    Require(ambiguousGraph.AddConnection({ConnectionId{"ambiguous.a"}, ownerA,
        kVisualOutputPortId, ambiguousStyle, kVisualModifierInputPortId}).IsValid() &&
        ambiguousGraph.AddConnection({ConnectionId{"ambiguous.b"}, ownerB,
        kVisualOutputPortId, ambiguousStyle, kVisualModifierInputPortId}).IsValid(),
        "ambiguous fixture connects two visual owners");
    const auto multiPage = BuildWorkflowProjectionPageModel(
        PageContext(workflowId, ambiguousStyle, NodeKind::Style,
            EditorTarget::Style), ambiguousStore, ambiguousGraph);
    Require(multiPage.CanMutate() && !multiPage.canonicalVisualOwner &&
        multiPage.canonicalVisualTargets == std::vector<NodeId>{ownerA, ownerB},
        "multiple legal Style inputs resolve a deterministic target set");

    WorkflowGraph trueAmbiguousGraph;
    for (const NodeId& owner : {ownerA, ownerB})
    {
        WorkflowNode node(owner, "chart", "Chart", owner.Value());
        Require(node.AddPort({kVisualOutputPortId, owner, PortDirection::Output,
            ValueType::VisualOutput, false, ConnectionCardinality::Multiple}) &&
            trueAmbiguousGraph.AddNode(std::move(node)) == NodeAddError::None,
            "true ambiguous fixture registers visual owner");
    }
    const NodeId ambiguousStatistics{"ambiguous.statistics"};
    WorkflowNode statistics(ambiguousStatistics, "statistics", "Statistics",
        "Ambiguous Statistics");
    Require(statistics.AddPort({kVisualModifierInputPortId, ambiguousStatistics,
        PortDirection::Input, ValueType::VisualOutput, true,
        ConnectionCardinality::Multiple}) &&
        statistics.AddPort({kVisualModifierOutputPortId, ambiguousStatistics,
        PortDirection::Output, ValueType::VisualOutput, false,
        ConnectionCardinality::Multiple}) &&
        trueAmbiguousGraph.AddNode(std::move(statistics)) == NodeAddError::None,
        "true ambiguous fixture registers deliberately malformed Statistical input");
    Require(trueAmbiguousGraph.AddConnection({ConnectionId{"statistics.a"},
        ownerA, kVisualOutputPortId, ambiguousStatistics,
        kVisualModifierInputPortId}).IsValid() &&
        trueAmbiguousGraph.AddConnection({ConnectionId{"statistics.b"},
        ownerB, kVisualOutputPortId, ambiguousStatistics,
        kVisualModifierInputPortId}).IsValid(),
        "true ambiguous fixture connects two Statistical owners");
    Require(ResolveVisualTargetSet(trueAmbiguousGraph,
        ambiguousStatistics).status == VisualProjectionResolutionStatus::Ambiguous,
        "Statistical Analysis preserves single-target ambiguous failure semantics");

    WorkflowCanvasModel cycle(WorkflowId{"workflow.projection.cycle"});
    const auto cycleStyle = cycle.CreateNode(WorkflowNodeFactoryKind::Style, {0, 0});
    const auto cycleAnimation = cycle.CreateNode(
        WorkflowNodeFactoryKind::Animation, {200, 0});
    Require(cycle.Runtime().AddConnection({ConnectionId{"cycle.style.animation"},
        *cycleStyle, kVisualModifierOutputPortId, *cycleAnimation,
        kVisualModifierInputPortId}).IsValid() &&
        cycle.Runtime().AddConnection({ConnectionId{"cycle.animation.style"},
        *cycleAnimation, kVisualModifierOutputPortId, *cycleStyle,
        kVisualModifierInputPortId}).IsValid(), "projection cycle fixture connects");
    const auto cyclePage = BuildWorkflowProjectionPageModel(
        PageContext(WorkflowId{"workflow.projection.cycle"}, *cycleStyle,
            NodeKind::Style, EditorTarget::Style), cycle.InstanceStore(),
        cycle.Runtime().Graph());
    Require(cyclePage.status == ProjectionPageStatus::Cycle &&
        !cyclePage.CanMutate(), "cycle projection page fails closed");

    const auto barChart = ProjectionControlsFor(EditorTarget::Chart, ChartType::Bar);
    const auto lineStyle = ProjectionControlsFor(EditorTarget::Style, ChartType::Line);
    const auto pieStyle = ProjectionControlsFor(EditorTarget::Style, ChartType::Polar);
    const auto lineAnimation = ProjectionControlsFor(
        EditorTarget::Animation, ChartType::Line);
    const auto lineAnalysis = ProjectionControlsFor(
        EditorTarget::Analysis, ChartType::Line);
    const auto scatterAnalysis = ProjectionControlsFor(
        EditorTarget::Analysis, ChartType::Scatter);
    Require(HasProjectionControlGroup(barChart,
            ProjectionControlGroup::CartesianStructure) &&
        HasProjectionControlGroup(lineStyle,
            ProjectionControlGroup::LineAppearance) &&
        HasProjectionControlGroup(lineStyle,
            ProjectionControlGroup::MarkerAppearance) &&
        !HasProjectionControlGroup(pieStyle,
            ProjectionControlGroup::LineAppearance) &&
        HasProjectionControlGroup(lineAnimation,
            ProjectionControlGroup::AnimationReveal) &&
        HasProjectionControlGroup(lineAnimation,
            ProjectionControlGroup::AnimationGrow),
        "Bar/Line/Pie page models expose only context-relevant control groups");
    Require(HasProjectionControlGroup(lineAnalysis,
            ProjectionControlGroup::AnalysisMean) &&
        HasProjectionControlGroup(lineAnalysis,
            ProjectionControlGroup::AnalysisDeviation) &&
        HasProjectionControlGroup(scatterAnalysis,
            ProjectionControlGroup::AnalysisRegression) &&
        HasProjectionControlGroup(scatterAnalysis,
            ProjectionControlGroup::AnalysisOutlier),
        "Analysis page exposes only chart-applicable statistical capabilities");

    const auto barStyle = ProjectionControlsFor(EditorTarget::Style,
        ChartType::Bar);
    const auto scatterStyle = ProjectionControlsFor(EditorTarget::Style,
        ChartType::Scatter);
    const auto boxStyle = ProjectionControlsFor(EditorTarget::Style,
        ChartType::BoxPlot);
    const auto heatmapStyle = ProjectionControlsFor(EditorTarget::Style,
        ChartType::Heatmap);
    Require(HasProjectionControlGroup(barStyle,
            ProjectionControlGroup::BarAppearance) &&
        HasProjectionControlGroup(barStyle,
            ProjectionControlGroup::AxisLabels) &&
        HasProjectionControlGroup(scatterStyle,
            ProjectionControlGroup::MarkerAppearance) &&
        !HasProjectionControlGroup(scatterStyle,
            ProjectionControlGroup::LineAppearance) &&
        HasProjectionControlGroup(boxStyle,
            ProjectionControlGroup::BoxPlotAppearance) &&
        HasProjectionControlGroup(heatmapStyle,
            ProjectionControlGroup::HeatmapAppearance),
        "Style projection exposes pure chart-context groups without unrelated controls");

    Require(DefaultEditorTarget(NodeKind::Data) == EditorTarget::Data &&
        DefaultEditorTarget(NodeKind::Chart) == EditorTarget::Chart &&
        DefaultEditorTarget(NodeKind::Style) == EditorTarget::Style &&
        DefaultEditorTarget(NodeKind::Animation) == EditorTarget::Animation &&
        DefaultEditorTarget(NodeKind::Statistics) == EditorTarget::Analysis,
        "native projection page identity includes the Analysis modifier");
}

void TestWorkflowLegacyMigrationAndNodeLibrary()
{
    NodeLibraryState library;
    const auto dataKinds = NodeKindsForLibraryCategory(
        NodeLibraryCategory::Data);
    const auto visualKinds = NodeKindsForLibraryCategory(
        NodeLibraryCategory::Visualization);
    const auto analysisKinds = NodeKindsForLibraryCategory(
        NodeLibraryCategory::Analysis);
    Require(dataKinds == std::vector<WorkflowNodeFactoryKind>{
            WorkflowNodeFactoryKind::Data,
            WorkflowNodeFactoryKind::MatrixSource,
            WorkflowNodeFactoryKind::MatrixOperation} &&
        visualKinds == std::vector<WorkflowNodeFactoryKind>{
            WorkflowNodeFactoryKind::Chart,
            WorkflowNodeFactoryKind::Function,
            WorkflowNodeFactoryKind::Heatmap} &&
        analysisKinds == std::vector<WorkflowNodeFactoryKind>{
            WorkflowNodeFactoryKind::StatisticalAnalysis},
        "Node Library exposes one semantic Statistical Analysis modifier");

    const auto full = CalculateNodeLibraryLayout(180, 96, library, 9999);
    Require(full.maximumScroll > 0 &&
        full.scrollOffset == full.maximumScroll,
        "small Node Library viewport clamps a real scroll range");
    bool foundVisible = false;
    bool foundClipped = false;
    for (const auto& row : full.rows)
        (NodeLibraryRowIntersectsViewport(row, full) ? foundVisible :
            foundClipped) = true;
    Require(foundVisible && foundClipped,
        "pure viewport intersection separates presented and clipped rows");
    const auto highDpi = CalculateNodeLibraryLayout(270, 144, library, 0);
    Require(!highDpi.rows.empty() && highDpi.rows.front().height == 42,
        "Node Library row geometry scales deterministically with DPI");
    const std::size_t beforeCollapse = full.rows.size();
    ToggleNodeLibraryCategory(library, NodeLibraryCategory::Data);
    Require(library.expansionProgress[
        NodeLibraryCategoryIndex(NodeLibraryCategory::Data)] == 1.0,
        "category transition changes presentation target without mutating immediately");
    Require(AdvanceNodeLibraryTransitions(library, 75),
        "mid-transition remains active");
    const auto midCollapse = CalculateNodeLibraryLayout(180, 96, library, 0);
    Require(midCollapse.contentHeight < full.contentHeight &&
        midCollapse.contentHeight > 0,
        "ease-out collapse produces bounded intermediate content height");
    Require(!AdvanceNodeLibraryTransitions(library, 75),
        "150 ms transition reaches its target deterministically");
    const auto collapsed = CalculateNodeLibraryLayout(180, 96, library, 0);
    Require(collapsed.rows.size() + dataKinds.size() == beforeCollapse &&
        !library.expanded[NodeLibraryCategoryIndex(NodeLibraryCategory::Data)],
        "category collapse persists in window-session state and removes only its nodes");
    auto rapid = library;
    BeginNodeLibraryCategoryTransition(rapid, NodeLibraryCategory::Data, true);
    (void)AdvanceNodeLibraryTransitions(rapid, 150);
    int requested = 0;
    for (int index = 0; index < 200; ++index)
    {
        requested += 37;
        const auto layout = CalculateNodeLibraryLayout(120, 96, rapid, requested);
        requested = layout.scrollOffset;
        Require(requested >= 0 && requested <= layout.maximumScroll,
            "rapid wheel model updates remain clamped without changing node state");
    }
    const auto resized = CalculateNodeLibraryLayout(2000, 96, rapid, requested);
    Require(resized.scrollOffset == 0 && resized.maximumScroll == 0,
        "resize re-clamps an obsolete scroll offset");
    for (int iteration = 0; iteration < 20; ++iteration)
    {
        ToggleNodeLibraryCategory(rapid, NodeLibraryCategory::Visualization);
        (void)AdvanceNodeLibraryTransitions(rapid, 8);
        ToggleNodeLibraryCategory(rapid, NodeLibraryCategory::Visualization);
        (void)AdvanceNodeLibraryTransitions(rapid, 8);
        const auto intermediate = CalculateNodeLibraryLayout(180, 96, rapid, 0);
        std::vector<int> visibleIds;
        for (const auto& row : intermediate.rows)
            if (NodeLibraryRowIntersectsViewport(row, intermediate))
            {
                const int identity = row.categoryHeader
                    ? 1000 + static_cast<int>(row.category)
                    : static_cast<int>(row.nodeKind);
                Require(std::find(visibleIds.begin(), visibleIds.end(), identity) ==
                    visibleIds.end(),
                    "rapid category transition never produces duplicate visible rows");
                visibleIds.push_back(identity);
            }
    }

    const auto distributionChart = ProjectionControlsFor(EditorTarget::Chart,
        ChartType::NormalDistribution);
    const auto distributionStyle = ProjectionControlsFor(EditorTarget::Style,
        ChartType::NormalDistribution);
    Require(HasProjectionControlGroup(distributionChart,
            ProjectionControlGroup::DistributionStructure) &&
        HasProjectionControlGroup(distributionStyle,
            ProjectionControlGroup::FillAppearance) &&
        !HasProjectionControlGroup(distributionStyle,
            ProjectionControlGroup::MarkerAppearance),
        "Distribution projection exposes only its existing contextual structure/style groups");

    for (const std::uint32_t color : {0x00ff0000u, 0x0000ff00u,
        0x000000ffu, 0x003769b9u})
        Require(WorkspaceUI::TypedRgbFromColorRef(
            WorkspaceUI::ColorRefFromTypedRgb(color)) == color,
            "typed 0xRRGGBB color round-trips through Win32 COLORREF");
    Require(WorkspaceUI::ResolveSemanticColor(
            WorkspaceUI::SemanticColor::NormalText) == WorkspaceUI::Text &&
        WorkspaceUI::ResolveSemanticColor(
            WorkspaceUI::SemanticColor::DisabledText) ==
            WorkspaceUI::DisabledText &&
        WorkspaceUI::DisabledText != WorkspaceUI::Text &&
        WorkspaceUI::ResolveSemanticColor(
            WorkspaceUI::SemanticColor::ControlBackground) ==
            WorkspaceUI::Input &&
        WorkspaceUI::ResolveSemanticColor(
            WorkspaceUI::SemanticColor::Selected) == WorkspaceUI::Selected,
        "Workflow controls share one readable semantic dark-theme palette");

    WorkflowCanvasModel model(WorkflowId{"workflow.animation.enabled"});
    const auto chart = model.CreateNode(WorkflowNodeFactoryKind::Chart, {0, 0});
    Require(chart.has_value(), "animation round-trip fixture creates visual owner");
    AnimationInstanceState animation;
    animation.enabled = true;
    Require(model.InstanceStore().SetAnimationState(*chart, animation) ==
            InstanceStateError::None &&
        model.InstanceStore().FindVisual(*chart)->animation.enabled,
        "Animation Enabled true commits through canonical visual state");
    animation.enabled = false;
    Require(model.InstanceStore().SetAnimationState(*chart, animation) ==
            InstanceStateError::None &&
        !model.InstanceStore().FindVisual(*chart)->animation.enabled,
        "Animation Enabled false round-trips through the same canonical state");
}

void TestMultiTargetVisualModifiers()
{
    WorkflowCanvasModel model(WorkflowId{"workflow.multi.target"});
    const auto chartA = model.CreateNode(WorkflowNodeFactoryKind::Chart, {0, 0});
    const auto chartB = model.CreateNode(WorkflowNodeFactoryKind::Chart, {0, 120});
    const auto chartC = model.CreateNode(WorkflowNodeFactoryKind::Chart, {0, 240});
    const auto style = model.CreateNode(WorkflowNodeFactoryKind::Style, {300, 80});
    const auto animation = model.CreateNode(WorkflowNodeFactoryKind::Animation,
        {600, 80});
    const auto statistics = model.CreateNode(
        WorkflowNodeFactoryKind::StatisticalAnalysis, {300, 300});
    Require(chartA && chartB && chartC && style && animation && statistics,
        "multi-target fixture creates visual owners and modifiers");
    const auto* styleNode = model.Runtime().Graph().FindNode(*style);
    const auto* animationNode = model.Runtime().Graph().FindNode(*animation);
    const auto* statisticsNode = model.Runtime().Graph().FindNode(*statistics);
    Require(styleNode->FindPort(kVisualModifierInputPortId)->cardinality ==
            ConnectionCardinality::Multiple &&
        animationNode->FindPort(kVisualModifierInputPortId)->cardinality ==
            ConnectionCardinality::Multiple &&
        statisticsNode->FindPort(kVisualModifierInputPortId)->cardinality ==
            ConnectionCardinality::Single,
        "only Style and Animation opt into explicit multi-input cardinality");

    auto& runtime = model.Runtime();
    Require(runtime.AddConnection({ConnectionId{"multi.a.style"}, *chartA,
        kVisualOutputPortId, *style, kVisualModifierInputPortId}).IsValid() &&
        runtime.AddConnection({ConnectionId{"multi.b.style"}, *chartB,
        kVisualOutputPortId, *style, kVisualModifierInputPortId}).IsValid() &&
        runtime.AddConnection({ConnectionId{"multi.c.animation"}, *chartC,
        kVisualOutputPortId, *animation, kVisualModifierInputPortId}).IsValid() &&
        runtime.AddConnection({ConnectionId{"multi.style.animation"}, *style,
        kVisualModifierOutputPortId, *animation,
        kVisualModifierInputPortId}).IsValid() &&
        runtime.AddConnection({ConnectionId{"multi.a.animation"}, *chartA,
        kVisualOutputPortId, *animation, kVisualModifierInputPortId}).IsValid(),
        "multi-target fixture connects direct and chained visual inputs");
    const auto resolved = ResolveVisualTargetSet(runtime.Graph(), *animation);
    Require(resolved.IsResolved() && resolved.ownerNodeIds ==
        std::vector<NodeId>{*chartA, *chartB, *chartC},
        "resolver recursively flattens, sorts and deduplicates target owners");
    Require(ResolveVisualProjectionContext(runtime.Graph(), *animation).status ==
        VisualProjectionResolutionStatus::Ambiguous,
        "legacy single-owner consumers fail closed for a multi-target modifier");

    Require(runtime.RemoveConnection(ConnectionId{"multi.a.animation"}),
        "duplicate target path can be disconnected");
    Require(ResolveVisualTargetSet(runtime.Graph(), *animation).ownerNodeIds ==
        std::vector<NodeId>{*chartA, *chartB, *chartC},
        "deduplicated target remains through the chained path");
    Require(runtime.RemoveConnection(ConnectionId{"multi.b.style"}),
        "target can be disconnected from Style");
    Require(ResolveVisualTargetSet(runtime.Graph(), *animation).ownerNodeIds ==
        std::vector<NodeId>{*chartA, *chartC},
        "disconnect immediately updates the target set");
    Require(runtime.AddConnection({ConnectionId{"multi.b.animation"}, *chartB,
        kVisualOutputPortId, *animation, kVisualModifierInputPortId}).IsValid(),
        "target can be rewired directly");
    Require(ResolveVisualTargetSet(runtime.Graph(), *animation).ownerNodeIds ==
        std::vector<NodeId>{*chartA, *chartB, *chartC},
        "rewire resolves the new deterministic target set");

    StyleInstanceState styleA{0x00ff0000u, 0x00000000u, 1.0, 25.0};
    StyleInstanceState styleB{0x0000ff00u, 0x00000000u, 2.0, 50.0};
    StyleInstanceState styleC{0x000000ffu, 0x00000000u, 3.0, 75.0};
    Require(model.InstanceStore().SetStyleState(*chartA, styleA) == InstanceStateError::None &&
        model.InstanceStore().SetStyleState(*chartB, styleB) == InstanceStateError::None &&
        model.InstanceStore().SetStyleState(*chartC, styleC) == InstanceStateError::None,
        "mixed Style fixture stores distinct canonical values");
    std::vector<const VisualNodeState*> targets{
        model.InstanceStore().FindVisual(*chartA),
        model.InstanceStore().FindVisual(*chartB),
        model.InstanceStore().FindVisual(*chartC)};
    auto styleDraft = BuildStyleModifierDraft(targets);
    Require(styleDraft && styleDraft->primaryColor.mixed &&
        styleDraft->borderWidth.mixed && styleDraft->opacity.mixed &&
        !styleDraft->borderColor.mixed,
        "Style draft distinguishes mixed values from a common value");
    styleDraft->opacity.value = 90.0;
    styleDraft->opacity.dirty = true;
    Require(ApplyStyleModifierDraft(model.InstanceStore(),
        {*chartC, *chartA, *chartB, *chartA}, *styleDraft) ==
            InstanceStateError::None,
        "dirty Style patch commits to a sorted deduplicated target set");
    Require(model.InstanceStore().FindVisual(*chartA)->style.primaryColor ==
            styleA.primaryColor &&
        model.InstanceStore().FindVisual(*chartB)->style.primaryColor ==
            styleB.primaryColor &&
        model.InstanceStore().FindVisual(*chartC)->style.primaryColor ==
            styleC.primaryColor &&
        model.InstanceStore().FindVisual(*chartA)->style.opacity == 90.0 &&
        model.InstanceStore().FindVisual(*chartB)->style.opacity == 90.0 &&
        model.InstanceStore().FindVisual(*chartC)->style.opacity == 90.0,
        "untouched mixed Style properties are preserved while dirty opacity patches all targets");

    AnimationInstanceState animationA;
    AnimationInstanceState animationB;
    AnimationInstanceState animationC;
    animationA.enabled = false; animationA.mode = 1;
    animationB.enabled = true; animationB.mode = 2;
    animationC.enabled = false; animationC.mode = 1;
    animationB.curve.nodes[0].outDy = 0.2f;
    Require(model.InstanceStore().SetAnimationState(*chartA, animationA) == InstanceStateError::None &&
        model.InstanceStore().SetAnimationState(*chartB, animationB) == InstanceStateError::None &&
        model.InstanceStore().SetAnimationState(*chartC, animationC) == InstanceStateError::None,
        "mixed Animation fixture stores distinct canonical values");
    auto animationDraft = BuildAnimationModifierDraft(targets);
    Require(animationDraft && animationDraft->enabled.mixed &&
        animationDraft->mode.mixed && animationDraft->curve.mixed &&
        !animationDraft->easing.mixed,
        "Animation draft reports enabled/mode/curve mixed state independently");
    animationDraft->easing.value = 3;
    animationDraft->easing.dirty = true;
    Require(ApplyAnimationModifierDraft(model.InstanceStore(),
        {*chartA, *chartB, *chartC}, *animationDraft) == InstanceStateError::None,
        "explicit Animation property patch applies to every target");
    Require(!model.InstanceStore().FindVisual(*chartA)->animation.enabled &&
        model.InstanceStore().FindVisual(*chartB)->animation.enabled &&
        model.InstanceStore().FindVisual(*chartA)->animation.mode == 1 &&
        model.InstanceStore().FindVisual(*chartB)->animation.mode == 2 &&
        model.InstanceStore().FindVisual(*chartA)->animation.easing == 3 &&
        model.InstanceStore().FindVisual(*chartB)->animation.easing == 3,
        "untouched mixed Animation values and curve remain target-specific");

    const double preservedOpacity = model.InstanceStore().FindVisual(*chartA)->style.opacity;
    StyleModifierDraft invalidPatch;
    invalidPatch.opacity = {10.0, false, true};
    Require(ApplyStyleModifierDraft(model.InstanceStore(),
        {*chartA, NodeId{"missing.visual"}}, invalidPatch) ==
            InstanceStateError::NodeMissing &&
        model.InstanceStore().FindVisual(*chartA)->style.opacity == preservedOpacity,
        "all targets are prevalidated before any deterministic patch commit");

    Require(model.DeleteNode(*chartC), "target owner can be deleted");
    const auto afterDelete = ResolveVisualTargetSet(runtime.Graph(), *animation);
    Require(afterDelete.IsResolved() && afterDelete.ownerNodeIds ==
        std::vector<NodeId>{*chartA, *chartB},
        "deleting a target removes its edges and leaves no stale target identity");
}

void TestTargetSelectionAndFunctionProducer()
{
    SetUILanguage(UILanguage::English);
    Require(GetString(UIStringKey::WorkflowFunction) == L"Function",
        "Function Node Library label is localized in English");
    Require(GetString(UIStringKey::WorkflowFunctionDefinition) ==
            L"Function Definition" &&
        GetString(UIStringKey::WorkflowFunctionInputPanel) ==
            L"Function Input Panel" &&
        GetString(UIStringKey::WorkflowDisplayRange) == L"Display Range",
        "Function workspace terminology is localized in English");
    SetUILanguage(UILanguage::TraditionalChinese);
    Require(GetString(UIStringKey::WorkflowFunction) == L"\u51fd\u6578",
        "Function Node Library label is localized in Traditional Chinese");
    Require(GetString(UIStringKey::WorkflowFunctionDefinition) ==
            L"\u51fd\u6578\u5b9a\u7fa9" &&
        GetString(UIStringKey::WorkflowFunctionInputPanel) ==
            L"\u51fd\u6578\u8f38\u5165\u9762\u677f" &&
        GetString(UIStringKey::WorkflowDisplayRange) ==
            L"\u986f\u793a\u503c\u57df",
        "Function workspace terminology is localized in Traditional Chinese");
    SetUILanguage(UILanguage::English);

    VisualTargetSelection selection;
    const NodeId a{"visual.a"}, b{"visual.b"}, c{"visual.c"};
    selection.Reconcile({c, a, b, a});
    Require(selection.Candidates() == std::vector<NodeId>{a, b, c} &&
        selection.Selected() == selection.Candidates(),
        "new targets are deterministically sorted and selected by default");
    Require(selection.SetSelected(b, false) &&
        selection.Selected() == std::vector<NodeId>{a, c},
        "explicit target deselection is editor-local");
    selection.Reconcile({a, b, c});
    Require(selection.Selected() == std::vector<NodeId>{a, c},
        "existing target selections survive reconciliation");
    selection.Reconcile({b, c});
    Require(selection.Selected() == std::vector<NodeId>{c},
        "disconnected selected targets are removed without selecting an existing deselection");
    selection.Reconcile({a, b, c});
    Require(selection.Selected() == std::vector<NodeId>{a, c},
        "newly reconnected targets follow the documented selected-by-default policy");
    selection.DeselectAll();
    Require(selection.Selected().empty(), "deselect all permits an empty editor subset");
    selection.SelectAll();
    Require(selection.Selected() == selection.Candidates(),
        "select all restores the complete candidate subset");

    WorkflowCanvasModel model(WorkflowId{"workflow.function.producer"});
    const auto function = model.CreateNode(WorkflowNodeFactoryKind::Function,
        {0, 0});
    const auto style = model.CreateNode(WorkflowNodeFactoryKind::Style,
        {260, 0});
    const auto animation = model.CreateNode(WorkflowNodeFactoryKind::Animation,
        {520, 0});
    const auto output = model.CreateNode(WorkflowNodeFactoryKind::Output,
        {780, 0});
    Require(function && style && animation && output &&
        function->Value() == "workflow.function.1",
        "Function factory creates a stable independent Visual Producer");
    const WorkflowNode* functionNode = model.Runtime().Graph().FindNode(*function);
    const VisualNodeState* functionState = model.InstanceStore().FindVisual(*function);
    Require(functionNode && functionNode->TypeIdentity() == "function" &&
        functionNode->FindPort(kFunctionVisualOutputPortId) && functionState &&
        functionState->chart.chartType == ChartType::Line,
        "Function owns VisualOutput identity and canonical visual state");
    const auto functionPage = BuildWorkflowProjectionPageModel(
        PageContext(WorkflowId{"workflow.function.producer"}, *function,
            NodeKind::Function,
            EditorTarget::Function), model.InstanceStore(),
        model.Runtime().Graph());
    Require(functionPage.CanMutate() &&
        functionPage.canonicalVisualOwner == function &&
        HasProjectionControlGroup(functionPage.controls,
            ProjectionControlGroup::FunctionProperties),
        "Function resolves its native hosted projection page and canonical owner");
    auto& runtime = model.Runtime();
    Require(runtime.AddConnection({ConnectionId{"function.style"}, *function,
        kFunctionVisualOutputPortId, *style, kVisualModifierInputPortId}).IsValid() &&
        runtime.AddConnection({ConnectionId{"style.animation"}, *style,
        kVisualModifierOutputPortId, *animation,
        kVisualModifierInputPortId}).IsValid() &&
        runtime.AddConnection({ConnectionId{"animation.output"}, *animation,
        kVisualModifierOutputPortId, *output,
        kOutputVisualInputPortId}).IsValid(),
        "Function connects through Style and Animation to Output");
    const auto targets = ResolveVisualTargetSet(runtime.Graph(), *animation);
    Require(targets.IsResolved() && targets.ownerNodeIds ==
        std::vector<NodeId>{*function} && runtime.Execute(*output).IsSuccess(),
        "single Function modifier chain resolves and executes as one formal authority");

    const auto chart = model.CreateNode(WorkflowNodeFactoryKind::Chart,
        {0, 180});
    Require(chart && runtime.AddConnection({ConnectionId{"chart.style"}, *chart,
        kVisualOutputPortId, *style, kVisualModifierInputPortId}).IsValid(),
        "Chart and Function can share one multi-target modifier candidate set");
    const auto crossProducerTargets = ResolveVisualTargetSet(
        runtime.Graph(), *style);
    Require(crossProducerTargets.IsResolved() &&
        crossProducerTargets.ownerNodeIds == std::vector<NodeId>{*chart, *function},
        "target resolution is producer-agnostic across Chart and Function");

    StyleInstanceState functionStyle =
        model.InstanceStore().FindVisual(*function)->style;
    StyleInstanceState chartStyle = model.InstanceStore().FindVisual(*chart)->style;
    functionStyle.opacity = 25.0;
    chartStyle.opacity = 70.0;
    Require(model.InstanceStore().SetStyleState(*function, functionStyle) ==
            InstanceStateError::None &&
        model.InstanceStore().SetStyleState(*chart, chartStyle) ==
            InstanceStateError::None,
        "cross-producer style fixture stores distinct canonical values");
    StyleModifierDraft selectedPatch;
    selectedPatch.opacity = {90.0, false, true};
    Require(ApplyStyleModifierDraft(model.InstanceStore(), {*function},
            selectedPatch) == InstanceStateError::None &&
        model.InstanceStore().FindVisual(*function)->style.opacity == 90.0 &&
        model.InstanceStore().FindVisual(*chart)->style.opacity == 70.0,
        "dirty patch modifies only the selected target subset");
}

void TestFunctionWorkspaceLayout()
{
    using Tier = ProjectionResponsiveLayoutContract::Tier;
    const auto wide = CalculateFunctionWorkspaceLayout(1400, 900, 96);
    const auto medium = CalculateFunctionWorkspaceLayout(900, 760, 96);
    const auto narrow = CalculateFunctionWorkspaceLayout(620, 700, 96);
    const auto highDpi = CalculateFunctionWorkspaceLayout(2100, 1100, 144);
    const auto valid = [](const ProjectionSpatialRect& rectangle)
    {
        return rectangle.width > 0 && rectangle.height > 0 &&
            rectangle.x >= 0 && rectangle.y >= 0;
    };
    const auto overlap = [](const ProjectionSpatialRect& a,
        const ProjectionSpatialRect& b)
    {
        return a.x < b.Right() && a.Right() > b.x &&
            a.y < b.Bottom() && a.Bottom() > b.y;
    };
    const auto sameRect = [](const ProjectionSpatialRect& a,
        const ProjectionSpatialRect& b)
    {
        return a.x == b.x && a.y == b.y && a.width == b.width &&
            a.height == b.height;
    };
    for (const auto* layout : {&wide, &medium, &narrow, &highDpi})
    {
        Require(valid(layout->definition) && valid(layout->domain) &&
            valid(layout->displayRange) && valid(layout->appearance) &&
            valid(layout->preview) &&
            valid(layout->analysisControls) &&
            valid(layout->analysisResults),
            "Function workspace gives every required region positive geometry");
        const std::array<const ProjectionSpatialRect*, 7> regions{
            &layout->definition, &layout->domain, &layout->displayRange,
            &layout->appearance, &layout->preview,
            &layout->analysisControls, &layout->analysisResults};
        for (std::size_t first = 0; first < regions.size(); ++first)
            for (std::size_t second = first + 1;
                second < regions.size(); ++second)
                Require(!overlap(*regions[first], *regions[second]),
                    "Function workspace sections never overlap");
        for (const auto* region : regions)
            Require(layout->contentHeight >= region->Bottom(),
                "Function content height includes every section bottom");
        Require(layout->preview.width >= 280 || layout->tier == Tier::Narrow,
            "wide and medium Preview keeps first-class minimum width");
        const int layoutDpi = layout == &highDpi ? 144 : 96;
        const auto definitionContent = CalculateFunctionDefinitionPanelLayout(
            layout->definition.width, layoutDpi);
        Require(layout->definition.height >= definitionContent.contentHeight,
            "Function Definition contains Expression, Math Pad, helper value, coefficient, and exponent controls");
        Require(layout->analysisControls.height >=
            CalculateFunctionAnalysisContentHeight(layout->tier, {}, layoutDpi),
            "Function Analysis contains all visible manual and animated controls");
        const auto scale = [layoutDpi](int value)
        {
            return (value * layoutDpi + 48) / 96;
        };
        Require(layout->domain.height >= scale(30 + 38 + 38) &&
            layout->displayRange.height >= scale(30 + 40 + 38 + 38) &&
            layout->appearance.height >= scale(30 + 38 + 38 + 38 + 28) &&
            layout->analysisResults.height >= scale(30 + 38 * 4) &&
            layout->preview.height >= scale(30) + 1,
            "every non-Definition Function control group fits its owner section");
        for (const bool pointAnimation : {false, true})
            for (const bool integralUpperAnimation : {false, true})
                Require(layout->analysisControls.height >=
                    CalculateFunctionAnalysisContentHeight(layout->tier,
                        {pointAnimation, integralUpperAnimation}, layoutDpi),
                    "Analysis containment survives Manual/Animation and integral-upper visibility changes");
    }
    Require(wide.tier == Tier::Wide && medium.tier == Tier::Medium &&
        narrow.tier == Tier::Narrow,
        "Function workspace follows shared responsive tiers");
    Require(wide.preview.x > wide.definition.x &&
        medium.preview.x > medium.definition.x,
        "wide and medium layouts place Preview beside properties");
    Require(narrow.preview.y >= narrow.definition.Bottom() &&
        narrow.domain.y >= narrow.preview.Bottom() &&
        narrow.displayRange.y >= narrow.domain.Bottom() &&
        narrow.appearance.y >= narrow.displayRange.Bottom() &&
        narrow.analysisControls.y >= narrow.appearance.Bottom() &&
        narrow.analysisResults.y >= narrow.analysisControls.Bottom(),
        "narrow layout alone falls back to vertical flow");
    Require(wide.domain.y == wide.displayRange.y &&
        wide.appearance.y == wide.analysisControls.y,
        "wide Function layout uses two stable paired property rows");
    Require(medium.domain.y == medium.displayRange.y &&
        medium.analysisControls.y >= medium.appearance.Bottom(),
        "medium Function layout preserves the compact first row then flows analysis");
    Require(narrow.analysisControls.height > wide.analysisControls.height,
        "narrow Function layout reserves the stacked point and integral rows");

    const auto wideAgain = CalculateFunctionWorkspaceLayout(1400, 900, 96);
    const auto narrowAgain = CalculateFunctionWorkspaceLayout(620, 700, 96);
    Require(sameRect(wide.definition, wideAgain.definition) &&
        sameRect(wide.domain, wideAgain.domain) &&
        sameRect(wide.displayRange, wideAgain.displayRange) &&
        sameRect(wide.appearance, wideAgain.appearance) &&
        sameRect(wide.preview, wideAgain.preview) &&
        sameRect(wide.analysisControls, wideAgain.analysisControls) &&
        sameRect(wide.analysisResults, wideAgain.analysisResults) &&
        wide.contentHeight == wideAgain.contentHeight &&
        sameRect(narrow.definition, narrowAgain.definition) &&
        sameRect(narrow.analysisResults, narrowAgain.analysisResults) &&
        narrow.contentHeight == narrowAgain.contentHeight,
        "Function responsive layout is deterministic across resize round trips");

    const ProjectionSpatialRect logical{40, 720, 320, 30};
    const auto initial = ProjectHostedContentRect(logical, 0);
    const auto down = ProjectHostedContentRect(logical, 240);
    const auto repeated = ProjectHostedContentRect(logical, 240);
    const auto up = ProjectHostedContentRect(logical, 40);
    Require(initial.y == 720 && down.y == 480 && repeated.y == down.y &&
        up.y == 680 && down.x == logical.x && down.width == logical.width &&
        down.height == logical.height,
        "all hosted Function controls use one deterministic content-to-viewport scroll projection");
    const auto negativeScroll = ProjectHostedContentRect(logical, -100);
    Require(sameRect(initial, negativeScroll),
        "hosted Function projection clamps negative scroll exactly once");
    const ProjectionSpatialRect appearanceControl{40, 640, 320, 30};
    const ProjectionSpatialRect applyButton{40, 1480, 180, 34};
    for (const int scroll : {0, 360, 820, 1240})
    {
        const auto projectedAppearance = ProjectHostedContentRect(
            appearanceControl, scroll);
        const auto projectedApply = ProjectHostedContentRect(applyButton,
            scroll);
        Require(projectedAppearance.y == appearanceControl.y - scroll &&
            projectedApply.y == applyButton.y - scroll &&
            projectedApply.y - projectedAppearance.y ==
                applyButton.y - appearanceControl.y,
            "Appearance and Apply must share one content-to-viewport authority at top/middle/bottom scroll positions");
    }

    const ProjectionSpatialRect firstOld{20, 40, 100, 30};
    const ProjectionSpatialRect firstNew{20, 10, 100, 30};
    const ProjectionSpatialRect secondOld{160, 80, 90, 28};
    const ProjectionSpatialRect secondNew{160, 50, 90, 28};
    const std::array moved{
        ProjectionDamageTransition{firstOld, firstNew, true, true},
        ProjectionDamageTransition{secondOld, secondNew, true, true}};
    Require(BuildProjectionDamageRects(moved) ==
        std::vector<ProjectionSpatialRect>{firstOld, firstNew, secondOld,
            secondNew},
        "atomic scroll damage contains every old and new moved-control rect");

    const std::array visibility{
        ProjectionDamageTransition{firstOld, firstNew, true, false},
        ProjectionDamageTransition{secondOld, secondNew, false, true}};
    Require(BuildProjectionDamageRects(visibility) ==
        std::vector<ProjectionSpatialRect>{firstOld, secondNew},
        "hide damages the old rect and show damages the new rect");

    const std::array unchanged{
        ProjectionDamageTransition{firstOld, firstOld, true, true},
        ProjectionDamageTransition{secondOld, secondOld, false, false}};
    Require(BuildProjectionDamageRects(unchanged).empty(),
        "unchanged controls do not force full-page damage");

    const ProjectionSpatialRect previewOld{300, 0, 400, 300};
    const ProjectionSpatialRect previewNew{320, 0, 380, 300};
    const std::array previewTransition{
        ProjectionDamageTransition{previewOld, previewNew, true, true}};
    Require(BuildProjectionDamageRects(previewTransition) ==
        std::vector<ProjectionSpatialRect>{previewOld, previewNew},
        "Preview damage remains an independent old/new child transition");
}

void TestTransitionPrototype()
{
    WorkflowCanvasModel model(WorkflowId{"workflow.transition.prototype"});
    const auto first = model.CreateNode(WorkflowNodeFactoryKind::Function,
        {0, 0});
    const auto second = model.CreateNode(WorkflowNodeFactoryKind::Function,
        {0, 260});
    const auto transition = model.CreateNode(
        WorkflowNodeFactoryKind::Transition, {340, 120});
    const auto output = model.CreateNode(WorkflowNodeFactoryKind::Output,
        {680, 120});
    Require(first && second && transition && output &&
        transition->Value() == "workflow.transition.1",
        "Transition factory creates stable deterministic identity");
    const WorkflowNode* node = model.Runtime().Graph().FindNode(*transition);
    Require(node && node->TypeIdentity() == "transition" &&
        node->FindPort(kTransitionInputAPortId) &&
        node->FindPort(kTransitionInputBPortId) &&
        node->FindPort(kTransitionVisualOutputPortId),
        "Transition owns typed A/B inputs and one VisualOutput");
    Require(node->FindPort(kTransitionInputAPortId)->side == PortSide::Top &&
        node->FindPort(kTransitionInputBPortId)->side == PortSide::Bottom &&
        node->FindPort(kTransitionVisualOutputPortId)->side == PortSide::Right,
        "Transition port identities own top/bottom/right orientation");
    const auto page = BuildWorkflowProjectionPageModel(
        PageContext(WorkflowId{"workflow.transition.prototype"}, *transition,
            NodeKind::Transition, EditorTarget::Transition),
        model.InstanceStore(), model.Runtime().Graph());
    Require(page.CanMutate() && page.pageKind == EditorTarget::Transition,
        "Transition resolves its native hosted projection page");
    const auto& presentation = model.Presentations().at(*transition);
    const auto top = CalculateNodePortAnchor(presentation,
        PortDirection::Input, 0, 2, PortSide::Top);
    const auto bottom = CalculateNodePortAnchor(presentation,
        PortDirection::Input, 1, 2, PortSide::Bottom);
    const auto right = CalculateNodePortAnchor(presentation,
        PortDirection::Output, 0, 1, PortSide::Right);
    Require(Near(top.y, presentation.position.y) &&
        Near(bottom.y, presentation.position.y + presentation.height) &&
        Near(right.x, presentation.position.x + presentation.width),
        "Transition port anchors follow explicit side geometry");

    auto& runtime = model.Runtime();
    Require(runtime.AddConnection({ConnectionId{"transition.a"}, *first,
        kFunctionVisualOutputPortId, *transition,
        kTransitionInputAPortId}).IsValid() &&
        runtime.AddConnection({ConnectionId{"transition.b"}, *second,
        kFunctionVisualOutputPortId, *transition,
        kTransitionInputBPortId}).IsValid() &&
        runtime.AddConnection({ConnectionId{"transition.output"}, *transition,
        kTransitionVisualOutputPortId, *output,
        kOutputVisualInputPortId}).IsValid(),
        "Transition A/B/output connection routing is structurally valid");
    Require(runtime.Execute(*output).IsSuccess(),
        "Transition emits a generated producer reference through Output");

    TransitionNodeState transitionState =
        *model.InstanceStore().FindTransition(*transition);
    transitionState.mode = TransitionMode::Synchronized;
    transitionState.previewProgress = 0.5;
    transitionState.pointStart = -2.0;
    transitionState.pointEnd = 3.0;
    transitionState.strategySelection =
        TransitionStrategySelection::CurveMorph;
    transitionState.appearance.mode = TransitionAppearanceMode::Liquid;
    transitionState.appearance.fluidity = 0.75;
    transitionState.appearance.quality = LiquidQuality::High;
    transitionState.appearance.splitMergeEventProgress = 0.4;
    Require(model.InstanceStore().SetTransitionState(*transition,
            transitionState),
        "Transition state has one node-keyed canonical authority");
    for (const double progress : {0.0, 0.5, 1.0})
    {
        transitionState.previewProgress = progress;
        transitionState.easing = Animation::AnimationCurve::Linear;
        Require(model.InstanceStore().SetTransitionState(*transition,
                transitionState),
            "Transition progress updates one typed state");
        const auto generated = ResolveGeneratedVisual(runtime.Graph(),
            model.InstanceStore(), *transition,
            TemporalEvaluationContext{progress});
        Require(generated.IsResolved() &&
            Near(generated.result->progress, progress) &&
            Near(generated.result->easedProgress, progress) &&
            generated.result->inputA == *first &&
            generated.result->inputB == std::optional<NodeId>{*second} &&
            generated.result->strategySelection ==
                TransitionStrategySelection::CurveMorph &&
            generated.result->appearance.mode ==
                TransitionAppearanceMode::Liquid &&
            Near(generated.result->appearance.fluidity, 0.75) &&
            generated.result->universalTransition &&
            generated.result->universalTransition->Supports(
                VisualTransitionStrategy::CurveMorph) &&
            generated.result->universalTransition->Supports(
                VisualTransitionStrategy::Crossfade),
            "generated Visual descriptor resolves deterministic 0/50/100 state");
        const auto mapped = TemporalEvaluationContext::FromHostRange(
            20.0 + progress * 60.0, 20.0, 80.0);
        const auto hostGenerated = ResolveGeneratedVisual(runtime.Graph(),
            model.InstanceStore(), *transition, *mapped);
        Require(hostGenerated.IsResolved() &&
            Near(hostGenerated.result->progress, generated.result->progress) &&
            Near(hostGenerated.result->easedProgress, generated.result->easedProgress) &&
            hostGenerated.result->inputA == generated.result->inputA &&
            hostGenerated.result->inputB == generated.result->inputB,
            "Internal and Host-mapped contexts resolve the same generated semantic state");
    }
    transitionState.previewProgress = 0.5;
    for (const TransitionMode mode : {TransitionMode::FunctionTransition,
        TransitionMode::TangentMotion, TransitionMode::Synchronized,
        TransitionMode::IntegralAnimation, TransitionMode::ChartTransition,
        TransitionMode::FunctionChartTransition})
    {
        transitionState.mode = mode;
        Require(model.InstanceStore().SetTransitionState(*transition,
                transitionState) &&
            ResolveGeneratedVisual(runtime.Graph(), model.InstanceStore(),
                *transition, TemporalEvaluationContext{0.5}).IsResolved(),
            "every generalized Transition mode resolves a bounded descriptor");
    }
    const auto chart = model.CreateNode(WorkflowNodeFactoryKind::Chart,
        {0, 520});
    Require(chart && runtime.RemoveConnection(ConnectionId{"transition.b"}) &&
        runtime.AddConnection({ConnectionId{"transition.chart"}, *chart,
            kVisualOutputPortId, *transition,
            kTransitionInputBPortId}).IsValid(),
        "Transition fixture can replace Function B with a Chart endpoint");
    transitionState.mode = TransitionMode::TangentMotion;
    transitionState.strategySelection = TransitionStrategySelection::Automatic;
    Require(model.InstanceStore().SetTransitionState(*transition,
            transitionState),
        "store preserves legacy requested mode before contextual resolution");
    const auto functionChart = ResolveGeneratedVisual(runtime.Graph(),
        model.InstanceStore(), *transition, TemporalEvaluationContext{0.5});
    Require(functionChart.IsResolved() && functionChart.result->kind ==
            GeneratedVisualKind::ChartTransition &&
            functionChart.result->universalTransition &&
            ResolveContextualTransitionMode(
                *functionChart.result->universalTransition,
                transitionState.mode) == TransitionMode::FunctionChartTransition,
        "Function-Chart inputs resolve the dedicated universal geometry path");
    transitionState.mode = TransitionMode::FunctionChartTransition;
    Require(model.InstanceStore().SetTransitionState(*transition,
            transitionState) && model.InstanceStore().FindTransition(
                *transition)->mode == TransitionMode::FunctionChartTransition,
        "Function-Chart mode round-trips through canonical typed state");
    Require(runtime.RemoveConnection(ConnectionId{"transition.chart"}) &&
        runtime.AddConnection({ConnectionId{"transition.b"}, *second,
            kFunctionVisualOutputPortId, *transition,
            kTransitionInputBPortId}).IsValid(),
        "Transition fixture restores Function B after contextual-mode coverage");
    transitionState.mode = TransitionMode::Synchronized;
    transitionState.strategySelection = TransitionStrategySelection::CurveMorph;
    transitionState.previewDurationSeconds = 7.5;
    Require(model.InstanceStore().SetTransitionState(*transition,
            transitionState),
        "restore synchronized transition fixture");

    const auto transitionTargets = ResolveVisualTargetSet(runtime.Graph(),
        *transition);
    Require(transitionTargets.IsResolved() &&
        transitionTargets.ownerNodeIds.size() == 2 &&
        std::find(transitionTargets.ownerNodeIds.begin(),
            transitionTargets.ownerNodeIds.end(), *first) !=
                transitionTargets.ownerNodeIds.end() &&
        std::find(transitionTargets.ownerNodeIds.begin(),
            transitionTargets.ownerNodeIds.end(), *second) !=
                transitionTargets.ownerNodeIds.end(),
        "Transition exposes both canonical inputs to downstream modifier targeting");
    const auto clones = model.CloneNodes({*transition}, {80, 80});
    Require(clones.size() == 1 &&
        model.InstanceStore().FindTransition(clones.front()) &&
        model.InstanceStore().FindTransition(clones.front())->mode ==
            TransitionMode::Synchronized &&
        Near(model.InstanceStore().FindTransition(clones.front())->
            previewProgress, 0.5) &&
        Near(model.InstanceStore().FindTransition(clones.front())->
            previewDurationSeconds, 7.5),
        "Transition clone preserves state without aliasing identity");
    Require(model.InstanceStore().FindTransition(clones.front())->
            strategySelection == TransitionStrategySelection::CurveMorph &&
        model.InstanceStore().FindTransition(clones.front())->appearance.mode ==
            TransitionAppearanceMode::Liquid &&
        Near(model.InstanceStore().FindTransition(clones.front())->
            appearance.splitMergeEventProgress, 0.4),
        "Transition clone preserves typed strategy and appearance state");
    Require(model.Disconnect(ConnectionId{"transition.b"}) &&
        runtime.AddConnection({ConnectionId{"transition.b.rewire"}, *first,
            kFunctionVisualOutputPortId, *transition,
            kTransitionInputBPortId}).IsValid(),
        "Transition disconnect and rewire preserve explicit B identity");

    transitionState.mode = static_cast<TransitionMode>(99);
    Require(model.InstanceStore().SetTransitionState(*transition,
            transitionState) &&
        ResolveGeneratedVisual(runtime.Graph(), model.InstanceStore(),
            *transition, TemporalEvaluationContext{0.5}).status ==
                GeneratedVisualResolutionStatus::Unsupported,
        "invalid Transition mode fails closed before projection");
    transitionState.mode = TransitionMode::Synchronized;
    Require(model.InstanceStore().SetTransitionState(*transition,
            transitionState), "restore valid Transition mode after guard test");
    transitionState.previewDurationSeconds = 0.0;
    Require(!model.InstanceStore().SetTransitionState(*transition,
            transitionState),
        "invalid editor-local Preview duration is rejected by typed state");
    transitionState.previewDurationSeconds = 7.5;
    transitionState.appearance.fluidity = 1.1;
    Require(!model.InstanceStore().SetTransitionState(*transition,
            transitionState),
        "out-of-range Liquid parameters fail closed in canonical state");
    transitionState.appearance.fluidity = 0.75;

    WorkflowSceneBuildOptions options;
    options.clip = {-100, -100, 1200, 900};
    const WorkflowScene scene = BuildWorkflowScene(model, options);
    const bool hasA = std::any_of(scene.commands.begin(), scene.commands.end(),
        [](const WorkflowSceneCommand& command)
        {
            return command.primitive == WorkflowScenePrimitive::Text &&
                command.text == "A";
        });
    const bool hasB = std::any_of(scene.commands.begin(), scene.commands.end(),
        [](const WorkflowSceneCommand& command)
        {
            return command.primitive == WorkflowScenePrimitive::Text &&
                command.text == "B";
        });
    Require(hasA && hasB,
        "Workflow scene/export presents stable Transition A/B port labels");
    Require(model.DeleteNode(clones.front()) &&
        !model.InstanceStore().FindTransition(clones.front()),
        "Transition delete clears presentation, runtime, and instance state");

    WorkflowCanvasModel cyclic(WorkflowId{"workflow.transition.cycle"});
    const auto cycleA = cyclic.CreateNode(WorkflowNodeFactoryKind::Transition,
        {0, 0});
    const auto cycleB = cyclic.CreateNode(WorkflowNodeFactoryKind::Transition,
        {300, 0});
    const auto cycleFunction = cyclic.CreateNode(
        WorkflowNodeFactoryKind::Function, {0, 260});
    Require(cycleA && cycleB && cycleFunction &&
        cyclic.Runtime().AddConnection({ConnectionId{"cycle.a.b"}, *cycleA,
            kTransitionVisualOutputPortId, *cycleB,
            kTransitionInputAPortId}).IsValid() &&
        cyclic.Runtime().AddConnection({ConnectionId{"cycle.b.a"}, *cycleB,
            kTransitionVisualOutputPortId, *cycleA,
            kTransitionInputAPortId}).IsValid() &&
        cyclic.Runtime().AddConnection({ConnectionId{"cycle.function.a"},
            *cycleFunction, kFunctionVisualOutputPortId, *cycleA,
            kTransitionInputBPortId}).IsValid() &&
        cyclic.Runtime().AddConnection({ConnectionId{"cycle.function.b"},
            *cycleFunction, kFunctionVisualOutputPortId, *cycleB,
            kTransitionInputBPortId}).IsValid() &&
        !cyclic.Runtime().Execute(*cycleA).IsSuccess(),
        "Transition dependency cycles fail safely during execution planning");
    Require(ResolveVisualTargetSet(cyclic.Runtime().Graph(), *cycleA).status ==
            VisualProjectionResolutionStatus::Cycle,
        "generated Visual projection cycles fail closed");
}

void TestEditorLocalPreviewRuntime()
{
    PreviewPlaybackState playback;
    Require(Near(playback.Progress(), 0.0) &&
        Near(playback.DurationSeconds(), 3.0) && !playback.IsPlaying(),
        "editor-local Preview runtime starts static and deterministic");
    playback.SetDurationSeconds(4.0);
    playback.SetProgress(0.25);
    playback.Play();
    Require(playback.IsPlaying() && playback.Advance(1.0) &&
        Near(playback.Progress(), 0.5),
        "Preview Play continues from the current position using duration");
    playback.Stop();
    Require(!playback.Advance(1.0) && Near(playback.Progress(), 0.5),
        "Preview Stop holds the current position without static redraw progress");
    playback.SetProgress(1.0);
    playback.Play();
    Require(Near(playback.Progress(), 0.0) && playback.IsPlaying(),
        "Preview Play at 100 percent restarts from zero");
    playback.SetProgress(-1.0);
    Require(Near(playback.Progress(), 0.0),
        "Preview progress clamps below zero");
    playback.SetProgress(2.0);
    Require(Near(playback.Progress(), 1.0),
        "Preview progress clamps above one");
    Require(Near(playback.EvaluationContext().normalizedProgress, 1.0),
        "Preview playback maps to the canonical temporal context");
    for (const double progress : {0.0, 0.25, 0.5, 1.0})
    {
        const auto context = TemporalEvaluationContext::FromUnit(progress);
        Require(context && Near(context->normalizedProgress, progress),
            "normalized temporal context preserves deterministic samples");
    }
    Require(!TemporalEvaluationContext::FromUnit(-0.01) &&
        !TemporalEvaluationContext::FromUnit(1.01) &&
        !TemporalEvaluationContext::FromUnit(
            std::numeric_limits<double>::quiet_NaN()),
        "invalid temporal input fails closed");
    const auto elapsed = TemporalEvaluationContext::FromElapsed(1.0, 4.0);
    Require(elapsed && Near(elapsed->normalizedProgress, 0.25),
        "wall-clock playback maps through duration to normalized time");
    for (const double t : {0.0, 0.25, 0.5, 0.73125, 1.0})
    {
        const auto forward = TemporalEvaluationContext::FromHostRange(
            20.0 + 60.0 * t, 20.0, 80.0);
        const auto reverse = TemporalEvaluationContext::FromHostRange(
            80.0 - 60.0 * t, 80.0, 20.0);
        Require(forward && reverse && Near(forward->normalizedProgress, t) &&
            Near(reverse->normalizedProgress, t),
            "Host range adapters preserve forward/reverse sub-percent precision");
    }
    Require(!TemporalEvaluationContext::FromHostRange(20, 20, 20) &&
        !TemporalEvaluationContext::FromHostRange(
            std::numeric_limits<double>::quiet_NaN(), 20, 80),
        "equal ranges and nonfinite Host values fail closed");
    Require(Near(TemporalEvaluationContext::FromHostRange(0, 20, 80)->normalizedProgress, 0) &&
        Near(TemporalEvaluationContext::FromHostRange(100, 20, 80)->normalizedProgress, 1) &&
        Near(TemporalEvaluationContext::FromHostRange(100, 80, 20)->normalizedProgress, 0) &&
        Near(TemporalEvaluationContext::FromHostRange(0, 80, 20)->normalizedProgress, 1),
        "forward and reverse Host mappings clamp at their ordered endpoints");
    using Baseline = BarPresentation::BaselineMode;
    Require(BaselineModeFromProjectionSelection(0) == Baseline::Zero &&
        BaselineModeFromProjectionSelection(1) == Baseline::Custom &&
        !BaselineModeFromProjectionSelection(-1) &&
        !BaselineModeFromProjectionSelection(2),
        "two-row Baseline combo maps explicitly, never selection index to enum");
    Require(ProjectionSelectionFromBaselineMode(Baseline::Zero) == 0 &&
        ProjectionSelectionFromBaselineMode(Baseline::Custom) == 1 &&
        ProjectionSelectionFromBaselineMode(Baseline::Mean) == -1 &&
        ProjectionSelectionFromBaselineMode(Baseline::PreviousValue) == -1,
        "Custom round trips and unavailable Mean/Previous are not reinterpreted");
    const auto selectedCustom = BaselineModeFromProjectionSelection(
        ProjectionSelectionFromBaselineMode(Baseline::Custom));
    const auto candidate = BuildBarBaselinePreviewDraft(
        static_cast<int>(*selectedCustom), -4.5);
    Require(candidate && candidate->mode == 3 && Near(candidate->customValue, -4.5),
        "Custom UI selection produces the correct typed Preview/Apply candidate");

    Require(BuildBarBaselinePreviewDraft(3, -4.5).has_value() &&
        !BuildBarBaselinePreviewDraft(4, 0.0).has_value() &&
        !BuildBarBaselinePreviewDraft(3,
            std::numeric_limits<double>::infinity()).has_value(),
        "Bar baseline typed draft validates independently of the full page");

    GeneratedVisualResult generated;
    generated.producerNodeId = NodeId{"transition.semantic"};
    generated.kind = GeneratedVisualKind::Synchronized;
    generated.inputA = NodeId{"function.a"};
    generated.inputB = NodeId{"function.b"};
    generated.progress = 0.5;
    generated.easedProgress = 0.5;
    generated.pointStart = -2.0;
    generated.pointEnd = 6.0;
    generated.integralStart = -1.0;
    generated.integralEnd = 3.0;
    const auto semantic = EvaluateFunctionGeneratedSemantic(generated);
    Require(semantic.valid && semantic.morphFunction &&
        semantic.showPointAndTangent && Near(semantic.pointX, 2.0),
        "Synchronized function morph and tangent share one eased time");
    for (const auto kind : {GeneratedVisualKind::FunctionMorph,
        GeneratedVisualKind::TangentMotion, GeneratedVisualKind::Synchronized,
        GeneratedVisualKind::IntegralAnimation})
    {
        generated.kind = kind;
        if (kind == GeneratedVisualKind::IntegralAnimation)
            generated.inputB.reset();
        else
            generated.inputB = NodeId{"function.b"};
        for (const double t : {0.0, 0.25, 0.5, 1.0})
        {
            generated.progress = t;
            generated.easedProgress = t;
            const auto frame = EvaluateFunctionGeneratedSemantic(generated);
            Require(frame.valid && Near(frame.pointX, -2.0 + 8.0 * t) &&
                Near(frame.integralB, -1.0 + 4.0 * t),
                "all Function transition modes use deterministic shared time");
        }
    }

    PreviewDirtyState dirty;
    Require(!dirty.IsDirty(), "Preview dirty contract starts clean");
    dirty.Mark(PreviewDirtyReason::Style);
    dirty.Mark(PreviewDirtyReason::TransitionTime);
    Require(dirty.IsDirty() &&
        dirty.Consume() == (PreviewDirtyReason::Style |
            PreviewDirtyReason::TransitionTime) && !dirty.IsDirty(),
        "Preview invalidation combines reasons and consumes them once");
}
}

int main()
{
    TestViewportAndPresentationIsolation();
    TestZoomLodAndScreenSpacePolicy();
    TestPresentationBudgetAndExportContract();
    TestWorkflowExportBoundsAndPng();
    TestWorkflowExportOptionsAndAlpha();
    TestWorkflowSvgStructureAndParity();
    TestWorkflowWindowClientLayout();
    TestResizableGeometryAndSections();
    TestSelectionRenameAndDelete();
    TestConnectionAdapter();
    TestConnectionBindingAuthority();
    TestCloneSelection();
    TestSectionAndConnectionPresentationStyles();
    TestWorkflowWorkspaceTabs();
    TestWorkflowProjectionPages();
    TestMultiTargetVisualModifiers();
    TestTargetSelectionAndFunctionProducer();
    TestFunctionWorkspaceLayout();
    TestTransitionPrototype();
    TestEditorLocalPreviewRuntime();
    TestWorkflowLegacyMigrationAndNodeLibrary();
    std::cout << "WorkflowCanvasModelTests passed\n";
}
