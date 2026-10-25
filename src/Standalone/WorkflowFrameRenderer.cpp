#include "Standalone/WorkflowFrameRenderer.h"

#include "Animation/AnimationRefinement.h"
#include "ChartRenderer.h"
#include "Chart.h"
#include "EditorStateChartBuilder.h"
#include "Standalone/StandaloneRenderBackend.h"
#include "Workflow/GeneratedVisualSurfaceRenderer.h"
#include "Workflow/EditorStateTransitionGeometry.h"
#include "Workflow/LiquidTransitionAppearance.h"
#include "ImageResource.h"

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#undef DrawText
#undef min
#undef max

#include <algorithm>
#include <chrono>
#include <cmath>
#include <optional>
#include <vector>

namespace Standalone {
namespace {

class GeneratedResourceAdapter final
    : public Workflow::IGeneratedSurfaceResourceAdapter {
public:
    bool DrawText(Rendering::RgbaSurface& target, std::wstring_view text,
        Mathematics::MathRectD bounds, std::uint32_t color, double opacity,
        double scale) override {
        const int left = static_cast<int>(std::floor(bounds.left));
        const int top = static_cast<int>(std::floor(bounds.top));
        const int width = std::max(1, static_cast<int>(std::ceil(bounds.Width())));
        const int height = std::max(1, static_cast<int>(std::ceil(bounds.Height())));
        BITMAPINFO info{};
        info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        info.bmiHeader.biWidth = width;
        info.bmiHeader.biHeight = -height;
        info.bmiHeader.biPlanes = 1;
        info.bmiHeader.biBitCount = 32;
        info.bmiHeader.biCompression = BI_RGB;
        void* bits = nullptr;
        HDC dc = CreateCompatibleDC(nullptr);
        HBITMAP bitmap = dc ? CreateDIBSection(dc, &info, DIB_RGB_COLORS,
            &bits, nullptr, 0) : nullptr;
        if (!dc || !bitmap || !bits) {
            if (bitmap) DeleteObject(bitmap);
            if (dc) DeleteDC(dc);
            return false;
        }
        const auto oldBitmap = SelectObject(dc, bitmap);
        std::fill_n(static_cast<std::uint32_t*>(bits),
            static_cast<std::size_t>(width) * height, 0u);
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, RGB(255, 255, 255));
        HFONT font = CreateFontW(-std::max(1, static_cast<int>(std::lround(
            height * std::clamp(scale, .2, 4.0)))), 0, 0, 0, FW_NORMAL,
            FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
            CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY, DEFAULT_PITCH,
            L"Microsoft JhengHei UI");
        const auto oldFont = SelectObject(dc, font);
        RECT rectangle{0, 0, width, height};
        DrawTextW(dc, text.data(), static_cast<int>(text.size()), &rectangle,
            DT_LEFT | DT_TOP | DT_NOPREFIX | DT_SINGLELINE);
        const auto rgb = Rendering::Rgba8{
            static_cast<std::uint8_t>((color >> 16u) & 0xffu),
            static_cast<std::uint8_t>((color >> 8u) & 0xffu),
            static_cast<std::uint8_t>(color & 0xffu), 255};
        const auto* mask = static_cast<const std::uint32_t*>(bits);
        for (int y = 0; y < height; ++y)
            for (int x = 0; x < width; ++x) {
                const double coverage = (mask[static_cast<std::size_t>(y) * width + x]
                    & 0xffu) / 255.0;
                if (coverage > 0.0)
                    target.BlendPixel(left + x, top + y, rgb,
                        opacity * coverage);
            }
        SelectObject(dc, oldFont); DeleteObject(font);
        SelectObject(dc, oldBitmap); DeleteObject(bitmap); DeleteDC(dc);
        return true;
    }

    bool DrawImage(Rendering::RgbaSurface& target, std::wstring_view path,
        std::span<const std::pair<double, double>, 4> quad,
        double opacity) override {
        const auto resource = GetSharedImageResourceCache().Resolve(
            std::wstring(path));
        if (!resource || !resource->IsValid()) return false;
        const auto& origin = quad[0];
        const double ux = quad[1].first - origin.first;
        const double uy = quad[1].second - origin.second;
        const double vx = quad[3].first - origin.first;
        const double vy = quad[3].second - origin.second;
        const double determinant = ux * vy - uy * vx;
        if (std::abs(determinant) <= 1.0e-12) return false;
        double minX = quad[0].first, maxX = minX, minY = quad[0].second, maxY = minY;
        for (const auto& point : quad) {
            minX = std::min(minX, point.first); maxX = std::max(maxX, point.first);
            minY = std::min(minY, point.second); maxY = std::max(maxY, point.second);
        }
        for (int y = static_cast<int>(std::floor(minY));
            y < static_cast<int>(std::ceil(maxY)); ++y)
            for (int x = static_cast<int>(std::floor(minX));
                x < static_cast<int>(std::ceil(maxX)); ++x) {
                const double px = x + .5 - origin.first;
                const double py = y + .5 - origin.second;
                const double u = (px * vy - py * vx) / determinant;
                const double v = (ux * py - uy * px) / determinant;
                if (u < 0.0 || u > 1.0 || v < 0.0 || v > 1.0) continue;
                const auto sx = std::min(static_cast<int>(resource->width) - 1,
                    static_cast<int>(u * resource->width));
                const auto sy = std::min(static_cast<int>(resource->height) - 1,
                    static_cast<int>(v * resource->height));
                const auto index = (static_cast<std::size_t>(sy) * resource->width + sx) * 4u;
                target.BlendPixel(x, y, {resource->pixels[index],
                    resource->pixels[index + 1], resource->pixels[index + 2],
                    resource->pixels[index + 3]}, opacity);
            }
        return true;
    }
};

struct RenderContext {
    const Workflow::WorkflowRuntime& runtime;
    const Workflow::WorkflowInstanceStore& store;
    Workflow::TemporalEvaluationContext temporal;
    Application::WorkflowProjectionController resolver;
    std::set<Workflow::NodeId> active;
    std::size_t evaluatedNodes{};
    std::size_t intermediateBytes{};
    WorkflowTransitionPreviewTiming* timing{};
};

bool DrawChartFrame(Chart& chart, const Animation::RenderState& state,
    Rendering::RgbaSurface& surface)
{
    StandaloneRenderBackend backend(surface);
    ChartRenderer renderer(&backend);
    renderer.SetRenderState(state);
    chart.Draw(renderer);
    return true;
}

bool DrawChartDataGeometryWipe(Chart& chart,
    const Animation::RenderState& state, double angleDegrees,
    Rendering::RgbaSurface& output)
{
    Rendering::RgbaSurface staticFrame, fullFrame;
    if (!staticFrame.Resize(output.Width(), output.Height()) ||
        !fullFrame.Resize(output.Width(), output.Height())) return false;
    staticFrame.Clear({0, 0, 0, 0});
    fullFrame.Clear({0, 0, 0, 0});
    auto staticState = state, fullState = state;
    staticState.progress = 0.0f;
    fullState.progress = 1.0f;
    if (!DrawChartFrame(chart, staticState, staticFrame) ||
        !DrawChartFrame(chart, fullState, fullFrame)) return false;
    return Animation::ComposeDirectionalDataReveal(staticFrame, fullFrame,
        output, state.progress, angleDegrees);
}

WorkflowFrameResult RenderNode(RenderContext& context,
    const Workflow::NodeId& nodeId, int width, int height,
    std::optional<double> backgroundOpacity) {
    WorkflowFrameResult result;
    if (width <= 0 || height <= 0) {
        result.status = WorkflowFrameStatus::Invalid;
        return result;
    }
    if (!context.active.insert(nodeId).second) {
        result.status = WorkflowFrameStatus::Cycle;
        return result;
    }
    struct ActiveGuard {
        std::set<Workflow::NodeId>& nodes;
        Workflow::NodeId id;
        ~ActiveGuard() { nodes.erase(id); }
    } guard{context.active, nodeId};
    ++context.evaluatedNodes;

    Workflow::ResolvedVisualPresentationTiming presentationTiming;
    const auto resolved = context.resolver.Resolve(context.runtime,
        context.store, nodeId, context.temporal,
        context.timing ? &presentationTiming : nullptr);
    if (context.timing) {
        context.timing->inputResolutionMilliseconds +=
            presentationTiming.inputResolutionMilliseconds;
        context.timing->geometryGenerationMilliseconds +=
            presentationTiming.geometryGenerationMilliseconds;
        context.timing->transitionEvaluationMilliseconds +=
            presentationTiming.transitionEvaluationMilliseconds;
    }
    if (!resolved.IsResolved()) {
        result.status = resolved.status == Application::ResolvedVisualOutputStatus::Invalid
            ? WorkflowFrameStatus::Invalid : WorkflowFrameStatus::Missing;
        return result;
    }

    if (const auto* chart = std::get_if<Application::ResolvedChartOutput>(
            &resolved.payload)) {
        EditorState frame = chart->state;
        if (!Application::ApplyWorkflowPreviewTime(frame, context.temporal)) {
            result.status = WorkflowFrameStatus::Invalid;
            return result;
        }
        if (backgroundOpacity.has_value())
            frame.backgroundOpacity = std::clamp(*backgroundOpacity, 0.0, 100.0);
        if (!result.surface.Resize(width, height)) {
            result.status = WorkflowFrameStatus::Invalid;
            return result;
        }
        result.surface.Clear({0, 0, 0, 0});
        auto built = BuildEditorStateChart(frame, width, height, nullptr,
            nullptr, chart->datasetPresentation
                ? &*chart->datasetPresentation : nullptr);
        if (!built.IsReady()) {
            result.status = WorkflowFrameStatus::Invalid;
            return result;
        }
        const auto renderState = BuildEditorStateRenderState(frame);
        const bool drawn = frame.animationEnabled && frame.animationMode == 4
            ? DrawChartDataGeometryWipe(*built.chart, renderState,
                frame.animationMaskAngle, result.surface)
            : DrawChartFrame(*built.chart, renderState, result.surface);
        if (!drawn) { result.status = WorkflowFrameStatus::Invalid; return result; }
        result.status = WorkflowFrameStatus::Rendered;
    } else if (const auto* presentation =
        std::get_if<Application::ResolvedPresentationOutput>(&resolved.payload)) {
        if (!result.surface.Resize(width, height)) {
            result.status = WorkflowFrameStatus::Invalid;
            return result;
        }
        result.surface.Clear({0, 0, 0, 0});
        const auto& frame = presentation->presentation;
        if (frame.mathematicalGeometry) {
            GeneratedResourceAdapter resources;
            const auto rendered = Workflow::RenderGeneratedMathematicalFrame(
                *frame.mathematicalGeometry, result.surface,
                {0, 0, width, height}, 0x00FFFFFFu, 0x0000C8FFu,
                &resources);
            result.status = rendered.IsRendered()
                ? WorkflowFrameStatus::Rendered
                : WorkflowFrameStatus::UnsupportedGeneratedPrimitive;
        } else if (frame.transitionFrame) {
            const auto rasterStart = context.timing
                ? std::chrono::steady_clock::now()
                : std::chrono::steady_clock::time_point{};
            const auto rendered = Workflow::RenderGeneratedTransitionFrame(
                *frame.transitionFrame, result.surface, {0, 0, width, height});
            if (context.timing)
                context.timing->rasterizationMilliseconds +=
                    std::chrono::duration<double, std::milli>(
                        std::chrono::steady_clock::now() - rasterStart).count();
            result.status = rendered.IsRendered()
                ? WorkflowFrameStatus::Rendered
                : WorkflowFrameStatus::UnsupportedGeneratedPrimitive;
        } else {
            EditorState state = frame.state;
            if (backgroundOpacity.has_value())
                state.backgroundOpacity = std::clamp(*backgroundOpacity,
                    0.0, 100.0);
            auto built = BuildEditorStateChart(state, width, height,
                frame.analysis ? &*frame.analysis : nullptr,
                frame.analysisResult ? &*frame.analysisResult : nullptr);
            if (!built.IsReady()) {
                result.status = WorkflowFrameStatus::Invalid;
                return result;
            }
            const auto renderState = BuildEditorStateRenderState(state);
            const bool drawn = state.animationEnabled && state.animationMode == 4
                ? DrawChartDataGeometryWipe(*built.chart, renderState,
                    state.animationMaskAngle, result.surface)
                : DrawChartFrame(*built.chart, renderState, result.surface);
            if (!drawn) { result.status = WorkflowFrameStatus::Invalid; return result; }
            result.status = WorkflowFrameStatus::Rendered;
        }
    } else if (const auto* generated =
        std::get_if<Application::ResolvedGeneratedOutput>(&resolved.payload)) {
        if (!result.surface.Resize(width, height)) {
            result.status = WorkflowFrameStatus::Invalid;
            return result;
        }
        result.surface.Clear({0, 0, 0, 0});
        Workflow::GeneratedSurfaceRenderResult rendered;
        if (generated->generated.mathematicalGeometry.has_value()) {
            GeneratedResourceAdapter resources;
            rendered = Workflow::RenderGeneratedMathematicalFrame(
                *generated->generated.mathematicalGeometry, result.surface,
                {0, 0, width, height}, 0x00FFFFFFu, 0x0000C8FFu,
                &resources);
        } else if (generated->generated.inputB &&
            generated->generated.universalTransition &&
            generated->generated.motionPlan) {
            const auto first = context.resolver.Resolve(context.runtime,
                context.store, generated->generated.inputA, context.temporal);
            const auto second = context.resolver.Resolve(context.runtime,
                context.store, *generated->generated.inputB, context.temporal);
            const auto* firstChart = std::get_if<Application::ResolvedChartOutput>(
                &first.payload);
            const auto* secondChart = std::get_if<Application::ResolvedChartOutput>(
                &second.payload);
            const auto source = firstChart
                ? Workflow::BuildEditorStateTransitionGeometry(firstChart->state)
                : std::nullopt;
            const auto target = secondChart
                ? Workflow::BuildEditorStateTransitionGeometry(secondChart->state)
                : std::nullopt;
            if (!source || !target) {
                result.status = WorkflowFrameStatus::UnsupportedGeneratedPrimitive;
                return result;
            }
            const auto frame = Workflow::EvaluatePresentedTransition(
                *generated->generated.universalTransition, *source, *target,
                generated->generated.easedProgress,
                generated->generated.strategySelection,
                generated->generated.appearance,
                *generated->generated.motionPlan);
            rendered = Workflow::RenderGeneratedTransitionFrame(frame,
                result.surface, {0, 0, width, height});
        } else {
            result.status = WorkflowFrameStatus::UnsupportedGeneratedPrimitive;
            return result;
        }
        result.status = rendered.IsRendered() ? WorkflowFrameStatus::Rendered
            : WorkflowFrameStatus::UnsupportedGeneratedPrimitive;
    } else if (const auto* composite =
        std::get_if<Application::ResolvedCompositeOutput>(&resolved.payload)) {
        if (!result.surface.Resize(width, height)) {
            result.status = WorkflowFrameStatus::Invalid;
            return result;
        }
        result.surface.Clear({0, 0, 0, 0});
        std::vector<const Workflow::CompositeElementState*> elements;
        elements.reserve(composite->composite.elements.size());
        for (const auto& element : composite->composite.elements)
            if (element.visible) elements.push_back(&element);
        std::stable_sort(elements.begin(), elements.end(), [](const auto* left,
            const auto* right) { return left->zOrder < right->zOrder; });
        const double scaleX = static_cast<double>(width) /
            std::max(1, composite->composite.canvasWidth);
        const double scaleY = static_cast<double>(height) /
            std::max(1, composite->composite.canvasHeight);
        for (const auto* element : elements) {
            const int childWidth = static_cast<int>(std::lround(
                std::max(0.0, element->width * scaleX)));
            const int childHeight = static_cast<int>(std::lround(
                std::max(0.0, element->height * scaleY)));
            if (childWidth <= 0 || childHeight <= 0) continue;
            auto child = RenderNode(context, element->sourceVisualNodeId,
                childWidth, childHeight, element->backgroundOpacity);
            context.intermediateBytes += child.surface.ByteSize();
            if (!child.IsRendered()) {
                result.status = child.status;
                return result;
            }
            const int x = static_cast<int>(std::lround(element->x * scaleX));
            const int y = static_cast<int>(std::lround(element->y * scaleY));
            if (!result.surface.Composite(child.surface, x, y)) {
                result.status = WorkflowFrameStatus::Invalid;
                return result;
            }
        }
        result.status = WorkflowFrameStatus::Rendered;
    }
    result.evaluatedNodes = context.evaluatedNodes;
    result.intermediateBytes = context.intermediateBytes;
    return result;
}

} // namespace

WorkflowFrameResult RenderWorkflowFrame(
    const Workflow::WorkflowRuntime& runtime,
    const Workflow::WorkflowInstanceStore& store,
    const Workflow::NodeId& outputNode,
    Workflow::TemporalEvaluationContext temporal,
    int width, int height,
    WorkflowTransitionPreviewTiming* timing) {
    RenderContext context{runtime, store, temporal};
    context.timing = timing;
    auto result = RenderNode(context, outputNode, width, height, std::nullopt);
    result.evaluatedNodes = context.evaluatedNodes;
    result.intermediateBytes = context.intermediateBytes;
    return result;
}

WorkflowFrameResult RenderWorkflowTransitionPreviewFrame(
    const Workflow::WorkflowRuntime& runtime,
    const Workflow::WorkflowInstanceStore& canonicalStore,
    const Workflow::NodeId& transitionNode,
    const Workflow::TransitionNodeState& candidate,
    Workflow::TemporalEvaluationContext temporal,
    int width, int height,
    WorkflowTransitionPreviewTiming* timing) {
    const auto totalStart = timing ? std::chrono::steady_clock::now()
        : std::chrono::steady_clock::time_point{};
    if (timing) *timing = {};
    if (!canonicalStore.FindTransition(transitionNode) ||
        candidate.nodeId != transitionNode) {
        WorkflowFrameResult result;
        result.status = WorkflowFrameStatus::Invalid;
        return result;
    }
    const auto copyStart = timing ? std::chrono::steady_clock::now()
        : std::chrono::steady_clock::time_point{};
    Workflow::WorkflowInstanceStore previewStore = canonicalStore;
    if (timing)
        timing->storeCopyMilliseconds = std::chrono::duration<double,
            std::milli>(std::chrono::steady_clock::now() - copyStart).count();
    if (!previewStore.SetTransitionState(transitionNode, candidate)) {
        WorkflowFrameResult result;
        result.status = WorkflowFrameStatus::Invalid;
        return result;
    }
    auto result = RenderWorkflowFrame(runtime, previewStore, transitionNode,
        temporal, width, height, timing);
    if (timing)
        timing->totalRenderMilliseconds = std::chrono::duration<double,
            std::milli>(std::chrono::steady_clock::now() - totalStart).count();
    return result;
}

} // namespace Standalone
