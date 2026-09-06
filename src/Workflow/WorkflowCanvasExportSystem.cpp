#include "Workflow/WorkflowCanvasExport.h"
#include "Workflow/WorkflowCanvasGdi.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <utility>

namespace Workflow
{
namespace
{
constexpr std::size_t kMaximumSvgDocumentBytes = 64u * 1024u * 1024u;
constexpr double kMaximumSvgLogicalDimension = 1'000'000.0;

RECT IntegerRect(WorkflowSceneRect rectangle) noexcept
{
    return {static_cast<LONG>(std::lround(rectangle.left)),
        static_cast<LONG>(std::lround(rectangle.top)),
        static_cast<LONG>(std::lround(rectangle.right)),
        static_cast<LONG>(std::lround(rectangle.bottom))};
}

COLORREF ColorRef(WorkflowSceneColor color, bool mask) noexcept
{
    return mask ? RGB(255, 255, 255) : RGB(color.red, color.green, color.blue);
}

std::wstring Wide(std::string_view value)
{
    if (value.empty()) return {};
    const int count = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS,
        value.data(), static_cast<int>(value.size()), nullptr, 0);
    if (count <= 0) return {};
    std::wstring result(static_cast<std::size_t>(count), L'\0');
    if (MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, value.data(),
        static_cast<int>(value.size()), result.data(), count) != count) return {};
    return result;
}

bool CreateTopDownDib(int width, int height, HBITMAP& bitmap,
    HDC& dc, void*& bits) noexcept;
void DrawWorkflowSceneGdiInternal(
    HDC dc, const WorkflowScene& scene, bool mask) noexcept;

WorkflowSceneRect CommandBounds(const WorkflowSceneCommand& command) noexcept
{
    WorkflowSceneRect bounds = command.rectangle;
    if (command.primitive == WorkflowScenePrimitive::CubicBezier ||
        command.primitive == WorkflowScenePrimitive::Polyline ||
        command.primitive == WorkflowScenePrimitive::Circle)
    {
        const std::size_t count = command.primitive == WorkflowScenePrimitive::Circle
            ? 1 : (std::min)(command.pointCount, command.points.size());
        if (count == 0) return {};
        bounds = {command.points[0].x, command.points[0].y,
            command.points[0].x, command.points[0].y};
        for (std::size_t index = 1; index < count; ++index)
        {
            bounds.left = (std::min)(bounds.left, command.points[index].x);
            bounds.top = (std::min)(bounds.top, command.points[index].y);
            bounds.right = (std::max)(bounds.right, command.points[index].x);
            bounds.bottom = (std::max)(bounds.bottom, command.points[index].y);
        }
        if (command.primitive == WorkflowScenePrimitive::Circle)
        {
            bounds.left -= command.radius;
            bounds.top -= command.radius;
            bounds.right += command.radius;
            bounds.bottom += command.radius;
        }
    }
    const double expansion = (std::max)(2.0, command.strokeWidth + 2.0);
    bounds.left -= expansion;
    bounds.top -= expansion;
    bounds.right += expansion;
    bounds.bottom += expansion;
    return bounds;
}

void TranslateCommand(WorkflowSceneCommand& command, double x, double y) noexcept
{
    command.rectangle.left -= x;
    command.rectangle.right -= x;
    command.rectangle.top -= y;
    command.rectangle.bottom -= y;
    command.gridOrigin.x -= x;
    command.gridOrigin.y -= y;
    for (auto& point : command.points)
    {
        point.x -= x;
        point.y -= y;
    }
    if (command.clip)
    {
        command.clip->left -= x;
        command.clip->right -= x;
        command.clip->top -= y;
        command.clip->bottom -= y;
    }
}

bool DrawTranslucentCommand(HDC destination,
    const WorkflowSceneCommand& sourceCommand, bool destinationMask) noexcept
{
    RECT clip{};
    if (GetClipBox(destination, &clip) == ERROR) return false;
    const WorkflowSceneRect logical = CommandBounds(sourceCommand);
    RECT bounds{static_cast<LONG>(std::floor(logical.left)),
        static_cast<LONG>(std::floor(logical.top)),
        static_cast<LONG>(std::ceil(logical.right)),
        static_cast<LONG>(std::ceil(logical.bottom))};
    RECT intersection{};
    if (!IntersectRect(&intersection, &clip, &bounds)) return true;
    const int width = intersection.right - intersection.left;
    const int height = intersection.bottom - intersection.top;
    if (width <= 0 || height <= 0) return true;

    HBITMAP colorBitmap = nullptr, maskBitmap = nullptr;
    HDC colorDc = nullptr, maskDc = nullptr;
    void* colorBits = nullptr, *maskBits = nullptr;
    if (!CreateTopDownDib(width, height, colorBitmap, colorDc, colorBits) ||
        !CreateTopDownDib(width, height, maskBitmap, maskDc, maskBits))
    {
        if (colorDc) DeleteDC(colorDc);
        if (colorBitmap) DeleteObject(colorBitmap);
        if (maskDc) DeleteDC(maskDc);
        if (maskBitmap) DeleteObject(maskBitmap);
        return false;
    }
    const HGDIOBJ oldColor = SelectObject(colorDc, colorBitmap);
    const HGDIOBJ oldMask = SelectObject(maskDc, maskBitmap);
    const std::size_t bytes = static_cast<std::size_t>(width) *
        static_cast<std::size_t>(height) * 4u;
    std::memset(colorBits, 0, bytes);
    std::memset(maskBits, 0, bytes);
    WorkflowSceneCommand command = sourceCommand;
    command.color.opacity = 1.0;
    TranslateCommand(command, intersection.left, intersection.top);
    WorkflowScene layer;
    layer.commands.push_back(std::move(command));
    DrawWorkflowSceneGdiInternal(colorDc, layer, false);
    DrawWorkflowSceneGdiInternal(maskDc, layer, true);
    GdiFlush();
    auto* color = static_cast<std::uint8_t*>(colorBits);
    const auto* coverage = static_cast<const std::uint8_t*>(maskBits);
    const double opacity = (std::clamp)(sourceCommand.color.opacity, 0.0, 1.0);
    for (std::size_t offset = 0; offset < bytes; offset += 4)
    {
        const unsigned mask = (std::max)({coverage[offset],
            coverage[offset + 1], coverage[offset + 2]});
        const unsigned alpha = static_cast<unsigned>(std::lround(mask * opacity));
        color[offset + 3] = static_cast<std::uint8_t>(alpha);
        if (destinationMask)
            color[offset] = color[offset + 1] = color[offset + 2] =
                static_cast<std::uint8_t>(alpha);
        else
            for (std::size_t channel = 0; channel < 3; ++channel)
                color[offset + channel] = static_cast<std::uint8_t>(
                    static_cast<unsigned>(color[offset + channel]) * alpha / 255u);
    }
    BLENDFUNCTION blend{AC_SRC_OVER, 0, 255, AC_SRC_ALPHA};
    const BOOL result = AlphaBlend(destination, intersection.left, intersection.top,
        width, height, colorDc, 0, 0, width, height, blend);
    SelectObject(colorDc, oldColor);
    SelectObject(maskDc, oldMask);
    DeleteDC(colorDc);
    DeleteDC(maskDc);
    DeleteObject(colorBitmap);
    DeleteObject(maskBitmap);
    return result != FALSE;
}

void DrawWorkflowSceneGdiInternal(
    HDC dc, const WorkflowScene& scene, bool mask) noexcept
{
    if (!dc) return;
    for (const auto& command : scene.commands)
    {
        if (command.color.opacity <= 0.0) continue;
        if (command.color.opacity < 0.999999)
        {
            (void)DrawTranslucentCommand(dc, command, mask);
            continue;
        }
        const int saved = SaveDC(dc);
        if (command.clip)
        {
            const RECT clip = IntegerRect(*command.clip);
            IntersectClipRect(dc, clip.left, clip.top, clip.right, clip.bottom);
        }
        const COLORREF color = ColorRef(command.color, mask);
        switch (command.primitive)
        {
        case WorkflowScenePrimitive::Grid:
        {
            if (command.gridSpacing < 1.0) break;
            const RECT clip = IntegerRect(command.rectangle);
            const double firstX = command.gridOrigin.x + std::ceil(
                (command.rectangle.left - command.gridOrigin.x) /
                command.gridSpacing) * command.gridSpacing;
            const double firstY = command.gridOrigin.y + std::ceil(
                (command.rectangle.top - command.gridOrigin.y) /
                command.gridSpacing) * command.gridSpacing;
            const HPEN pen = CreatePen(PS_SOLID,
                (std::max)(1, static_cast<int>(std::lround(command.strokeWidth))),
                color);
            const HGDIOBJ oldPen = SelectObject(dc, pen);
            for (double x = firstX; x < command.rectangle.right;
                x += command.gridSpacing)
            {
                const int pixel = static_cast<int>(std::lround(x));
                MoveToEx(dc, pixel, clip.top, nullptr);
                LineTo(dc, pixel, clip.bottom);
            }
            for (double y = firstY; y < command.rectangle.bottom;
                y += command.gridSpacing)
            {
                const int pixel = static_cast<int>(std::lround(y));
                MoveToEx(dc, clip.left, pixel, nullptr);
                LineTo(dc, clip.right, pixel);
            }
            SelectObject(dc, oldPen);
            DeleteObject(pen);
            break;
        }
        case WorkflowScenePrimitive::FilledRectangle:
        {
            const RECT rectangle = IntegerRect(command.rectangle);
            const HBRUSH brush = CreateSolidBrush(color);
            FillRect(dc, &rectangle, brush);
            DeleteObject(brush);
            break;
        }
        case WorkflowScenePrimitive::StrokedRectangle:
        {
            const RECT rectangle = IntegerRect(command.rectangle);
            const HPEN pen = CreatePen(PS_SOLID,
                (std::max)(1, static_cast<int>(std::lround(command.strokeWidth))), color);
            const HGDIOBJ oldPen = SelectObject(dc, pen);
            const HGDIOBJ oldBrush = SelectObject(dc, GetStockObject(NULL_BRUSH));
            Rectangle(dc, rectangle.left, rectangle.top,
                rectangle.right, rectangle.bottom);
            SelectObject(dc, oldBrush);
            SelectObject(dc, oldPen);
            DeleteObject(pen);
            break;
        }
        case WorkflowScenePrimitive::CubicBezier:
        {
            const HPEN pen = CreatePen(PS_SOLID,
                (std::max)(1, static_cast<int>(std::lround(command.strokeWidth))), color);
            const HGDIOBJ oldPen = SelectObject(dc, pen);
            POINT points[4]{};
            for (std::size_t index = 0; index < 4; ++index)
                points[index] = {static_cast<LONG>(std::lround(command.points[index].x)),
                    static_cast<LONG>(std::lround(command.points[index].y))};
            PolyBezier(dc, points, 4);
            SelectObject(dc, oldPen);
            DeleteObject(pen);
            break;
        }
        case WorkflowScenePrimitive::Polyline:
        {
            if (command.pointCount < 2 ||
                command.pointCount > command.points.size()) break;
            const HPEN pen = CreatePen(PS_SOLID,
                (std::max)(1, static_cast<int>(std::lround(command.strokeWidth))), color);
            const HGDIOBJ oldPen = SelectObject(dc, pen);
            std::array<POINT, 6> points{};
            for (std::size_t index = 0; index < command.pointCount; ++index)
                points[index] = {static_cast<LONG>(std::lround(command.points[index].x)),
                    static_cast<LONG>(std::lround(command.points[index].y))};
            Polyline(dc, points.data(), static_cast<int>(command.pointCount));
            SelectObject(dc, oldPen);
            DeleteObject(pen);
            break;
        }
        case WorkflowScenePrimitive::Circle:
        {
            const int x = static_cast<int>(std::lround(command.points[0].x));
            const int y = static_cast<int>(std::lround(command.points[0].y));
            const int radius = (std::max)(1,
                static_cast<int>(std::lround(command.radius)));
            const HBRUSH brush = CreateSolidBrush(color);
            const HGDIOBJ oldBrush = SelectObject(dc, brush);
            Ellipse(dc, x - radius, y - radius, x + radius + 1, y + radius + 1);
            SelectObject(dc, oldBrush);
            DeleteObject(brush);
            break;
        }
        case WorkflowScenePrimitive::Text:
        {
            const std::wstring text = Wide(command.text);
            if (text.empty()) break;
            RECT rectangle = IntegerRect(command.rectangle);
            const int fontHeight = -(std::max)(1,
                static_cast<int>(std::lround(command.fontSize)));
            const HFONT font = CreateFontW(fontHeight, 0, 0, 0, FW_NORMAL,
                FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
            const HGDIOBJ oldFont = font ? SelectObject(dc, font) : nullptr;
            SetTextColor(dc, color);
            SetBkMode(dc, TRANSPARENT);
            UINT flags = DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX;
            flags |= command.textAlignment == WorkflowSceneTextAlignment::Right
                ? DT_RIGHT : DT_LEFT;
            DrawTextW(dc, text.c_str(), static_cast<int>(text.size()),
                &rectangle, flags);
            if (oldFont) SelectObject(dc, oldFont);
            if (font) DeleteObject(font);
            break;
        }
        }
        RestoreDC(dc, saved);
    }
}

bool CreateTopDownDib(int width, int height, HBITMAP& bitmap,
    HDC& dc, void*& bits) noexcept
{
    BITMAPINFO info{};
    info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    info.bmiHeader.biWidth = width;
    info.bmiHeader.biHeight = -height;
    info.bmiHeader.biPlanes = 1;
    info.bmiHeader.biBitCount = 32;
    info.bmiHeader.biCompression = BI_RGB;
    const HDC screen = GetDC(nullptr);
    bitmap = CreateDIBSection(screen, &info, DIB_RGB_COLORS,
        &bits, nullptr, 0);
    dc = bitmap ? CreateCompatibleDC(screen) : nullptr;
    if (screen) ReleaseDC(nullptr, screen);
    return bitmap && dc && bits;
}

std::string Number(double value)
{
    if (!std::isfinite(value)) return {};
    std::ostringstream stream;
    stream << std::fixed << std::setprecision(3) << value;
    std::string result = stream.str();
    while (result.size() > 1 && result.back() == '0') result.pop_back();
    if (!result.empty() && result.back() == '.') result.pop_back();
    if (result == "-0") result = "0";
    return result;
}

std::string ColorHex(WorkflowSceneColor color)
{
    std::ostringstream stream;
    stream << '#' << std::uppercase << std::hex << std::setfill('0')
        << std::setw(2) << static_cast<int>(color.red)
        << std::setw(2) << static_cast<int>(color.green)
        << std::setw(2) << static_cast<int>(color.blue);
    return stream.str();
}

bool IsValidUtf8(std::string_view value) noexcept
{
    std::size_t index = 0;
    while (index < value.size())
    {
        const auto lead = static_cast<unsigned char>(value[index]);
        std::size_t length = 0;
        std::uint32_t codePoint = 0;
        if (lead <= 0x7F) { length = 1; codePoint = lead; }
        else if ((lead & 0xE0) == 0xC0) { length = 2; codePoint = lead & 0x1F; }
        else if ((lead & 0xF0) == 0xE0) { length = 3; codePoint = lead & 0x0F; }
        else if ((lead & 0xF8) == 0xF0) { length = 4; codePoint = lead & 0x07; }
        else return false;
        if (index + length > value.size()) return false;
        for (std::size_t offset = 1; offset < length; ++offset)
        {
            const auto next = static_cast<unsigned char>(value[index + offset]);
            if ((next & 0xC0) != 0x80) return false;
            codePoint = (codePoint << 6) | (next & 0x3F);
        }
        if ((length == 2 && codePoint < 0x80) ||
            (length == 3 && codePoint < 0x800) ||
            (length == 4 && codePoint < 0x10000) ||
            codePoint > 0x10FFFF || (codePoint >= 0xD800 && codePoint <= 0xDFFF))
            return false;
        index += length;
    }
    return true;
}

std::string EscapeXml(std::string_view value)
{
    std::string result;
    result.reserve(value.size());
    for (const char character : value)
        switch (character)
        {
        case '&': result += "&amp;"; break;
        case '<': result += "&lt;"; break;
        case '>': result += "&gt;"; break;
        case '\"': result += "&quot;"; break;
        case '\'': result += "&apos;"; break;
        default: result += character; break;
        }
    return result;
}

const char* RoleName(WorkflowSceneRole role) noexcept
{
    switch (role)
    {
    case WorkflowSceneRole::Grid: return "grid";
    case WorkflowSceneRole::Section: return "section";
    case WorkflowSceneRole::Connection: return "connection";
    case WorkflowSceneRole::Node: return "node";
    }
    return "scene";
}

void AppendOpacity(std::string& output, const char* attribute, double opacity)
{
    if (opacity >= 0.999999) return;
    output += ' ';
    output += attribute;
    output += "=\"";
    output += Number((std::clamp)(opacity, 0.0, 1.0));
    output += "\"";
}

bool IsFiniteCommand(const WorkflowSceneCommand& command) noexcept
{
    if (!command.rectangle.IsFinite() || !std::isfinite(command.strokeWidth) ||
        !std::isfinite(command.radius) || !std::isfinite(command.gridSpacing) ||
        !std::isfinite(command.fontSize) || !std::isfinite(command.color.opacity))
        return false;
    if (command.pointCount > command.points.size()) return false;
    for (const auto& point : command.points)
        if (!std::isfinite(point.x) || !std::isfinite(point.y)) return false;
    return !command.clip || command.clip->IsFinite();
}
}

void DrawWorkflowSceneGdi(HDC dc, const WorkflowScene& scene) noexcept
{
    DrawWorkflowSceneGdiInternal(dc, scene, false);
}

bool RasterizeWorkflowSceneBgra(const WorkflowExportPlan& plan,
    const WorkflowExportOptions& options, const WorkflowScene& scene,
    std::vector<std::uint8_t>& pixels) noexcept
{
    pixels.clear();
    if (options.format != WorkflowExportFormat::Png ||
        plan.status != WorkflowExportPlanStatus::Ready || !plan.raster.valid)
        return false;
    HBITMAP bitmap = nullptr, maskBitmap = nullptr;
    HDC dc = nullptr, maskDc = nullptr;
    void* bits = nullptr, *maskBits = nullptr;
    if (!CreateTopDownDib(plan.raster.width, plan.raster.height,
        bitmap, dc, bits)) return false;
    HGDIOBJ oldBitmap = SelectObject(dc, bitmap);
    std::memset(bits, 0, plan.raster.bytes);
    const RECT canvas{0, 0, plan.raster.width, plan.raster.height};
    if (options.background == WorkflowExportBackground::Editor)
    {
        const HBRUSH background = CreateSolidBrush(RGB(25, 27, 32));
        FillRect(dc, &canvas, background);
        DeleteObject(background);
    }
    DrawWorkflowSceneGdiInternal(dc, scene, false);
    GdiFlush();
    pixels.assign(static_cast<const std::uint8_t*>(bits),
        static_cast<const std::uint8_t*>(bits) + plan.raster.bytes);
    if (options.background == WorkflowExportBackground::Editor)
    {
        for (std::size_t offset = 3; offset < pixels.size(); offset += 4)
            pixels[offset] = 255;
    }
    else if (CreateTopDownDib(plan.raster.width, plan.raster.height,
        maskBitmap, maskDc, maskBits))
    {
        HGDIOBJ oldMaskBitmap = SelectObject(maskDc, maskBitmap);
        std::memset(maskBits, 0, plan.raster.bytes);
        DrawWorkflowSceneGdiInternal(maskDc, scene, true);
        GdiFlush();
        const auto* mask = static_cast<const std::uint8_t*>(maskBits);
        for (std::size_t offset = 0; offset < pixels.size(); offset += 4)
        {
            const unsigned alpha = (std::max)({mask[offset],
                mask[offset + 1], mask[offset + 2]});
            pixels[offset + 3] = static_cast<std::uint8_t>(alpha);
            if (alpha > 0 && alpha < 255)
                for (std::size_t channel = 0; channel < 3; ++channel)
                    pixels[offset + channel] = static_cast<std::uint8_t>(
                        (std::min)(255u,
                            static_cast<unsigned>(pixels[offset + channel]) * 255u /
                            alpha));
        }
        SelectObject(maskDc, oldMaskBitmap);
    }
    else
    {
        pixels.clear();
    }
    SelectObject(dc, oldBitmap);
    if (maskDc) DeleteDC(maskDc);
    if (maskBitmap) DeleteObject(maskBitmap);
    DeleteDC(dc);
    DeleteObject(bitmap);
    return !pixels.empty();
}

bool BuildWorkflowSvgDocument(const WorkflowExportPlan& plan,
    const WorkflowExportOptions& options, const WorkflowScene& scene,
    std::string& document)
{
    document.clear();
    if (options.format != WorkflowExportFormat::Svg ||
        plan.status != WorkflowExportPlanStatus::Ready ||
        !std::isfinite(plan.logicalWidth) || !std::isfinite(plan.logicalHeight) ||
        plan.logicalWidth <= 0 || plan.logicalHeight <= 0 ||
        plan.logicalWidth > kMaximumSvgLogicalDimension ||
        plan.logicalHeight > kMaximumSvgLogicalDimension)
        return false;
    for (const auto& command : scene.commands)
        if (!IsFiniteCommand(command) ||
            (command.primitive == WorkflowScenePrimitive::Text &&
                !IsValidUtf8(command.text))) return false;
    if (scene.commands.size() >
        (kMaximumSvgDocumentBytes - 4096u) / 160u) return false;

    const std::string width = Number(plan.logicalWidth);
    const std::string height = Number(plan.logicalHeight);
    if (width.empty() || height.empty()) return false;
    std::string output;
    output.reserve(4096 + scene.commands.size() * 160);
    output += "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n";
    output += "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"" + width +
        "\" height=\"" + height + "\" viewBox=\"0 0 " + width + ' ' + height +
        "\" role=\"img\">\n";

    bool hasDefinitions = false;
    for (const auto& command : scene.commands)
        if ((options.showGrid && command.primitive == WorkflowScenePrimitive::Grid) ||
            command.clip) { hasDefinitions = true; break; }
    if (hasDefinitions)
    {
        output += "<defs>\n";
        bool gridDefined = false;
        std::size_t clipIndex = 0;
        for (const auto& command : scene.commands)
        {
            if (options.showGrid && !gridDefined &&
                command.primitive == WorkflowScenePrimitive::Grid)
            {
                const double spacing = command.gridSpacing;
                if (spacing <= 0) return false;
                double x = std::fmod(command.gridOrigin.x, spacing);
                double y = std::fmod(command.gridOrigin.y, spacing);
                if (x < 0) x += spacing;
                if (y < 0) y += spacing;
                output += "<pattern id=\"workflow-grid\" patternUnits=\"userSpaceOnUse\" x=\"" +
                    Number(x) + "\" y=\"" + Number(y) + "\" width=\"" +
                    Number(spacing) + "\" height=\"" + Number(spacing) + "\">";
                output += "<path d=\"M 0 0 H " + Number(spacing) +
                    " M 0 0 V " + Number(spacing) + "\" fill=\"none\" stroke=\"" +
                    ColorHex(command.color) + "\" stroke-width=\"" +
                    Number(command.strokeWidth) + "\"/>";
                output += "</pattern>\n";
                gridDefined = true;
            }
            if (command.clip)
            {
                const auto& clip = *command.clip;
                output += "<clipPath id=\"workflow-clip-" +
                    std::to_string(clipIndex++) + "\"><rect x=\"" + Number(clip.left) +
                    "\" y=\"" + Number(clip.top) + "\" width=\"" +
                    Number(clip.Width()) + "\" height=\"" + Number(clip.Height()) +
                    "\"/></clipPath>\n";
            }
        }
        output += "</defs>\n";
    }

    if (options.background == WorkflowExportBackground::Editor)
        output += "<rect data-role=\"background\" x=\"0\" y=\"0\" width=\"" +
            width + "\" height=\"" + height + "\" fill=\"#191B20\"/>\n";

    std::size_t clipIndex = 0;
    for (const auto& command : scene.commands)
    {
        const std::string role = RoleName(command.role);
        const std::string color = ColorHex(command.color);
        std::string clipAttribute;
        if (command.clip)
            clipAttribute = " clip-path=\"url(#workflow-clip-" +
                std::to_string(clipIndex++) + ")\"";
        switch (command.primitive)
        {
        case WorkflowScenePrimitive::Grid:
            if (options.showGrid)
                output += "<rect data-role=\"grid\" x=\"" +
                    Number(command.rectangle.left) + "\" y=\"" +
                    Number(command.rectangle.top) + "\" width=\"" +
                    Number(command.rectangle.Width()) + "\" height=\"" +
                    Number(command.rectangle.Height()) +
                    "\" fill=\"url(#workflow-grid)\"/>\n";
            break;
        case WorkflowScenePrimitive::FilledRectangle:
            output += "<rect data-role=\"" + role + "\" x=\"" +
                Number(command.rectangle.left) + "\" y=\"" +
                Number(command.rectangle.top) + "\" width=\"" +
                Number(command.rectangle.Width()) + "\" height=\"" +
                Number(command.rectangle.Height()) + "\" fill=\"" + color + "\"";
            AppendOpacity(output, "fill-opacity", command.color.opacity);
            output += clipAttribute + "/>\n";
            break;
        case WorkflowScenePrimitive::StrokedRectangle:
            output += "<rect data-role=\"" + role + "\" x=\"" +
                Number(command.rectangle.left) + "\" y=\"" +
                Number(command.rectangle.top) + "\" width=\"" +
                Number(command.rectangle.Width()) + "\" height=\"" +
                Number(command.rectangle.Height()) + "\" fill=\"none\" stroke=\"" +
                color + "\" stroke-width=\"" + Number(command.strokeWidth) + "\"";
            AppendOpacity(output, "stroke-opacity", command.color.opacity);
            output += clipAttribute + "/>\n";
            break;
        case WorkflowScenePrimitive::CubicBezier:
            output += "<path data-role=\"connection\" d=\"M " +
                Number(command.points[0].x) + ' ' + Number(command.points[0].y) +
                " C " + Number(command.points[1].x) + ' ' + Number(command.points[1].y) +
                ' ' + Number(command.points[2].x) + ' ' + Number(command.points[2].y) +
                ' ' + Number(command.points[3].x) + ' ' + Number(command.points[3].y) +
                "\" fill=\"none\" stroke=\"" + color + "\" stroke-width=\"" +
                Number(command.strokeWidth) + "\"";
            AppendOpacity(output, "stroke-opacity", command.color.opacity);
            output += "/>\n";
            break;
        case WorkflowScenePrimitive::Polyline:
            if (command.pointCount < 2 ||
                command.pointCount > command.points.size()) return false;
            output += "<path data-role=\"connection\" d=\"M " +
                Number(command.points[0].x) + ' ' + Number(command.points[0].y);
            for (std::size_t index = 1; index < command.pointCount; ++index)
                output += " L " + Number(command.points[index].x) + ' ' +
                    Number(command.points[index].y);
            output += "\" fill=\"none\" stroke=\"" + color +
                "\" stroke-width=\"" + Number(command.strokeWidth) + "\"";
            AppendOpacity(output, "stroke-opacity", command.color.opacity);
            output += "/>\n";
            break;
        case WorkflowScenePrimitive::Circle:
            output += "<circle data-role=\"" + role + "-port\" cx=\"" +
                Number(command.points[0].x) + "\" cy=\"" +
                Number(command.points[0].y) + "\" r=\"" + Number(command.radius) +
                "\" fill=\"" + color + "\"";
            AppendOpacity(output, "fill-opacity", command.color.opacity);
            output += clipAttribute + "/>\n";
            break;
        case WorkflowScenePrimitive::Text:
        {
            const bool right = command.textAlignment == WorkflowSceneTextAlignment::Right;
            const double x = right ? command.rectangle.right : command.rectangle.left;
            const double y = command.rectangle.top + command.fontSize;
            output += "<text data-role=\"" + role + "-text\" x=\"" + Number(x) +
                "\" y=\"" + Number(y) + "\" fill=\"" + color +
                "\" font-family=\"Segoe UI, Microsoft JhengHei, Yu Gothic UI, sans-serif\" font-size=\"" +
                Number(command.fontSize) + "\" text-anchor=\"" +
                (right ? "end" : "start") + "\"";
            AppendOpacity(output, "fill-opacity", command.color.opacity);
            output += clipAttribute + '>' + EscapeXml(command.text) + "</text>\n";
            break;
        }
        }
        if (output.size() > kMaximumSvgDocumentBytes) return false;
    }
    output += "</svg>\n";
    if (output.size() > kMaximumSvgDocumentBytes ||
        output.find("<image") != std::string::npos) return false;
    document = std::move(output);
    return true;
}

bool WriteWorkflowSvgUtf8(
    const std::wstring& path, std::string_view document) noexcept
{
    if (path.empty() || document.empty() ||
        document.size() > kMaximumSvgDocumentBytes) return false;
    try
    {
        std::ofstream output(std::filesystem::path(path),
            std::ios::binary | std::ios::trunc);
        output.write(document.data(), static_cast<std::streamsize>(document.size()));
        return output.good();
    }
    catch (...)
    {
        return false;
    }
}
}
