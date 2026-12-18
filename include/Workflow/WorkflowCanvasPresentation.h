#pragma once

#include "Workflow/WorkflowWorkspaceUI.h"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>

namespace Workflow
{
enum class WorkflowCanvasLod { Overview, Compact, Full };
enum class WorkflowPresentationTarget { Editor, Export };

[[nodiscard]] inline bool ShouldDrawWorkflowEditorDecorations(
    WorkflowPresentationTarget target) noexcept
{
    return target == WorkflowPresentationTarget::Editor;
}

struct WorkflowCanvasPresentationPolicy
{
    WorkflowCanvasLod lod = WorkflowCanvasLod::Full;
    bool showSecondaryLine = true;
    bool showPortLabels = true;
    int portRadius = 6;
    int portHitRadius = 10;
    int connectionHitRadius = 6;
    int connectionWidth = 2;
    int selectionWidth = 3;
    int gridStepMultiplier = 1;
};

inline constexpr double kWorkflowFullLodZoom = 0.75;
inline constexpr double kWorkflowCompactLodZoom = 0.40;

[[nodiscard]] inline int ScaleWorkflowPixel(double dpiScale, int logicalPixels) noexcept
{
    if (!std::isfinite(dpiScale) || dpiScale <= 0.0) dpiScale = 1.0;
    return (std::max)(1, static_cast<int>(std::lround(logicalPixels * dpiScale)));
}

[[nodiscard]] inline WorkflowCanvasPresentationPolicy
ResolveWorkflowCanvasPresentation(double zoom, double dpiScale = 1.0) noexcept
{
    WorkflowCanvasPresentationPolicy policy;
    if (!std::isfinite(zoom)) zoom = 1.0;
    if (zoom >= kWorkflowFullLodZoom)
    {
        policy.lod = WorkflowCanvasLod::Full;
        policy.gridStepMultiplier = 1;
        policy.portRadius = ScaleWorkflowPixel(dpiScale, 6);
    }
    else if (zoom >= kWorkflowCompactLodZoom)
    {
        policy.lod = WorkflowCanvasLod::Compact;
        policy.gridStepMultiplier = 2;
        policy.portRadius = ScaleWorkflowPixel(dpiScale, 5);
    }
    else
    {
        policy.lod = WorkflowCanvasLod::Overview;
        policy.showSecondaryLine = false;
        policy.showPortLabels = false;
        policy.gridStepMultiplier = 4;
        policy.portRadius = ScaleWorkflowPixel(dpiScale, 4);
    }
    policy.portHitRadius = ScaleWorkflowPixel(dpiScale, 10);
    policy.connectionHitRadius = ScaleWorkflowPixel(dpiScale, 6);
    policy.connectionWidth = ScaleWorkflowPixel(dpiScale, 2);
    policy.selectionWidth = ScaleWorkflowPixel(dpiScale, 3);
    return policy;
}

[[nodiscard]] inline bool IsWithinWorkflowHitRadius(
    int deltaX, int deltaY, int radius) noexcept
{
    if (radius < 0) return false;
    const long long x = deltaX;
    const long long y = deltaY;
    const long long r = radius;
    return x * x + y * y <= r * r;
}

[[nodiscard]] inline bool ShouldShowWorkflowPortLabels(
    const WorkflowCanvasPresentationPolicy& policy, std::size_t portCount,
    int availableScreenWidth = 10000) noexcept
{
    if (!policy.showPortLabels) return false;
    const int requiredWidth = policy.portHitRadius * (portCount <= 2 ? 6 : 12);
    if (availableScreenWidth < requiredWidth) return false;
    return policy.lod == WorkflowCanvasLod::Full || portCount <= 2;
}

struct WorkflowPixelRect
{
    int left = 0, top = 0, right = 0, bottom = 0;
    [[nodiscard]] int Width() const noexcept { return (std::max)(right - left, 0); }
    [[nodiscard]] int Height() const noexcept { return (std::max)(bottom - top, 0); }
};

struct WorkflowNodeContentLayout
{
    WorkflowPixelRect title;
    WorkflowPixelRect secondary;
    WorkflowPixelRect status;
    WorkflowPixelRect inputLabels;
    WorkflowPixelRect outputLabels;
    bool showTitle = false;
    bool showSecondary = false;
    bool showStatus = false;
    bool showInputLabels = false;
    bool showOutputLabels = false;
};

[[nodiscard]] inline bool WorkflowPixelRectsOverlap(
    WorkflowPixelRect left, WorkflowPixelRect right) noexcept
{
    return left.left < right.right && left.right > right.left &&
        left.top < right.bottom && left.bottom > right.top;
}

[[nodiscard]] inline WorkflowNodeContentLayout ResolveWorkflowNodeContentLayout(
    WorkflowPixelRect node, const WorkflowCanvasPresentationPolicy& policy,
    std::size_t inputCount, std::size_t outputCount,
    double dpiScale = 1.0) noexcept
{
    WorkflowNodeContentLayout result;
    const int width = node.Width(), height = node.Height();
    const int pad = ScaleWorkflowPixel(dpiScale, 10);
    const int statusReserve = ScaleWorkflowPixel(dpiScale, 18);
    const int titleHeight = ScaleWorkflowPixel(dpiScale, 21);
    const int lineHeight = ScaleWorkflowPixel(dpiScale, 20);
    result.title = {node.left + pad, node.top + ScaleWorkflowPixel(dpiScale, 8),
        node.right - statusReserve, node.top + ScaleWorkflowPixel(dpiScale, 8) + titleHeight};
    result.showTitle = width >= ScaleWorkflowPixel(dpiScale, 42) &&
        height >= ScaleWorkflowPixel(dpiScale, 34);

    result.secondary = {node.left + pad, node.top + ScaleWorkflowPixel(dpiScale, 32),
        node.right - pad, node.top + ScaleWorkflowPixel(dpiScale, 32) + lineHeight};
    const std::size_t busiestSide = (std::max)(inputCount, outputCount);
    result.showSecondary = policy.showSecondaryLine && busiestSide <= 2 &&
        width >= ScaleWorkflowPixel(dpiScale, 96) &&
        height >= ScaleWorkflowPixel(dpiScale, 64);

    result.status = {node.left + pad,
        node.bottom - ScaleWorkflowPixel(dpiScale, 25),
        node.right - pad, node.bottom - ScaleWorkflowPixel(dpiScale, 6)};
    result.showStatus = policy.lod == WorkflowCanvasLod::Full &&
        (busiestSide == 0 || height >= ScaleWorkflowPixel(dpiScale, 150)) &&
        height >= ScaleWorkflowPixel(dpiScale, 104) &&
        !WorkflowPixelRectsOverlap(result.status, result.secondary);

    const int labelGap = policy.portRadius + ScaleWorkflowPixel(dpiScale, 4);
    const int center = node.left + width / 2;
    const int centerGap = ScaleWorkflowPixel(dpiScale, 5);
    result.inputLabels = {node.left + labelGap, node.top + titleHeight,
        center - centerGap, node.bottom - ScaleWorkflowPixel(dpiScale, 4)};
    result.outputLabels = {center + centerGap, node.top + titleHeight,
        node.right - labelGap, node.bottom - ScaleWorkflowPixel(dpiScale, 4)};
    const int minimumColumn = ScaleWorkflowPixel(dpiScale, 34);
    const bool labelsAllowed = policy.showPortLabels &&
        height >= ScaleWorkflowPixel(dpiScale, 62);
    result.showInputLabels = labelsAllowed && inputCount != 0 &&
        result.inputLabels.Width() >= minimumColumn;
    result.showOutputLabels = labelsAllowed && outputCount != 0 &&
        result.outputLabels.Width() >= minimumColumn;
    if (result.showInputLabels && result.showOutputLabels &&
        WorkflowPixelRectsOverlap(result.inputLabels, result.outputLabels))
        result.showOutputLabels = false;
    return result;
}

struct WorkflowSectionContentLayout
{
    WorkflowPixelRect header;
    WorkflowPixelRect title;
    bool showTitle = false;
};

[[nodiscard]] inline WorkflowSectionContentLayout ResolveWorkflowSectionContentLayout(
    WorkflowPixelRect section, WorkflowCanvasLod lod,
    double dpiScale = 1.0) noexcept
{
    const int headerHeight = ScaleWorkflowPixel(dpiScale,
        lod == WorkflowCanvasLod::Overview ? 22 : 30);
    const int inset = ScaleWorkflowPixel(dpiScale, 10);
    WorkflowSectionContentLayout result;
    result.header = {section.left, section.top, section.right,
        (std::min)(section.bottom, section.top + headerHeight)};
    result.title = {section.left + inset, section.top + ScaleWorkflowPixel(dpiScale, 4),
        section.right - inset, result.header.bottom - ScaleWorkflowPixel(dpiScale, 3)};
    result.showTitle = section.Width() >= ScaleWorkflowPixel(dpiScale, 48) &&
        result.title.Height() >= ScaleWorkflowPixel(dpiScale, 10);
    return result;
}

struct WorkflowExportRasterValidation
{
    bool valid = false;
    int width = 0;
    int height = 0;
    std::size_t stride = 0;
    std::size_t bytes = 0;
};

inline constexpr int kWorkflowExportMaximumDimension = 16384;
inline constexpr std::size_t kWorkflowExportMaximumPixels = 64ull * 1024ull * 1024ull;

[[nodiscard]] inline WorkflowExportRasterValidation ValidateWorkflowExportRaster(
    double width, double height) noexcept
{
    WorkflowExportRasterValidation result;
    if (!std::isfinite(width) || !std::isfinite(height) || width <= 0 || height <= 0 ||
        width > kWorkflowExportMaximumDimension || height > kWorkflowExportMaximumDimension)
        return result;
    const auto pixelWidth = static_cast<std::uint64_t>(std::ceil(width));
    const auto pixelHeight = static_cast<std::uint64_t>(std::ceil(height));
    if (pixelWidth == 0 || pixelHeight == 0 ||
        pixelWidth > kWorkflowExportMaximumDimension ||
        pixelHeight > kWorkflowExportMaximumDimension ||
        pixelHeight > kWorkflowExportMaximumPixels / pixelWidth)
        return result;
    const std::uint64_t pixels = pixelWidth * pixelHeight;
    if (pixels > kWorkflowExportMaximumPixels || pixelWidth > SIZE_MAX / 4u)
        return result;
    const std::size_t stride = static_cast<std::size_t>(pixelWidth) * 4u;
    if (pixelHeight > SIZE_MAX / stride) return result;
    result.valid = true;
    result.width = static_cast<int>(pixelWidth);
    result.height = static_cast<int>(pixelHeight);
    result.stride = stride;
    result.bytes = stride * static_cast<std::size_t>(pixelHeight);
    return result;
}

struct WorkflowWindowLayout
{
    WorkflowPixelRect left, canvas, right, upperAction, lowerAction;
};

struct WorkflowMaximizedBounds
{
    int positionX = 0;
    int positionY = 0;
    int width = 0;
    int height = 0;
};

[[nodiscard]] inline WorkflowMaximizedBounds CalculateWorkflowMaximizedBounds(
    WorkflowPixelRect monitor, WorkflowPixelRect workArea) noexcept
{
    const int clippedLeft = (std::clamp)(workArea.left, monitor.left, monitor.right);
    const int clippedTop = (std::clamp)(workArea.top, monitor.top, monitor.bottom);
    const int clippedRight = (std::clamp)(workArea.right, clippedLeft, monitor.right);
    const int clippedBottom = (std::clamp)(workArea.bottom, clippedTop, monitor.bottom);
    return {clippedLeft - monitor.left, clippedTop - monitor.top,
        clippedRight - clippedLeft, clippedBottom - clippedTop};
}

[[nodiscard]] inline WorkflowWindowLayout CalculateWorkflowWindowLayout(
    int clientWidth, int clientHeight, double dpiScale = 1.0,
    int actionButtonCount = 2,
    WorkspaceUI::Density density = WorkspaceUI::Current::density,
    double inspectorReveal = 1.0) noexcept
{
    clientWidth = (std::max)(clientWidth, 0);
    clientHeight = (std::max)(clientHeight, 0);
    const int leftWidth = (std::min)(ScaleWorkflowPixel(dpiScale, density==WorkspaceUI::Density::Compact?164:180), clientWidth / 4);
    const int rightWidth = static_cast<int>((std::min)(ScaleWorkflowPixel(dpiScale, density==WorkspaceUI::Density::Compact?250:280), clientWidth / 3)*(std::clamp)(inspectorReveal,0.0,1.0));
    const int separator = ScaleWorkflowPixel(dpiScale, 1);
    const int canvasLeft = (std::min)(leftWidth + separator, clientWidth);
    const int canvasRight = (std::max)(canvasLeft, clientWidth - rightWidth - separator);
    const int rightLeft = (std::min)(canvasRight + separator, clientWidth);
    const int sidePadding = ScaleWorkflowPixel(dpiScale, 14);
    const int bottomPadding = ScaleWorkflowPixel(dpiScale, 12);
    const int buttonHeight = ScaleWorkflowPixel(dpiScale, WorkspaceUI::ResolveMetrics(density).controlHeight);
    const int buttonGap = ScaleWorkflowPixel(dpiScale, 8);
    const int actionLeft = (std::min)(rightLeft + sidePadding, clientWidth);
    const int actionRight = (std::max)(actionLeft, clientWidth - sidePadding);
    const int lowerBottom = (std::max)(clientHeight - bottomPadding, 0);
    const int lowerTop = (std::max)(lowerBottom - buttonHeight, 0);
    const int upperBottom = (std::max)(lowerTop - buttonGap, 0);
    const int upperTop = (std::max)(upperBottom - buttonHeight, 0);
    const WorkflowPixelRect lowerAction{actionLeft, lowerTop,
        actionRight, lowerBottom};
    const WorkflowPixelRect upperAction = actionButtonCount >= 2
        ? WorkflowPixelRect{actionLeft, upperTop, actionRight, upperBottom}
        : WorkflowPixelRect{};
    return {{0, 0, leftWidth, clientHeight},
        {canvasLeft, 0, canvasRight, clientHeight},
        {rightLeft, 0, clientWidth, clientHeight},
        upperAction, actionButtonCount >= 1 ? lowerAction : WorkflowPixelRect{}};
}
}
