#pragma once

#include <compare>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <utility>
#include <vector>

namespace Rendering {

struct Rgba8 {
    std::uint8_t red{};
    std::uint8_t green{};
    std::uint8_t blue{};
    std::uint8_t alpha{};

    auto operator<=>(const Rgba8&) const = default;
};

struct IntRect {
    int left{};
    int top{};
    int right{};
    int bottom{};

    [[nodiscard]] bool Empty() const noexcept {
        return right <= left || bottom <= top;
    }
};

// Host-independent premultiplied-alpha render target. Public colors are
// straight RGBA; conversion is explicit at the surface boundary.
class RgbaSurface final {
public:
    [[nodiscard]] bool Resize(int width, int height) noexcept;
    void Clear(Rgba8 color) noexcept;

    void BlendPixel(int x, int y, Rgba8 color, double opacity = 1.0) noexcept;
    void StrokePath(std::span<const std::pair<double, double>> points,
        Rgba8 color, double opacity = 1.0, bool closed = false) noexcept;
    void FillPolygon(std::span<const std::pair<double, double>> points,
        Rgba8 color, double opacity = 1.0) noexcept;

    // Source-local coordinates are translated once into destination space.
    // clip is expressed in destination coordinates and is intersected with
    // both surfaces' valid extents.
    [[nodiscard]] bool Composite(
        const RgbaSurface& source,
        int destinationX,
        int destinationY,
        double opacity = 1.0,
        std::optional<IntRect> clip = std::nullopt) noexcept;

    [[nodiscard]] Rgba8 Pixel(int x, int y) const noexcept;
    [[nodiscard]] bool ImportOpaqueRgb(std::span<const std::uint32_t> pixels,
        int width, int height) noexcept;

    // Explicit compatibility conversion for legacy opaque 0x00RRGGBB
    // consumers. The supplied background is treated as opaque.
    [[nodiscard]] bool FlattenRgbInto(Rgba8 background,
        std::span<std::uint32_t> destination) const noexcept;
    [[nodiscard]] std::vector<std::uint32_t> FlattenRgb(Rgba8 background) const;

    [[nodiscard]] int Width() const noexcept { return width_; }
    [[nodiscard]] int Height() const noexcept { return height_; }
    [[nodiscard]] std::size_t ByteSize() const noexcept;

private:
    struct PremultipliedPixel {
        std::uint8_t red{};
        std::uint8_t green{};
        std::uint8_t blue{};
        std::uint8_t alpha{};
    };

    int width_{};
    int height_{};
    std::vector<PremultipliedPixel> pixels_{};
};

} // namespace Rendering
