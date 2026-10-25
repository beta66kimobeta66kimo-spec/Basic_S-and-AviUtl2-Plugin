#include "Standalone/StandaloneRenderBackend.h"
#include "Rendering/RgbaSurface.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <limits>
#include <utility>

namespace
{
float Edge(float ax, float ay, float bx, float by, float px, float py) noexcept
{
    return (px - ax) * (by - ay) - (py - ay) * (bx - ax);
}

std::uint8_t ToByte(float value) noexcept
{
    return static_cast<std::uint8_t>(std::lround(
        std::clamp(value, 0.0f, 1.0f) * 255.0f));
}

HFONT CreateTextFont(const TextStyle& style)
{
    const int height = -(std::max)(1, static_cast<int>(std::lround(
        style.fontSize)));
    const int escapement = std::abs(style.rotationRadians) > 0.01f ? 900 : 0;
    return CreateFontW(height, 0, escapement, escapement, FW_NORMAL, FALSE,
        FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
        CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH,
        style.fontFamily.empty() ? L"Microsoft JhengHei UI" :
            style.fontFamily.c_str());
}

class ScopedProfileDuration
{
public:
    explicit ScopedProfileDuration(double& destination) noexcept
        : destination_(destination), start_(std::chrono::steady_clock::now()) {}
    ~ScopedProfileDuration() noexcept
    {
        destination_ += std::chrono::duration<double, std::milli>(
            std::chrono::steady_clock::now() - start_).count();
    }
private:
    double& destination_;
    std::chrono::steady_clock::time_point start_;
};
}

StandaloneRenderBackend::StandaloneRenderBackend(int width, int height)
{
    Resize(width, height);
}

StandaloneRenderBackend::StandaloneRenderBackend(Rendering::RgbaSurface& target)
    : width_(target.Width()), height_(target.Height()),
      pixels_(static_cast<std::size_t>(target.Width()) * target.Height(), 0u),
      rgbaTarget_(&target)
{
}

void StandaloneRenderBackend::Resize(int width, int height)
{
    ScopedProfileDuration profile(profile_.resizeMilliseconds);
    width = (std::max)(0, width);
    height = (std::max)(0, height);
    if (rgbaTarget_)
    {
        if (!rgbaTarget_->Resize(width, height)) return;
        width_ = width; height_ = height;
        pixels_.assign(static_cast<std::size_t>(width) * height, 0u);
        return;
    }
    const auto requestedCount = static_cast<std::uint64_t>(width) *
        static_cast<std::uint64_t>(height);
    if (width == width_ && height == height_ &&
        requestedCount == pixels_.size())
        return;
    width_ = width;
    height_ = height;
    const auto count = static_cast<std::uint64_t>(width_) *
        static_cast<std::uint64_t>(height_);
    if (count > static_cast<std::uint64_t>(
            (std::numeric_limits<std::size_t>::max)()))
    {
        width_ = 0;
        height_ = 0;
        pixels_.clear();
        return;
    }
    pixels_.assign(static_cast<std::size_t>(count), 0u);
}

void StandaloneRenderBackend::Clear(std::uint32_t rgb)
{
    ScopedProfileDuration profile(profile_.clearMilliseconds);
    if (rgbaTarget_)
        rgbaTarget_->Clear({static_cast<std::uint8_t>((rgb >> 16u) & 0xffu),
            static_cast<std::uint8_t>((rgb >> 8u) & 0xffu),
            static_cast<std::uint8_t>(rgb & 0xffu), 255});
    std::fill(pixels_.begin(), pixels_.end(), rgb & 0x00FFFFFFu);
}

bool StandaloneRenderBackend::LoadOpaquePixels(int width, int height,
    std::vector<std::uint32_t> pixels) noexcept
{
    if (width < 0 || height < 0) return false;
    const auto expected = static_cast<std::size_t>(width) *
        static_cast<std::size_t>(height);
    if ((height != 0 && expected / static_cast<std::size_t>(height) !=
            static_cast<std::size_t>(width)) || pixels.size() != expected)
        return false;
    width_ = width;
    height_ = height;
    pixels_ = std::move(pixels);
    return true;
}

void StandaloneRenderBackend::DrawColoredPrimitives(
    RenderPrimitiveType type, const RenderColorVertex* vertices,
    std::size_t vertexCount)
{
    ScopedProfileDuration profile(profile_.primitiveMilliseconds);
    if (vertices == nullptr || width_ <= 0 || height_ <= 0 ||
        !IsValidRenderPrimitiveCount(type, vertexCount))
        return;
    ++profile_.drawCalls;

    if (type == RenderPrimitiveType::TriangleList)
    {
        profile_.triangles += vertexCount / 3;
        for (std::size_t index = 0; index < vertexCount; index += 3)
            DrawTriangle(vertices[index], vertices[index + 1],
                vertices[index + 2]);
        return;
    }

    profile_.quads += vertexCount / 4;
    profile_.triangles += vertexCount / 2;
    for (std::size_t index = 0; index < vertexCount; index += 4)
    {
        if (DrawAxisAlignedOpaqueQuad(vertices + index))
            continue;
        DrawTriangle(vertices[index], vertices[index + 1],
            vertices[index + 2]);
        DrawTriangle(vertices[index], vertices[index + 2],
            vertices[index + 3]);
    }
}

bool StandaloneRenderBackend::DrawAxisAlignedOpaqueQuad(
    const RenderColorVertex* vertex)
{
    if (!vertex || vertex[0].a < 0.999f ||
        vertex[1].a < 0.999f || vertex[2].a < 0.999f ||
        vertex[3].a < 0.999f)
        return false;
    const auto same = [](float left, float right) noexcept
    { return std::abs(left - right) <= 1.0e-6f; };
    if (!same(vertex[0].y, vertex[1].y) ||
        !same(vertex[1].x, vertex[2].x) ||
        !same(vertex[2].y, vertex[3].y) ||
        !same(vertex[3].x, vertex[0].x))
        return false;
    for (std::size_t index = 1; index < 4; ++index)
        if (!same(vertex[0].r, vertex[index].r) ||
            !same(vertex[0].g, vertex[index].g) ||
            !same(vertex[0].b, vertex[index].b) ||
            !same(vertex[0].a, vertex[index].a))
            return false;
    const float minimumX = (std::min)(vertex[0].x, vertex[2].x);
    const float maximumX = (std::max)(vertex[0].x, vertex[2].x);
    const float minimumY = (std::min)(vertex[0].y, vertex[2].y);
    const float maximumY = (std::max)(vertex[0].y, vertex[2].y);
    if (!std::isfinite(minimumX) || !std::isfinite(maximumX) ||
        !std::isfinite(minimumY) || !std::isfinite(maximumY) ||
        maximumX <= minimumX || maximumY <= minimumY)
        return false;
    const int left = (std::max)(0, static_cast<int>(std::ceil(
        minimumX - 0.5f)));
    const int right = (std::min)(width_, static_cast<int>(std::floor(
        maximumX - 0.5f)) + 1);
    const int top = (std::max)(0, static_cast<int>(std::ceil(
        minimumY - 0.5f)));
    const int bottom = (std::min)(height_, static_cast<int>(std::floor(
        maximumY - 0.5f)) + 1);
    if (left >= right || top >= bottom)
    {
        ++profile_.rejectedTriangles;
        return true;
    }
    const std::uint32_t packed =
        (static_cast<std::uint32_t>(ToByte(vertex[0].r)) << 16) |
        (static_cast<std::uint32_t>(ToByte(vertex[0].g)) << 8) |
        static_cast<std::uint32_t>(ToByte(vertex[0].b));
    const std::uint64_t count = static_cast<std::uint64_t>(right - left) *
        static_cast<std::uint64_t>(bottom - top);
    ++profile_.axisAlignedOpaqueQuads;
    profile_.testedPixels += count;
    profile_.coveredPixels += count;
    profile_.blendedPixels += count;
    profile_.opaquePixels += count;
    for (int y = top; y < bottom; ++y)
    {
        if (rgbaTarget_)
        {
            for (int x = left; x < right; ++x)
                rgbaTarget_->BlendPixel(x, y, {ToByte(vertex[0].r),
                    ToByte(vertex[0].g), ToByte(vertex[0].b), 255});
            continue;
        }
        auto first = pixels_.begin() + static_cast<std::size_t>(y) *
            static_cast<std::size_t>(width_) + static_cast<std::size_t>(left);
        std::fill(first, first + (right - left), packed);
    }
    return true;
}

TextMetrics StandaloneRenderBackend::MeasureText(std::wstring_view text,
    const TextStyle& style)
{
    TextMetrics result;
    HDC dc = CreateCompatibleDC(nullptr);
    HFONT font = CreateTextFont(style);
    if (!dc || !font)
    {
        if (font) DeleteObject(font);
        if (dc) DeleteDC(dc);
        return result;
    }
    const HGDIOBJ oldFont = SelectObject(dc, font);
    SIZE size{};
    GetTextExtentPoint32W(dc, text.data(), static_cast<int>(text.size()),
        &size);
    TEXTMETRICW metrics{};
    GetTextMetricsW(dc, &metrics);
    result.width = static_cast<float>(size.cx);
    result.height = static_cast<float>(size.cy);
    result.baseline = static_cast<float>(metrics.tmAscent);
    SelectObject(dc, oldFont);
    DeleteObject(font);
    DeleteDC(dc);
    return result;
}

bool StandaloneRenderBackend::DrawFormalText(const TextDrawCommand& command)
{
    ScopedProfileDuration profile(profile_.textMilliseconds);
    if (pixels_.empty() || command.text.empty()) return false;
    BITMAPINFO info{};
    info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    info.bmiHeader.biWidth = width_;
    info.bmiHeader.biHeight = -height_;
    info.bmiHeader.biPlanes = 1;
    info.bmiHeader.biBitCount = 32;
    info.bmiHeader.biCompression = BI_RGB;
    void* bits = nullptr;
    HDC dc = CreateCompatibleDC(nullptr);
    HBITMAP bitmap = dc ? CreateDIBSection(dc, &info, DIB_RGB_COLORS,
        &bits, nullptr, 0) : nullptr;
    HFONT font = CreateTextFont(command.style);
    if (!dc || !bitmap || !bits || !font)
    {
        if (font) DeleteObject(font);
        if (bitmap) DeleteObject(bitmap);
        if (dc) DeleteDC(dc);
        return false;
    }
    {
        ScopedProfileDuration copy(profile_.textFramebufferCopyMilliseconds);
        std::copy(pixels_.begin(), pixels_.end(),
            static_cast<std::uint32_t*>(bits));
    }
    const HGDIOBJ oldBitmap = SelectObject(dc, bitmap);
    const HGDIOBJ oldFont = SelectObject(dc, font);
    SetBkMode(dc, TRANSPARENT);
    const std::uint32_t rgb = command.style.color;
    SetTextColor(dc, RGB((rgb >> 16) & 0xFFu, (rgb >> 8) & 0xFFu,
        rgb & 0xFFu));
    const auto metrics = MeasureText(command.text, command.style);
    float left = command.position.x;
    float top = command.position.y;
    if (command.style.horizontalAlignment == TextHorizontalAlignment::Center)
        left -= metrics.width * 0.5f;
    else if (command.style.horizontalAlignment == TextHorizontalAlignment::Right)
        left -= metrics.width;
    if (command.style.verticalAlignment == TextVerticalAlignment::Middle)
        top -= metrics.height * 0.5f;
    else if (command.style.verticalAlignment == TextVerticalAlignment::Bottom)
        top -= metrics.height;
    RECT rectangle{static_cast<LONG>(std::floor(left)),
        static_cast<LONG>(std::floor(top)), width_, height_};
    {
        ScopedProfileDuration gdi(profile_.textGdiMilliseconds);
        DrawTextW(dc, command.text.data(), static_cast<int>(command.text.size()),
            &rectangle, DT_LEFT | DT_TOP | DT_SINGLELINE | DT_NOPREFIX);
    }
    const float alpha = std::clamp(command.style.opacity *
        command.style.renderAlpha, 0.0f, 1.0f);
    {
        ScopedProfileDuration composite(profile_.textCompositeMilliseconds);
        if (rgbaTarget_)
        {
            const auto* source = static_cast<const std::uint32_t*>(bits);
            const float red = static_cast<float>((rgb >> 16) & 0xffu) / 255.0f;
            const float green = static_cast<float>((rgb >> 8) & 0xffu) / 255.0f;
            const float blue = static_cast<float>(rgb & 0xffu) / 255.0f;
            for (std::size_t index = 0; index < pixels_.size(); ++index)
            {
                if (source[index] == 0u) continue;
                const auto intensity = static_cast<float>((std::max)({
                    (source[index] >> 16) & 0xffu,
                    (source[index] >> 8) & 0xffu,
                    source[index] & 0xffu})) / 255.0f;
                BlendPixel(static_cast<int>(index % width_),
                    static_cast<int>(index / width_), red, green, blue,
                    alpha * intensity);
            }
        }
        else if (alpha >= 0.999f)
        {
            ScopedProfileDuration copy(profile_.textFramebufferCopyMilliseconds);
            std::copy_n(static_cast<const std::uint32_t*>(bits), pixels_.size(),
                pixels_.begin());
        }
        else
        {
            const auto* source = static_cast<const std::uint32_t*>(bits);
            for (std::size_t index = 0; index < pixels_.size(); ++index)
            {
                if (source[index] == pixels_[index]) continue;
                const int x = static_cast<int>(index % static_cast<std::size_t>(width_));
                const int y = static_cast<int>(index / static_cast<std::size_t>(width_));
                BlendPixel(x, y,
                    static_cast<float>((source[index] >> 16) & 0xFFu) / 255.0f,
                    static_cast<float>((source[index] >> 8) & 0xFFu) / 255.0f,
                    static_cast<float>(source[index] & 0xFFu) / 255.0f, alpha);
            }
        }
    }
    SelectObject(dc, oldFont);
    SelectObject(dc, oldBitmap);
    DeleteObject(font);
    DeleteObject(bitmap);
    DeleteDC(dc);
    return true;
}

bool StandaloneRenderBackend::DrawImageResource(const ImageResource& resource,
    const ImagePlacement& placement, double alpha)
{
    ScopedProfileDuration profile(profile_.imageMilliseconds);
    const double placementWidth = placement.destination.Width();
    const double placementHeight = placement.destination.Height();
    if (!resource.IsValid() || !placement.valid ||
        (pixels_.empty() && !rgbaTarget_) ||
        placementWidth <= 0.0 || placementHeight <= 0.0 || alpha <= 0.0)
        return false;
    const int left = (std::max)(0, static_cast<int>(std::floor(
        placement.destination.left)));
    const int top = (std::max)(0, static_cast<int>(std::floor(
        placement.destination.top)));
    const int right = (std::min)(width_, static_cast<int>(std::ceil(
        placement.destination.right)));
    const int bottom = (std::min)(height_, static_cast<int>(std::ceil(
        placement.destination.bottom)));
    if (left >= right || top >= bottom) return false;
    const float composedAlpha = static_cast<float>(std::clamp(alpha, 0.0, 1.0));
    for (int y = top; y < bottom; ++y)
    {
        const double v = (static_cast<double>(y) + 0.5 -
            placement.destination.top) / placementHeight;
        const double sourceV = placement.source.top +
            std::clamp(v, 0.0, 1.0) * placement.source.Height();
        const auto sourceY = (std::min)(resource.height - 1,
            static_cast<std::uint32_t>((std::max)(0.0, sourceV)));
        for (int x = left; x < right; ++x)
        {
            const double u = (static_cast<double>(x) + 0.5 -
                placement.destination.left) / placementWidth;
            const double sourceU = placement.source.left +
                std::clamp(u, 0.0, 1.0) * placement.source.Width();
            const auto sourceX = (std::min)(resource.width - 1,
                static_cast<std::uint32_t>((std::max)(0.0, sourceU)));
            const std::size_t offset = (static_cast<std::size_t>(sourceY) *
                resource.width + sourceX) * 4u;
            BlendPixel(x, y, resource.pixels[offset] / 255.0f,
                resource.pixels[offset + 1] / 255.0f,
                resource.pixels[offset + 2] / 255.0f,
                resource.pixels[offset + 3] / 255.0f * composedAlpha);
        }
    }
    return true;
}

void StandaloneRenderBackend::DrawTriangle(const RenderColorVertex& first,
    const RenderColorVertex& second, const RenderColorVertex& third)
{
    const float area = Edge(first.x, first.y, second.x, second.y,
        third.x, third.y);
    if (!std::isfinite(area) || std::abs(area) <= 1.0e-6f)
    {
        ++profile_.rejectedTriangles;
        return;
    }

    const int left = (std::max)(0, static_cast<int>(std::floor(
        (std::min)({first.x, second.x, third.x}))));
    const int top = (std::max)(0, static_cast<int>(std::floor(
        (std::min)({first.y, second.y, third.y}))));
    const int right = (std::min)(width_ - 1, static_cast<int>(std::ceil(
        (std::max)({first.x, second.x, third.x}))));
    const int bottom = (std::min)(height_ - 1, static_cast<int>(std::ceil(
        (std::max)({first.y, second.y, third.y}))));
    if (left > right || top > bottom)
    {
        ++profile_.rejectedTriangles;
        return;
    }

    const bool positive = area > 0.0f;
    const float inverseArea = 1.0f / area;
    const float startX = static_cast<float>(left) + 0.5f;
    const float startY = static_cast<float>(top) + 0.5f;
    float firstRow = Edge(second.x, second.y, third.x, third.y,
        startX, startY);
    float secondRow = Edge(third.x, third.y, first.x, first.y,
        startX, startY);
    float thirdRow = Edge(first.x, first.y, second.x, second.y,
        startX, startY);
    const float firstStepX = third.y - second.y;
    const float secondStepX = first.y - third.y;
    const float thirdStepX = second.y - first.y;
    const float firstStepY = second.x - third.x;
    const float secondStepY = third.x - first.x;
    const float thirdStepY = first.x - second.x;
    profile_.testedPixels += static_cast<std::uint64_t>(right - left + 1) *
        static_cast<std::uint64_t>(bottom - top + 1);
    for (int y = top; y <= bottom; ++y)
    {
        float firstWeight = firstRow;
        float secondWeight = secondRow;
        float thirdWeight = thirdRow;
        for (int x = left; x <= right; ++x)
        {
            if ((positive && (firstWeight < 0.0f || secondWeight < 0.0f ||
                    thirdWeight < 0.0f)) ||
                (!positive && (firstWeight > 0.0f || secondWeight > 0.0f ||
                    thirdWeight > 0.0f)))
            {
                firstWeight += firstStepX;
                secondWeight += secondStepX;
                thirdWeight += thirdStepX;
                continue;
            }

            ++profile_.coveredPixels;
            const float w0 = firstWeight * inverseArea;
            const float w1 = secondWeight * inverseArea;
            const float w2 = thirdWeight * inverseArea;
            BlendPixel(x, y,
                first.r * w0 + second.r * w1 + third.r * w2,
                first.g * w0 + second.g * w1 + third.g * w2,
                first.b * w0 + second.b * w1 + third.b * w2,
                first.a * w0 + second.a * w1 + third.a * w2);
            firstWeight += firstStepX;
            secondWeight += secondStepX;
            thirdWeight += thirdStepX;
        }
        firstRow += firstStepY;
        secondRow += secondStepY;
        thirdRow += thirdStepY;
    }
}

void StandaloneRenderBackend::BlendPixel(int x, int y, float red,
    float green, float blue, float alpha)
{
    if (x < 0 || y < 0 || x >= width_ || y >= height_)
        return;
    const float sourceAlpha = std::clamp(alpha, 0.0f, 1.0f);
    if (sourceAlpha <= 0.0f)
        return;
    ++profile_.blendedPixels;
    if (rgbaTarget_)
    {
        if (sourceAlpha >= 0.999f) ++profile_.opaquePixels;
        else ++profile_.translucentPixels;
        rgbaTarget_->BlendPixel(x, y, {ToByte(red), ToByte(green),
            ToByte(blue), ToByte(sourceAlpha)});
        return;
    }
    std::uint32_t& destination = pixels_[static_cast<std::size_t>(y) *
        static_cast<std::size_t>(width_) + static_cast<std::size_t>(x)];
    if (sourceAlpha >= 0.999f)
    {
        ++profile_.opaquePixels;
        destination = (static_cast<std::uint32_t>(ToByte(red)) << 16) |
            (static_cast<std::uint32_t>(ToByte(green)) << 8) |
            static_cast<std::uint32_t>(ToByte(blue));
        return;
    }
    ++profile_.translucentPixels;
    const float destinationRed = static_cast<float>(
        (destination >> 16) & 0xFFu) / 255.0f;
    const float destinationGreen = static_cast<float>(
        (destination >> 8) & 0xFFu) / 255.0f;
    const float destinationBlue = static_cast<float>(destination & 0xFFu) /
        255.0f;
    const float inverseAlpha = 1.0f - sourceAlpha;
    destination = (static_cast<std::uint32_t>(ToByte(
        red * sourceAlpha + destinationRed * inverseAlpha)) << 16) |
        (static_cast<std::uint32_t>(ToByte(
            green * sourceAlpha + destinationGreen * inverseAlpha)) << 8) |
        static_cast<std::uint32_t>(ToByte(
            blue * sourceAlpha + destinationBlue * inverseAlpha));
}
