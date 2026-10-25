#pragma once

#include "Rendering/IRenderBackend.h"
#include "ImageRenderer.h"
#include "TextRenderer.h"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace Rendering { class RgbaSurface; }

struct StandaloneRenderProfile
{
    double resizeMilliseconds = 0.0;
    double clearMilliseconds = 0.0;
    double primitiveMilliseconds = 0.0;
    double textMilliseconds = 0.0;
    double textFramebufferCopyMilliseconds = 0.0;
    double textGdiMilliseconds = 0.0;
    double textCompositeMilliseconds = 0.0;
    double imageMilliseconds = 0.0;
    std::uint64_t drawCalls = 0;
    std::uint64_t triangles = 0;
    std::uint64_t quads = 0;
    std::uint64_t axisAlignedOpaqueQuads = 0;
    std::uint64_t rejectedTriangles = 0;
    std::uint64_t testedPixels = 0;
    std::uint64_t coveredPixels = 0;
    std::uint64_t blendedPixels = 0;
    std::uint64_t translucentPixels = 0;
    std::uint64_t opaquePixels = 0;
};

// Minimal standalone adapter for the existing host-neutral rendering
// contract. Pixels are stored as opaque 0x00RRGGBB values suitable for a
// top-down 32-bit BI_RGB DIB; application/window ownership stays elsewhere.
class StandaloneRenderBackend final : public IRenderBackend,
    public ITextRenderBackend, public IImageRenderBackend
{
public:
    StandaloneRenderBackend() = default;
    StandaloneRenderBackend(int width, int height);
    explicit StandaloneRenderBackend(Rendering::RgbaSurface& target);

    void Resize(int width, int height);
    void Clear(std::uint32_t rgb);
    [[nodiscard]] bool LoadOpaquePixels(int width, int height,
        std::vector<std::uint32_t> pixels) noexcept;
    void ResetProfile() noexcept { profile_ = {}; }
    [[nodiscard]] const StandaloneRenderProfile& Profile() const noexcept
    { return profile_; }

    void DrawColoredPrimitives(RenderPrimitiveType type,
        const RenderColorVertex* vertices,
        std::size_t vertexCount) override;
    [[nodiscard]] TextMetrics MeasureText(std::wstring_view text,
        const TextStyle& style) override;
    bool DrawFormalText(const TextDrawCommand& command) override;
    bool DrawImageResource(const ImageResource& resource,
        const ImagePlacement& placement, double alpha) override;

    [[nodiscard]] int Width() const noexcept { return width_; }
    [[nodiscard]] int Height() const noexcept { return height_; }
    [[nodiscard]] const std::vector<std::uint32_t>& Pixels() const noexcept
    { return pixels_; }
    [[nodiscard]] std::vector<std::uint32_t>& MutablePixels() noexcept
    { return pixels_; }

private:
    void DrawTriangle(const RenderColorVertex& first,
        const RenderColorVertex& second,
        const RenderColorVertex& third);
    [[nodiscard]] bool DrawAxisAlignedOpaqueQuad(
        const RenderColorVertex* vertices);
    void BlendPixel(int x, int y, float red, float green, float blue,
        float alpha);

    int width_ = 0;
    int height_ = 0;
    std::vector<std::uint32_t> pixels_;
    Rendering::RgbaSurface* rgbaTarget_ = nullptr;
    StandaloneRenderProfile profile_{};
};
