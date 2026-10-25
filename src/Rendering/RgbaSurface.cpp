#include "Rendering/RgbaSurface.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <new>
#include <stdexcept>

namespace Rendering {
namespace {

[[nodiscard]] std::uint8_t ScaleByte(std::uint8_t value, double scale) noexcept {
    return static_cast<std::uint8_t>(std::lround(
        std::clamp(scale, 0.0, 1.0) * static_cast<double>(value)));
}

[[nodiscard]] std::uint8_t SourceOverChannel(
    std::uint8_t sourcePremultiplied,
    std::uint8_t destinationPremultiplied,
    std::uint8_t sourceAlpha) noexcept {
    const auto inverseAlpha = 255u - static_cast<unsigned>(sourceAlpha);
    const auto value = static_cast<unsigned>(sourcePremultiplied) +
        (static_cast<unsigned>(destinationPremultiplied) * inverseAlpha + 127u) / 255u;
    return static_cast<std::uint8_t>(std::min(value, 255u));
}

} // namespace

bool RgbaSurface::Resize(int width, int height) noexcept {
    if (width < 0 || height < 0) {
        return false;
    }

    const auto unsignedWidth = static_cast<std::size_t>(width);
    const auto unsignedHeight = static_cast<std::size_t>(height);
    if (unsignedHeight != 0 &&
        unsignedWidth > std::numeric_limits<std::size_t>::max() / unsignedHeight) {
        return false;
    }
    const auto pixelCount = unsignedWidth * unsignedHeight;
    if (pixelCount > std::vector<PremultipliedPixel>().max_size()) {
        return false;
    }

    try {
        std::vector<PremultipliedPixel> replacement(pixelCount);
        pixels_.swap(replacement);
        width_ = width;
        height_ = height;
        return true;
    } catch (const std::bad_alloc&) {
        return false;
    } catch (const std::length_error&) {
        return false;
    }
}

void RgbaSurface::Clear(Rgba8 color) noexcept {
    const auto alpha = static_cast<double>(color.alpha) / 255.0;
    const PremultipliedPixel pixel{
        ScaleByte(color.red, alpha),
        ScaleByte(color.green, alpha),
        ScaleByte(color.blue, alpha),
        color.alpha,
    };
    std::fill(pixels_.begin(), pixels_.end(), pixel);
}

void RgbaSurface::BlendPixel(int x, int y, Rgba8 color, double opacity) noexcept {
    if (x < 0 || y < 0 || x >= width_ || y >= height_ || !std::isfinite(opacity)) {
        return;
    }

    const auto effectiveOpacity = std::clamp(opacity, 0.0, 1.0);
    const auto sourceAlpha = ScaleByte(color.alpha, effectiveOpacity);
    const auto premultiply = static_cast<double>(sourceAlpha) / 255.0;
    const PremultipliedPixel source{
        ScaleByte(color.red, premultiply),
        ScaleByte(color.green, premultiply),
        ScaleByte(color.blue, premultiply),
        sourceAlpha,
    };

    auto& destination = pixels_[static_cast<std::size_t>(y) *
        static_cast<std::size_t>(width_) + static_cast<std::size_t>(x)];
    destination.red = SourceOverChannel(source.red, destination.red, source.alpha);
    destination.green = SourceOverChannel(source.green, destination.green, source.alpha);
    destination.blue = SourceOverChannel(source.blue, destination.blue, source.alpha);
    destination.alpha = SourceOverChannel(source.alpha, destination.alpha, source.alpha);
}

void RgbaSurface::StrokePath(
    std::span<const std::pair<double, double>> points, Rgba8 color,
    double opacity, bool closed) noexcept {
    if (points.size() < 2 || !std::isfinite(opacity)) return;
    const auto drawSegment = [&](const auto& first, const auto& second) {
        if (!std::isfinite(first.first) || !std::isfinite(first.second) ||
            !std::isfinite(second.first) || !std::isfinite(second.second)) return;
        int x0 = static_cast<int>(std::lround(first.first));
        int y0 = static_cast<int>(std::lround(first.second));
        const int x1 = static_cast<int>(std::lround(second.first));
        const int y1 = static_cast<int>(std::lround(second.second));
        const int deltaX = std::abs(x1 - x0);
        const int stepX = x0 < x1 ? 1 : -1;
        const int deltaY = -std::abs(y1 - y0);
        const int stepY = y0 < y1 ? 1 : -1;
        int error = deltaX + deltaY;
        for (;;) {
            BlendPixel(x0, y0, color, opacity);
            if (x0 == x1 && y0 == y1) break;
            const int doubled = error * 2;
            if (doubled >= deltaY) { error += deltaY; x0 += stepX; }
            if (doubled <= deltaX) { error += deltaX; y0 += stepY; }
        }
    };
    for (std::size_t index = 1; index < points.size(); ++index)
        drawSegment(points[index - 1], points[index]);
    if (closed) drawSegment(points.back(), points.front());
}

void RgbaSurface::FillPolygon(
    std::span<const std::pair<double, double>> points, Rgba8 color,
    double opacity) noexcept {
    if (points.size() < 3 || !std::isfinite(opacity)) return;
    double minimumY = points.front().second;
    double maximumY = minimumY;
    for (const auto& point : points) {
        if (!std::isfinite(point.first) || !std::isfinite(point.second)) return;
        minimumY = std::min(minimumY, point.second);
        maximumY = std::max(maximumY, point.second);
    }
    const int firstRow = std::max(0, static_cast<int>(std::floor(minimumY)));
    const int lastRow = std::min(height_ - 1,
        static_cast<int>(std::ceil(maximumY)) - 1);
    std::vector<double> intersections;
    intersections.reserve(points.size());
    for (int row = firstRow; row <= lastRow; ++row) {
        intersections.clear();
        const double scanY = static_cast<double>(row) + 0.5;
        for (std::size_t index = 0; index < points.size(); ++index) {
            const auto& first = points[index];
            const auto& second = points[(index + 1) % points.size()];
            if ((first.second <= scanY && second.second > scanY) ||
                (second.second <= scanY && first.second > scanY)) {
                const double ratio = (scanY - first.second) /
                    (second.second - first.second);
                intersections.push_back(first.first +
                    (second.first - first.first) * ratio);
            }
        }
        std::sort(intersections.begin(), intersections.end());
        for (std::size_t index = 1; index < intersections.size(); index += 2) {
            const int firstColumn = std::max(0,
                static_cast<int>(std::ceil(intersections[index - 1] - 0.5)));
            const int lastColumn = std::min(width_ - 1,
                static_cast<int>(std::floor(intersections[index] - 0.5)));
            for (int column = firstColumn; column <= lastColumn; ++column)
                BlendPixel(column, row, color, opacity);
        }
    }
}

bool RgbaSurface::Composite(
    const RgbaSurface& source,
    int destinationX,
    int destinationY,
    double opacity,
    std::optional<IntRect> clip) noexcept {
    if (!std::isfinite(opacity)) {
        return false;
    }
    if (source.width_ == 0 || source.height_ == 0 || width_ == 0 || height_ == 0) {
        return true;
    }

    IntRect effectiveClip{0, 0, width_, height_};
    if (clip.has_value()) {
        effectiveClip.left = std::max(effectiveClip.left, clip->left);
        effectiveClip.top = std::max(effectiveClip.top, clip->top);
        effectiveClip.right = std::min(effectiveClip.right, clip->right);
        effectiveClip.bottom = std::min(effectiveClip.bottom, clip->bottom);
    }

    // Compute in 64-bit space so hostile translations cannot overflow.
    const auto layerLeft = static_cast<std::int64_t>(destinationX);
    const auto layerTop = static_cast<std::int64_t>(destinationY);
    const auto layerRight = layerLeft + static_cast<std::int64_t>(source.width_);
    const auto layerBottom = layerTop + static_cast<std::int64_t>(source.height_);
    const auto drawLeft = std::max<std::int64_t>(effectiveClip.left, layerLeft);
    const auto drawTop = std::max<std::int64_t>(effectiveClip.top, layerTop);
    const auto drawRight = std::min<std::int64_t>(effectiveClip.right, layerRight);
    const auto drawBottom = std::min<std::int64_t>(effectiveClip.bottom, layerBottom);
    if (drawRight <= drawLeft || drawBottom <= drawTop) {
        return true;
    }

    const auto layerOpacity = std::clamp(opacity, 0.0, 1.0);
    for (auto destinationRow = drawTop; destinationRow < drawBottom; ++destinationRow) {
        const auto sourceRow = destinationRow - layerTop;
        for (auto destinationColumn = drawLeft; destinationColumn < drawRight; ++destinationColumn) {
            const auto sourceColumn = destinationColumn - layerLeft;
            const auto& sourcePixel = source.pixels_[
                static_cast<std::size_t>(sourceRow) * static_cast<std::size_t>(source.width_) +
                static_cast<std::size_t>(sourceColumn)];
            const auto sourceAlpha = ScaleByte(sourcePixel.alpha, layerOpacity);
            const PremultipliedPixel effectiveSource{
                ScaleByte(sourcePixel.red, layerOpacity),
                ScaleByte(sourcePixel.green, layerOpacity),
                ScaleByte(sourcePixel.blue, layerOpacity),
                sourceAlpha,
            };
            auto& destinationPixel = pixels_[
                static_cast<std::size_t>(destinationRow) * static_cast<std::size_t>(width_) +
                static_cast<std::size_t>(destinationColumn)];
            destinationPixel.red = SourceOverChannel(
                effectiveSource.red, destinationPixel.red, effectiveSource.alpha);
            destinationPixel.green = SourceOverChannel(
                effectiveSource.green, destinationPixel.green, effectiveSource.alpha);
            destinationPixel.blue = SourceOverChannel(
                effectiveSource.blue, destinationPixel.blue, effectiveSource.alpha);
            destinationPixel.alpha = SourceOverChannel(
                effectiveSource.alpha, destinationPixel.alpha, effectiveSource.alpha);
        }
    }
    return true;
}

Rgba8 RgbaSurface::Pixel(int x, int y) const noexcept {
    if (x < 0 || y < 0 || x >= width_ || y >= height_) {
        return {};
    }
    const auto& pixel = pixels_[static_cast<std::size_t>(y) *
        static_cast<std::size_t>(width_) + static_cast<std::size_t>(x)];
    if (pixel.alpha == 0) {
        return {};
    }
    const auto unpremultiply = [alpha = pixel.alpha](std::uint8_t channel) noexcept {
        const auto value = (static_cast<unsigned>(channel) * 255u + alpha / 2u) /
            static_cast<unsigned>(alpha);
        return static_cast<std::uint8_t>(std::min(value, 255u));
    };
    return {unpremultiply(pixel.red), unpremultiply(pixel.green),
            unpremultiply(pixel.blue), pixel.alpha};
}

bool RgbaSurface::ImportOpaqueRgb(std::span<const std::uint32_t> pixels,
    int width, int height) noexcept {
    if (width < 0 || height < 0) return false;
    const auto count = static_cast<std::size_t>(width) *
        static_cast<std::size_t>(height);
    if ((height != 0 && count / static_cast<std::size_t>(height) !=
            static_cast<std::size_t>(width)) || pixels.size() != count)
        return false;
    RgbaSurface replacement;
    if (!replacement.Resize(width, height)) return false;
    for (std::size_t index = 0; index < count; ++index) {
        const auto packed = pixels[index];
        replacement.pixels_[index] = {
            static_cast<std::uint8_t>((packed >> 16u) & 0xffu),
            static_cast<std::uint8_t>((packed >> 8u) & 0xffu),
            static_cast<std::uint8_t>(packed & 0xffu), 255};
    }
    *this = std::move(replacement);
    return true;
}

bool RgbaSurface::FlattenRgbInto(Rgba8 background,
    std::span<std::uint32_t> destination) const noexcept {
    if (destination.size() != pixels_.size()) return false;
    background.alpha = 255;
    const auto* source = pixels_.data();
    auto* output = destination.data();
    const auto count = pixels_.size();
    for (std::size_t index = 0; index < count; ++index) {
        const auto& pixel = source[index];
        if (pixel.alpha == 255) {
            output[index] = (static_cast<std::uint32_t>(pixel.red) << 16u) |
                (static_cast<std::uint32_t>(pixel.green) << 8u) |
                static_cast<std::uint32_t>(pixel.blue);
            continue;
        }
        if (pixel.alpha == 0) {
            output[index] =
                (static_cast<std::uint32_t>(background.red) << 16u) |
                (static_cast<std::uint32_t>(background.green) << 8u) |
                static_cast<std::uint32_t>(background.blue);
            continue;
        }
        const auto inverseAlpha = 255u - static_cast<unsigned>(pixel.alpha);
        const auto flatten = [inverseAlpha](std::uint8_t foreground,
            std::uint8_t backdrop) noexcept {
            return std::min(255u, static_cast<unsigned>(foreground) +
                (static_cast<unsigned>(backdrop) * inverseAlpha + 127u) / 255u);
        };
        const auto red = flatten(pixel.red, background.red);
        const auto green = flatten(pixel.green, background.green);
        const auto blue = flatten(pixel.blue, background.blue);
        output[index] = (red << 16u) | (green << 8u) | blue;
    }
    return true;
}

std::vector<std::uint32_t> RgbaSurface::FlattenRgb(Rgba8 background) const {
    std::vector<std::uint32_t> result(pixels_.size());
    (void)FlattenRgbInto(background, result);
    return result;
}

std::size_t RgbaSurface::ByteSize() const noexcept {
    return pixels_.size() * sizeof(PremultipliedPixel);
}

} // namespace Rendering
