#include "Standalone/StandaloneSvgRenderBackend.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <sstream>

namespace
{
HFONT CreateMeasureFont(const TextStyle& style)
{
    const int height = -(std::max)(1, static_cast<int>(std::lround(
        style.fontSize)));
    return CreateFontW(height, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        DEFAULT_QUALITY, DEFAULT_PITCH,
        style.fontFamily.empty() ? L"Microsoft JhengHei UI" :
            style.fontFamily.c_str());
}
}

namespace Standalone
{
SvgRenderBackend::SvgRenderBackend(int width, int height,
    std::uint32_t backgroundRgb, bool transparentBackground)
    : width_((std::max)(1, width)), height_((std::max)(1, height))
{
    if (!transparentBackground)
    {
        const float red = static_cast<float>((backgroundRgb >> 16u) & 0xffu) /
            255.0f;
        const float green = static_cast<float>((backgroundRgb >> 8u) & 0xffu) /
            255.0f;
        const float blue = static_cast<float>(backgroundRgb & 0xffu) / 255.0f;
        content_ += "<rect width=\"100%\" height=\"100%\" fill=\"" +
            Color(red, green, blue) + "\"/>\n";
    }
    SetViewport(0.0f, 0.0f, static_cast<float>(width_),
        static_cast<float>(height_));
}

void SvgRenderBackend::SetViewport(float x, float y, float width, float height)
{
    SetViewportClipped(x,y,x,y,width,height);
}

void SvgRenderBackend::SetViewportClipped(float originX,float originY,
    float clipX,float clipY,float clipWidth,float clipHeight)
{
    originX_ = originX;
    originY_ = originY;
    activeClipId_ = "clip" + std::to_string(++nextClipId_);
    definitions_ += "<clipPath id=\"" + activeClipId_ + "\"><rect x=\"" +
        Number(clipX) + "\" y=\"" + Number(clipY) + "\" width=\"" +
        Number((std::max)(0.0f, clipWidth)) + "\" height=\"" +
        Number((std::max)(0.0f, clipHeight)) + "\"/></clipPath>\n";
}

void SvgRenderBackend::DrawColoredPrimitives(RenderPrimitiveType type,
    const RenderColorVertex* vertices, std::size_t vertexCount)
{
    if (!vertices || !IsValidRenderPrimitiveCount(type, vertexCount)) return;
    const std::size_t stride = type == RenderPrimitiveType::TriangleList ? 3u : 4u;
    for (std::size_t start = 0; start < vertexCount; start += stride)
    {
        content_ += "<polygon points=\"";
        for (std::size_t index = 0; index < stride; ++index)
        {
            if (index != 0) content_ += " ";
            content_ += Number(vertices[start + index].x + originX_) + "," +
                Number(vertices[start + index].y + originY_);
        }
        const auto& color = vertices[start];
        content_ += "\" fill=\"" + Color(color.r, color.g, color.b) + "\"";
        const float alpha = (std::clamp)(color.a, 0.0f, 1.0f);
        if (alpha < 0.999f) content_ += " fill-opacity=\"" + Number(alpha) + "\"";
        content_ += ClipAttribute() + "/>\n";
    }
}

TextMetrics SvgRenderBackend::MeasureText(std::wstring_view text,
    const TextStyle& style)
{
    TextMetrics result;
    HDC dc = CreateCompatibleDC(nullptr);
    HFONT font = CreateMeasureFont(style);
    if (!dc || !font)
    {
        if (font) DeleteObject(font);
        if (dc) DeleteDC(dc);
        result.width = static_cast<float>(text.size()) * style.fontSize * .58f;
        result.height = style.fontSize * 1.2f;
        result.baseline = style.fontSize;
        return result;
    }
    const HGDIOBJ oldFont = SelectObject(dc, font);
    SIZE size{};
    GetTextExtentPoint32W(dc, text.data(), static_cast<int>(text.size()), &size);
    TEXTMETRICW metrics{};
    GetTextMetricsW(dc, &metrics);
    result = {static_cast<float>(size.cx), static_cast<float>(size.cy),
        static_cast<float>(metrics.tmAscent)};
    SelectObject(dc, oldFont);
    DeleteObject(font);
    DeleteDC(dc);
    return result;
}

bool SvgRenderBackend::DrawFormalText(const TextDrawCommand& command)
{
    if (command.text.empty()) return true;
    const auto metrics = MeasureText(command.text, command.style);
    double x = command.position.x + originX_;
    double y = command.position.y + originY_;
    const char* anchor = "start";
    if (command.style.horizontalAlignment == TextHorizontalAlignment::Center)
        anchor = "middle";
    else if (command.style.horizontalAlignment == TextHorizontalAlignment::Right)
        anchor = "end";
    if (command.style.verticalAlignment == TextVerticalAlignment::Top)
        y += metrics.baseline;
    else if (command.style.verticalAlignment == TextVerticalAlignment::Middle)
        y += metrics.baseline - metrics.height * .5;
    else
        y += metrics.baseline - metrics.height;
    const auto color = command.style.color;
    const float red = static_cast<float>((color >> 16u) & 0xffu) / 255.0f;
    const float green = static_cast<float>((color >> 8u) & 0xffu) / 255.0f;
    const float blue = static_cast<float>(color & 0xffu) / 255.0f;
    content_ += "<text x=\"" + Number(x) + "\" y=\"" + Number(y) +
        "\" text-anchor=\"" + anchor + "\" font-family=\"" +
        Escape(Utf8(command.style.fontFamily)) + "\" font-size=\"" +
        Number(command.style.fontSize) + "\" fill=\"" +
        Color(red, green, blue) + "\"";
    const double alpha = (std::clamp)(command.style.opacity *
        command.style.renderAlpha, 0.0f, 1.0f);
    if (alpha < .999) content_ += " fill-opacity=\"" + Number(alpha) + "\"";
    if (std::abs(command.style.rotationRadians) > .01f)
    {
        const double degrees = command.style.rotationRadians *
            57.29577951308232;
        content_ += " transform=\"rotate(" + Number(degrees) + " " +
            Number(x) + " " + Number(y) + ")\"";
    }
    content_ += ClipAttribute() + ">" + Escape(Utf8(command.text)) +
        "</text>\n";
    return true;
}

bool SvgRenderBackend::DrawImageResource(const ImageResource&,
    const ImagePlacement&, double)
{
    unsupportedImage_ = true;
    return false;
}

std::string SvgRenderBackend::Document() const
{
    return "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
        "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"" +
        std::to_string(width_) + "\" height=\"" + std::to_string(height_) +
        "\" viewBox=\"0 0 " + std::to_string(width_) + " " +
        std::to_string(height_) + "\">\n<defs>\n" + definitions_ +
        "</defs>\n" + content_ + "</svg>\n";
}

std::string SvgRenderBackend::ClipAttribute() const
{
    return activeClipId_.empty() ? std::string{} :
        " clip-path=\"url(#" + activeClipId_ + ")\"";
}

std::string SvgRenderBackend::Color(float red, float green, float blue)
{
    const auto byte = [](float value) { return static_cast<unsigned>(std::lround(
        (std::clamp)(value, 0.0f, 1.0f) * 255.0f)); };
    std::ostringstream stream;
    stream << '#' << std::hex << std::setfill('0') << std::setw(2) << byte(red)
        << std::setw(2) << byte(green) << std::setw(2) << byte(blue);
    return stream.str();
}

std::string SvgRenderBackend::Number(double value)
{
    std::ostringstream stream;
    stream << std::fixed << std::setprecision(3) << value;
    return stream.str();
}

std::string SvgRenderBackend::Escape(std::string_view value)
{
    std::string result;
    for (const char character : value)
    {
        switch (character)
        {
        case '&': result += "&amp;"; break;
        case '<': result += "&lt;"; break;
        case '>': result += "&gt;"; break;
        case '"': result += "&quot;"; break;
        case '\'': result += "&apos;"; break;
        default: result += character; break;
        }
    }
    return result;
}

std::string SvgRenderBackend::Utf8(std::wstring_view value)
{
    if (value.empty()) return {};
    const int count = WideCharToMultiByte(CP_UTF8, 0, value.data(),
        static_cast<int>(value.size()), nullptr, 0, nullptr, nullptr);
    if (count <= 0) return {};
    std::string result(static_cast<std::size_t>(count), '\0');
    WideCharToMultiByte(CP_UTF8, 0, value.data(), static_cast<int>(value.size()),
        result.data(), count, nullptr, nullptr);
    return result;
}
}
