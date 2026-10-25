#include "Workflow/WorkflowCanvasExport.h"
#include "Application/RasterImageExport.h"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <limits>
#include <utility>

namespace Workflow
{
namespace
{
std::optional<WorkflowPoint> FindPortAnchor(const WorkflowCanvasModel& model,
    const NodeId& nodeId, const PortId& portId) noexcept
{
    const auto presentation = model.Presentations().find(nodeId);
    const WorkflowNode* node = model.Runtime().Graph().FindNode(nodeId);
    const PortDescriptor* selected = node ? node->FindPort(portId) : nullptr;
    if (presentation == model.Presentations().end() || !node || !selected)
        return std::nullopt;
    std::size_t index = 0, count = 0;
    for (const auto& port : node->Ports())
        if (port.direction == selected->direction)
        {
            if (port.id == selected->id) index = count;
            ++count;
        }
    return CalculateNodePortAnchor(
        presentation->second, selected->direction, index, count,
        selected->side);
}

WorkflowRect PointBounds(WorkflowPoint point) noexcept
{
    return {point.x, point.y, point.x, point.y};
}

constexpr double kMaximumSvgLogicalDimension = 1'000'000.0;

WorkflowExportPlan CalculatePlan(const WorkflowCanvasModel& model,
    double scale, double padding, bool raster) noexcept
{
    WorkflowExportPlan result;
    result.scale = scale;
    result.padding = padding;
    if (!std::isfinite(scale) || scale <= 0 || !std::isfinite(padding) || padding < 0)
    {
        result.status = WorkflowExportPlanStatus::InvalidBounds;
        return result;
    }
    std::optional<WorkflowRect> bounds = model.ContentBounds();
    if (!bounds)
    {
        result.status = WorkflowExportPlanStatus::Empty;
        return result;
    }
    for (const auto& [id, connection] : model.Runtime().Graph().Connections())
    {
        (void)id;
        const auto presentation = ResolveWorkflowConnectionPresentation(
            model, connection, WorkflowSceneTransform{});
        if (!presentation.visible) continue;
        const auto includeRoute = [&](const WorkflowConnectionRoute& route)
        {
            for (std::size_t index = 0; index < route.pointCount; ++index)
                bounds = UnionWorkflowBounds(bounds, PointBounds(route.points[index]));
        };
        if (presentation.curveSegments.empty()) includeRoute(presentation.route);
        else for (const auto& segment : presentation.curveSegments) includeRoute(segment);
    }
    if (!bounds || !bounds->IsValid())
    {
        result.status = WorkflowExportPlanStatus::InvalidBounds;
        return result;
    }
    result.worldBounds = *bounds;
    result.logicalWidth = (bounds->right - bounds->left) + 2.0 * padding;
    result.logicalHeight = (bounds->bottom - bounds->top) + 2.0 * padding;
    if (!std::isfinite(result.logicalWidth) || !std::isfinite(result.logicalHeight) ||
        result.logicalWidth <= 0 || result.logicalHeight <= 0)
    {
        result.status = WorkflowExportPlanStatus::InvalidBounds;
        return result;
    }
    if (raster)
    {
        result.raster = ValidateWorkflowExportRaster(
            result.logicalWidth * scale, result.logicalHeight * scale);
        result.status = result.raster.valid
            ? WorkflowExportPlanStatus::Ready : WorkflowExportPlanStatus::TooLarge;
    }
    else if (result.logicalWidth > kMaximumSvgLogicalDimension ||
        result.logicalHeight > kMaximumSvgLogicalDimension)
    {
        result.status = WorkflowExportPlanStatus::TooLarge;
    }
    else
    {
        result.status = WorkflowExportPlanStatus::Ready;
    }
    return result;
}
}

bool IsWorkflowExportRasterScaleEnabled(
    const WorkflowExportOptions& options) noexcept
{
    return options.format == WorkflowExportFormat::Png;
}

int EffectiveWorkflowExportRasterScale(
    const WorkflowExportOptions& options) noexcept
{
    if (!IsWorkflowExportRasterScaleEnabled(options)) return 1;
    return options.rasterScale == 2 ? 2 : 1;
}

std::wstring_view WorkflowExportExtension(WorkflowExportFormat format) noexcept
{
    return format == WorkflowExportFormat::Svg ? L"svg" : L"png";
}

std::wstring EnsureWorkflowExportExtension(
    std::wstring path, WorkflowExportFormat format)
{
    if (path.empty()) return path;
    std::filesystem::path result(std::move(path));
    result.replace_extension(std::wstring(L".") +
        std::wstring(WorkflowExportExtension(format)));
    return result.wstring();
}

WorkflowExportPlan CalculateWorkflowExportPlan(const WorkflowCanvasModel& model,
    const WorkflowExportOptions& options, double padding) noexcept
{
    return CalculatePlan(model,
        static_cast<double>(EffectiveWorkflowExportRasterScale(options)), padding,
        options.format == WorkflowExportFormat::Png);
}

WorkflowExportPlan CalculateWorkflowExportPlan(const WorkflowCanvasModel& model,
    double scale, double padding) noexcept
{
    return CalculatePlan(model, scale, padding, true);
}

bool EncodeWorkflowPngBgra(const std::wstring& path, int width, int height,
    const std::uint8_t* pixels, std::size_t stride) noexcept
{
    return Application::EncodePngBgra(path, width, height, pixels, stride);
}
}
