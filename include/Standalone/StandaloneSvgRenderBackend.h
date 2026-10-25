#pragma once

#include "ImageRenderer.h"
#include "Rendering/IRenderBackend.h"
#include "TextRenderer.h"

#include <cstddef>
#include <cstdint>
#include <string>

namespace Standalone
{
class SvgRenderBackend final : public IRenderBackend,
    public ITextRenderBackend, public IImageRenderBackend
{
public:
    SvgRenderBackend(int width, int height, std::uint32_t backgroundRgb,
        bool transparentBackground = false);

    void SetViewport(float x, float y, float width, float height);
    void SetViewportClipped(float originX, float originY, float clipX,
        float clipY, float clipWidth, float clipHeight);
    void DrawColoredPrimitives(RenderPrimitiveType type,
        const RenderColorVertex* vertices, std::size_t vertexCount) override;
    [[nodiscard]] TextMetrics MeasureText(std::wstring_view text,
        const TextStyle& style) override;
    bool DrawFormalText(const TextDrawCommand& command) override;
    bool DrawImageResource(const ImageResource&, const ImagePlacement&,
        double) override;

    [[nodiscard]] bool HasUnsupportedImage() const noexcept
    { return unsupportedImage_; }
    [[nodiscard]] std::string Document() const;

private:
    [[nodiscard]] std::string ClipAttribute() const;
    [[nodiscard]] static std::string Color(float red, float green, float blue);
    [[nodiscard]] static std::string Number(double value);
    [[nodiscard]] static std::string Escape(std::string_view value);
    [[nodiscard]] static std::string Utf8(std::wstring_view value);

    int width_ = 0;
    int height_ = 0;
    float originX_ = 0.0f;
    float originY_ = 0.0f;
    std::string activeClipId_;
    std::string definitions_;
    std::string content_;
    std::uint32_t nextClipId_ = 0;
    bool unsupportedImage_ = false;
};
}
