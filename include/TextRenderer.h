#pragma once

#include "TextRendererMath.h"

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

struct ID3D11Device;
struct ID3D11DeviceContext;
struct ID3D11RenderTargetView;
struct IDWriteFont;

struct TextRect
{
    float left = 0.0f;
    float top = 0.0f;
    float right = 0.0f;
    float bottom = 0.0f;
};

struct TextStyle
{
    std::wstring fontFamily = L"Microsoft JhengHei UI";
    float fontSize = 18.0f;
    std::uint32_t color = 0x00FFFFFF; // Internal 0x00RRGGBB.
    float opacity = 1.0f;
    float renderAlpha = 1.0f;
    TextHorizontalAlignment horizontalAlignment = TextHorizontalAlignment::Left;
    TextVerticalAlignment verticalAlignment = TextVerticalAlignment::Top;
    float rotationRadians = 0.0f; // Supported formal contract: 0 or -pi/2.
    std::optional<TextRect> clipRect;
};

struct TextDrawCommand
{
    std::wstring_view text;
    TextPoint position;
    TextStyle style;
};

struct TextMetrics
{
    float width = 0.0f;
    float height = 0.0f;
    float baseline = 0.0f;
};

struct FormalTextRenderTarget
{
    ID3D11Device* device = nullptr;
    ID3D11DeviceContext* context = nullptr;
    ID3D11RenderTargetView* renderTarget = nullptr;
    int width = 0;
    int height = 0;
};

class ITextRenderBackend
{
public:
    virtual ~ITextRenderBackend() = default;
    [[nodiscard]] virtual TextMetrics MeasureText(
        std::wstring_view text, const TextStyle& style) = 0;
    virtual bool DrawFormalText(const TextDrawCommand& command) = 0;
};

class TextRenderer
{
public:
    TextRenderer();
    ~TextRenderer();
    TextRenderer(const TextRenderer&) = delete;
    TextRenderer& operator=(const TextRenderer&) = delete;

    [[nodiscard]] TextMetrics MeasureText(
        std::wstring_view text,
        const TextStyle& style,
        IDWriteFont* borrowedHostFont = nullptr);

    bool RenderText(
        const FormalTextRenderTarget& target,
        const TextDrawCommand& command,
        IDWriteFont* borrowedHostFont = nullptr);

    void ClearDeviceResources();

private:
    struct Implementation;
    Implementation* implementation;
};

// Formal-plugin shared service. Its mutable resources are internally locked.
TextRenderer& GetFormalTextRenderer();
void ClearFormalTextRendererDeviceResources();
