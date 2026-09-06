#include "Workflow/WorkflowCanvasExport.h"

#include <windows.h>
#include <wincodec.h>
#include <wrl/client.h>

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <limits>
#include <utility>

namespace Workflow
{
namespace
{
using Microsoft::WRL::ComPtr;

struct ComGuard
{
    HRESULT result = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    ~ComGuard() { if (SUCCEEDED(result)) CoUninitialize(); }
};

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
        const auto source = FindPortAnchor(model,
            connection.sourceNodeId, connection.sourcePortId);
        const auto target = FindPortAnchor(model,
            connection.targetNodeId, connection.targetPortId);
        if (!source || !target) continue;
        const auto route = CalculateWorkflowConnectionRoute(
            *source, *target, model.ConnectionStyle(id));
        for (std::size_t index = 0; index < route.pointCount; ++index)
            bounds = UnionWorkflowBounds(bounds, PointBounds(route.points[index]));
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
    if (path.empty() || !pixels || width <= 0 || height <= 0 ||
        stride < static_cast<std::size_t>(width) * 4u ||
        stride > (std::numeric_limits<UINT>::max)()) return false;
    ComGuard com;
    if (FAILED(com.result) && com.result != RPC_E_CHANGED_MODE) return false;
    ComPtr<IWICImagingFactory> factory;
    if (FAILED(CoCreateInstance(CLSID_WICImagingFactory, nullptr,
        CLSCTX_INPROC_SERVER, IID_PPV_ARGS(factory.GetAddressOf())))) return false;
    ComPtr<IWICStream> stream;
    if (FAILED(factory->CreateStream(stream.GetAddressOf())) ||
        FAILED(stream->InitializeFromFilename(path.c_str(), GENERIC_WRITE))) return false;
    ComPtr<IWICBitmapEncoder> encoder;
    if (FAILED(factory->CreateEncoder(GUID_ContainerFormatPng, nullptr,
        encoder.GetAddressOf())) || FAILED(encoder->Initialize(
            stream.Get(), WICBitmapEncoderNoCache))) return false;
    ComPtr<IWICBitmapFrameEncode> frame;
    ComPtr<IPropertyBag2> properties;
    if (FAILED(encoder->CreateNewFrame(frame.GetAddressOf(),
        properties.GetAddressOf())) || FAILED(frame->Initialize(properties.Get())) ||
        FAILED(frame->SetSize(static_cast<UINT>(width), static_cast<UINT>(height))))
        return false;
    WICPixelFormatGUID format = GUID_WICPixelFormat32bppBGRA;
    if (FAILED(frame->SetPixelFormat(&format)) ||
        format != GUID_WICPixelFormat32bppBGRA) return false;
    const std::size_t bytes = stride * static_cast<std::size_t>(height);
    if (bytes > (std::numeric_limits<UINT>::max)()) return false;
    return SUCCEEDED(frame->WritePixels(static_cast<UINT>(height),
        static_cast<UINT>(stride), static_cast<UINT>(bytes),
        const_cast<BYTE*>(pixels))) && SUCCEEDED(frame->Commit()) &&
        SUCCEEDED(encoder->Commit());
}
}
