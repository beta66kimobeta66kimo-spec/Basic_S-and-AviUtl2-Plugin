#include "TextRenderer.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <limits>
#include <mutex>
#include <unordered_map>

#include <d2d1_1.h>
#include <d3d11.h>
#include <d3dcompiler.h>
#include <dwrite.h>
#include <dxgi.h>
#include <wrl/client.h>

namespace
{
using Microsoft::WRL::ComPtr;

constexpr std::uint32_t kTexturePadding = 2;
constexpr std::size_t kMaximumCacheEntries = 128;
constexpr std::size_t kMaximumCacheBytes = 16u * 1024u * 1024u;
constexpr wchar_t kFallbackFamily[] = L"Microsoft JhengHei UI";

constexpr char kTextShader[] = R"(
struct VSInput { float4 position : POSITION; float2 uv : TEXCOORD; };
struct VSOutput { float4 position : SV_POSITION; float2 uv : TEXCOORD; };
VSOutput VSMain(VSInput input) {
    VSOutput output;
    output.position = input.position;
    output.uv = input.uv;
    return output;
}
Texture2D glyphTexture : register(t0);
SamplerState glyphSampler : register(s0);
cbuffer TextConstants : register(b0) { float4 tint; };
float4 PSMain(VSOutput input) : SV_TARGET {
    float coverage = glyphTexture.Sample(glyphSampler, input.uv).a;
    float alpha = coverage * tint.a;
    return float4(tint.rgb * alpha, alpha);
}
)";

struct TextVertex
{
    float x;
    float y;
    float z;
    float w;
    float u;
    float v;
};

struct FontDescriptor
{
    std::wstring family = kFallbackFamily;
    DWRITE_FONT_WEIGHT weight = DWRITE_FONT_WEIGHT_NORMAL;
    DWRITE_FONT_STYLE style = DWRITE_FONT_STYLE_NORMAL;
    DWRITE_FONT_STRETCH stretch = DWRITE_FONT_STRETCH_NORMAL;

    [[nodiscard]] std::wstring CacheIdentity() const
    {
        return family + L"|" + std::to_wstring(static_cast<int>(weight)) + L"|" +
            std::to_wstring(static_cast<int>(style)) + L"|" +
            std::to_wstring(static_cast<int>(stretch));
    }
};

FontDescriptor ResolveFontDescriptor(
    const TextStyle& textStyle, IDWriteFont* borrowedHostFont)
{
    FontDescriptor descriptor;
    if (!textStyle.fontFamily.empty()) descriptor.family = textStyle.fontFamily;
    if (borrowedHostFont == nullptr) return descriptor;

    descriptor.weight = borrowedHostFont->GetWeight();
    descriptor.style = borrowedHostFont->GetStyle();
    descriptor.stretch = borrowedHostFont->GetStretch();

    ComPtr<IDWriteFontFamily> family;
    if (FAILED(borrowedHostFont->GetFontFamily(family.GetAddressOf())) || family == nullptr)
        return descriptor;
    ComPtr<IDWriteLocalizedStrings> names;
    if (FAILED(family->GetFamilyNames(names.GetAddressOf())) || names == nullptr)
        return descriptor;

    UINT32 index = 0;
    BOOL exists = FALSE;
    if (FAILED(names->FindLocaleName(L"en-us", &index, &exists)) || !exists) index = 0;
    UINT32 length = 0;
    if (FAILED(names->GetStringLength(index, &length)) || length == 0) return descriptor;
    std::wstring resolved(static_cast<std::size_t>(length) + 1, L'\0');
    if (SUCCEEDED(names->GetString(index, resolved.data(), length + 1)))
    {
        resolved.resize(length);
        descriptor.family = std::move(resolved);
    }
    return descriptor;
}

struct TextLayoutResult
{
    ComPtr<IDWriteTextLayout> layout;
    TextMetrics metrics;
};
}

struct TextRenderer::Implementation
{
    struct CachedTexture
    {
        ComPtr<ID3D11Texture2D> texture;
        ComPtr<ID3D11ShaderResourceView> shaderResource;
        TextMetrics metrics;
        TextPixelSize pixels;
    };

    std::mutex mutex;
    ComPtr<IDWriteFactory> writeFactory;
    ComPtr<ID2D1Factory1> d2dFactory;

    ComPtr<ID3D11Device> device;
    ComPtr<ID2D1Device> d2dDevice;
    ComPtr<ID2D1DeviceContext> d2dContext;
    ComPtr<ID3D11VertexShader> vertexShader;
    ComPtr<ID3D11PixelShader> pixelShader;
    ComPtr<ID3D11InputLayout> inputLayout;
    ComPtr<ID3D11Buffer> vertexBuffer;
    ComPtr<ID3D11Buffer> constantBuffer;
    ComPtr<ID3D11SamplerState> sampler;
    ComPtr<ID3D11BlendState> blendState;
    ComPtr<ID3D11RasterizerState> rasterizerState;
    ComPtr<ID3D11RasterizerState> scissorRasterizerState;
    ComPtr<ID3D11DepthStencilState> depthStencilState;

    TextTextureCachePolicy cachePolicy{kMaximumCacheEntries, kMaximumCacheBytes};
    std::unordered_map<TextTextureCacheKey, CachedTexture, TextTextureCacheKeyHash> cache;

    bool EnsureFactories()
    {
        if (writeFactory == nullptr)
        {
            if (FAILED(DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED,
                __uuidof(IDWriteFactory),
                reinterpret_cast<IUnknown**>(writeFactory.GetAddressOf()))))
                return false;
        }
        if (d2dFactory == nullptr)
        {
            D2D1_FACTORY_OPTIONS options{};
            if (FAILED(D2D1CreateFactory(D2D1_FACTORY_TYPE_MULTI_THREADED,
                __uuidof(ID2D1Factory1), &options,
                reinterpret_cast<void**>(d2dFactory.GetAddressOf()))))
                return false;
        }
        return true;
    }

    TextLayoutResult CreateLayout(
        std::wstring_view text, const TextStyle& style,
        const FontDescriptor& font)
    {
        TextLayoutResult result;
        if (!EnsureFactories() || !IsDrawableText(text) ||
            !std::isfinite(style.fontSize) || style.fontSize <= 0.0f ||
            text.size() > (std::numeric_limits<UINT32>::max)())
            return result;

        ComPtr<IDWriteTextFormat> format;
        if (FAILED(writeFactory->CreateTextFormat(font.family.c_str(), nullptr,
            font.weight, font.style, font.stretch, style.fontSize, L"en-us",
            format.GetAddressOf())))
            return result;
        format->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);

        if (FAILED(writeFactory->CreateTextLayout(text.data(),
            static_cast<UINT32>(text.size()), format.Get(),
            static_cast<float>(kTextTextureMaximumWidth),
            static_cast<float>(kTextTextureMaximumHeight),
            result.layout.GetAddressOf())))
            return {};

        DWRITE_TEXT_METRICS metrics{};
        if (FAILED(result.layout->GetMetrics(&metrics))) return {};
        result.metrics.width = metrics.widthIncludingTrailingWhitespace;
        result.metrics.height = metrics.height;

        UINT32 lineCount = 0;
        result.layout->GetLineMetrics(nullptr, 0, &lineCount);
        if (lineCount != 0)
        {
            std::vector<DWRITE_LINE_METRICS> lines(lineCount);
            if (SUCCEEDED(result.layout->GetLineMetrics(
                lines.data(), lineCount, &lineCount)) && !lines.empty())
                result.metrics.baseline = lines.front().baseline;
        }
        return result;
    }

    void ClearDeviceResourcesUnlocked()
    {
        cache.clear();
        cachePolicy.Clear();
        depthStencilState.Reset();
        scissorRasterizerState.Reset();
        rasterizerState.Reset();
        blendState.Reset();
        sampler.Reset();
        constantBuffer.Reset();
        vertexBuffer.Reset();
        inputLayout.Reset();
        pixelShader.Reset();
        vertexShader.Reset();
        d2dContext.Reset();
        d2dDevice.Reset();
        device.Reset();
    }

    bool EnsureDevice(ID3D11Device* requestedDevice)
    {
        if (requestedDevice == nullptr) return false;
        const bool ready = device.Get() == requestedDevice && d2dContext != nullptr &&
            vertexShader != nullptr && pixelShader != nullptr && inputLayout != nullptr &&
            vertexBuffer != nullptr && constantBuffer != nullptr && sampler != nullptr &&
            blendState != nullptr && rasterizerState != nullptr &&
            scissorRasterizerState != nullptr && depthStencilState != nullptr;
        if (ready) return true;
        ClearDeviceResourcesUnlocked();
        if (!EnsureFactories()) return false;
        device = requestedDevice;

        ComPtr<IDXGIDevice> dxgiDevice;
        if (FAILED(device.As(&dxgiDevice))) return false;
        if (FAILED(d2dFactory->CreateDevice(dxgiDevice.Get(), d2dDevice.GetAddressOf())))
            return false;
        if (FAILED(d2dDevice->CreateDeviceContext(
            D2D1_DEVICE_CONTEXT_OPTIONS_NONE, d2dContext.GetAddressOf())))
            return false;

        ComPtr<ID3DBlob> vertexBytecode;
        ComPtr<ID3DBlob> pixelBytecode;
        if (FAILED(D3DCompile(kTextShader, sizeof(kTextShader) - 1, nullptr,
            nullptr, nullptr, "VSMain", "vs_4_0", 0, 0,
            vertexBytecode.GetAddressOf(), nullptr)) ||
            FAILED(D3DCompile(kTextShader, sizeof(kTextShader) - 1, nullptr,
            nullptr, nullptr, "PSMain", "ps_4_0", 0, 0,
            pixelBytecode.GetAddressOf(), nullptr)))
            return false;
        if (FAILED(device->CreateVertexShader(vertexBytecode->GetBufferPointer(),
            vertexBytecode->GetBufferSize(), nullptr, vertexShader.GetAddressOf())) ||
            FAILED(device->CreatePixelShader(pixelBytecode->GetBufferPointer(),
            pixelBytecode->GetBufferSize(), nullptr, pixelShader.GetAddressOf())))
            return false;

        const std::array<D3D11_INPUT_ELEMENT_DESC, 2> elements = {{
            {"POSITION", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 0,
                D3D11_INPUT_PER_VERTEX_DATA, 0},
            {"TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 16,
                D3D11_INPUT_PER_VERTEX_DATA, 0}
        }};
        if (FAILED(device->CreateInputLayout(elements.data(),
            static_cast<UINT>(elements.size()), vertexBytecode->GetBufferPointer(),
            vertexBytecode->GetBufferSize(), inputLayout.GetAddressOf())))
            return false;

        D3D11_BUFFER_DESC vertexDescription{};
        vertexDescription.ByteWidth = sizeof(TextVertex) * 6;
        vertexDescription.Usage = D3D11_USAGE_DYNAMIC;
        vertexDescription.BindFlags = D3D11_BIND_VERTEX_BUFFER;
        vertexDescription.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
        if (FAILED(device->CreateBuffer(&vertexDescription, nullptr,
            vertexBuffer.GetAddressOf()))) return false;

        D3D11_BUFFER_DESC constantDescription{};
        constantDescription.ByteWidth = 16;
        constantDescription.Usage = D3D11_USAGE_DYNAMIC;
        constantDescription.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
        constantDescription.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
        if (FAILED(device->CreateBuffer(&constantDescription, nullptr,
            constantBuffer.GetAddressOf()))) return false;

        D3D11_SAMPLER_DESC samplerDescription{};
        samplerDescription.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
        samplerDescription.AddressU = D3D11_TEXTURE_ADDRESS_CLAMP;
        samplerDescription.AddressV = D3D11_TEXTURE_ADDRESS_CLAMP;
        samplerDescription.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
        samplerDescription.MaxLOD = D3D11_FLOAT32_MAX;
        if (FAILED(device->CreateSamplerState(&samplerDescription,
            sampler.GetAddressOf()))) return false;

        D3D11_BLEND_DESC blendDescription{};
        auto& renderTarget = blendDescription.RenderTarget[0];
        renderTarget.BlendEnable = TRUE;
        renderTarget.SrcBlend = D3D11_BLEND_ONE;
        renderTarget.DestBlend = D3D11_BLEND_INV_SRC_ALPHA;
        renderTarget.BlendOp = D3D11_BLEND_OP_ADD;
        renderTarget.SrcBlendAlpha = D3D11_BLEND_ONE;
        renderTarget.DestBlendAlpha = D3D11_BLEND_INV_SRC_ALPHA;
        renderTarget.BlendOpAlpha = D3D11_BLEND_OP_ADD;
        renderTarget.RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
        if (FAILED(device->CreateBlendState(&blendDescription,
            blendState.GetAddressOf()))) return false;

        D3D11_RASTERIZER_DESC rasterizerDescription{};
        rasterizerDescription.FillMode = D3D11_FILL_SOLID;
        rasterizerDescription.CullMode = D3D11_CULL_NONE;
        rasterizerDescription.DepthClipEnable = TRUE;
        if (FAILED(device->CreateRasterizerState(&rasterizerDescription,
            rasterizerState.GetAddressOf()))) return false;
        rasterizerDescription.ScissorEnable = TRUE;
        if (FAILED(device->CreateRasterizerState(&rasterizerDescription,
            scissorRasterizerState.GetAddressOf()))) return false;

        D3D11_DEPTH_STENCIL_DESC depthDescription{};
        depthDescription.DepthEnable = FALSE;
        depthDescription.StencilEnable = FALSE;
        return SUCCEEDED(device->CreateDepthStencilState(&depthDescription,
            depthStencilState.GetAddressOf()));
    }

    CachedTexture* FindCached(const TextTextureCacheKey& key)
    {
        const auto found = cache.find(key);
        if (found == cache.end()) return nullptr;
        cachePolicy.Touch(key);
        return &found->second;
    }

    CachedTexture* Rasterize(const TextTextureCacheKey& key,
        TextLayoutResult layout)
    {
        TextPixelSize pixels;
        if (layout.layout == nullptr ||
            !TryComputeTextTextureSize(
                {layout.metrics.width, layout.metrics.height}, kTexturePadding, pixels))
            return nullptr;

        D3D11_TEXTURE2D_DESC description{};
        description.Width = pixels.width;
        description.Height = pixels.height;
        description.MipLevels = 1;
        description.ArraySize = 1;
        description.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
        description.SampleDesc.Count = 1;
        description.Usage = D3D11_USAGE_DEFAULT;
        description.BindFlags = D3D11_BIND_RENDER_TARGET |
            D3D11_BIND_SHADER_RESOURCE;

        CachedTexture created;
        created.metrics = layout.metrics;
        created.pixels = pixels;
        if (FAILED(device->CreateTexture2D(&description, nullptr,
            created.texture.GetAddressOf()))) return nullptr;

        ComPtr<IDXGISurface> surface;
        if (FAILED(created.texture.As(&surface))) return nullptr;
        const auto properties = D2D1::BitmapProperties1(D2D1_BITMAP_OPTIONS_TARGET,
            D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM,
                D2D1_ALPHA_MODE_PREMULTIPLIED), 96.0f, 96.0f);
        ComPtr<ID2D1Bitmap1> bitmap;
        if (FAILED(d2dContext->CreateBitmapFromDxgiSurface(surface.Get(),
            &properties, bitmap.GetAddressOf()))) return nullptr;
        ComPtr<ID2D1SolidColorBrush> brush;
        if (FAILED(d2dContext->CreateSolidColorBrush(
            D2D1::ColorF(1.0f, 1.0f), brush.GetAddressOf()))) return nullptr;

        d2dContext->SetTarget(bitmap.Get());
        d2dContext->BeginDraw();
        d2dContext->Clear(D2D1::ColorF(0.0f, 0.0f));
        d2dContext->DrawTextLayout(
            D2D1::Point2F(static_cast<float>(kTexturePadding),
                static_cast<float>(kTexturePadding)),
            layout.layout.Get(), brush.Get(), D2D1_DRAW_TEXT_OPTIONS_CLIP);
        const HRESULT drawResult = d2dContext->EndDraw();
        d2dContext->SetTarget(nullptr);
        if (FAILED(drawResult)) return nullptr;
        if (FAILED(device->CreateShaderResourceView(created.texture.Get(), nullptr,
            created.shaderResource.GetAddressOf()))) return nullptr;

        const std::size_t bytes = static_cast<std::size_t>(pixels.width) *
            pixels.height * 4u;
        for (const TextTextureCacheKey& evicted : cachePolicy.Record(key, bytes))
            cache.erase(evicted);
        auto [iterator, inserted] = cache.emplace(key, std::move(created));
        return inserted ? &iterator->second : nullptr;
    }
};

TextRenderer::TextRenderer() : implementation(new Implementation) {}
TextRenderer::~TextRenderer() { delete implementation; }

TextMetrics TextRenderer::MeasureText(
    std::wstring_view text, const TextStyle& style, IDWriteFont* borrowedHostFont)
{
    std::scoped_lock lock(implementation->mutex);
    const FontDescriptor font = ResolveFontDescriptor(style, borrowedHostFont);
    return implementation->CreateLayout(text, style, font).metrics;
}

bool TextRenderer::RenderText(const FormalTextRenderTarget& target,
    const TextDrawCommand& command, IDWriteFont* borrowedHostFont)
{
    if (target.device == nullptr || target.context == nullptr ||
        target.renderTarget == nullptr || target.width <= 0 || target.height <= 0 ||
        !IsDrawableText(command.text) ||
        ClampTextOpacity(command.style.opacity) == 0.0f ||
        ClampTextOpacity(command.style.renderAlpha) == 0.0f ||
        !std::isfinite(command.style.rotationRadians))
        return false;

    constexpr float halfPi = 1.57079632679489661923f;
    const float rotation = std::abs(command.style.rotationRadians) < 1.0e-6f
        ? 0.0f : command.style.rotationRadians;
    if (rotation != 0.0f && std::abs(rotation + halfPi) > 1.0e-5f)
        return false;

    std::scoped_lock lock(implementation->mutex);
    if (!implementation->EnsureDevice(target.device)) return false;

    const FontDescriptor font = ResolveFontDescriptor(command.style, borrowedHostFont);
    TextTextureCacheKey key{
        std::wstring(command.text), font.CacheIdentity(), command.style.fontSize,
        96u, reinterpret_cast<std::uintptr_t>(target.device)};
    Implementation::CachedTexture* cached = implementation->FindCached(key);
    if (cached == nullptr)
    {
        cached = implementation->Rasterize(key,
            implementation->CreateLayout(command.text, command.style, font));
    }
    if (cached == nullptr) return false;

    const TextQuadBounds quad = PlaceTextTextureQuad(command.position,
        {cached->metrics.width, cached->metrics.height}, cached->pixels,
        kTexturePadding,
        command.style.horizontalAlignment, command.style.verticalAlignment);
    const float halfWidth = static_cast<float>(target.width) * 0.5f;
    const float halfHeight = static_cast<float>(target.height) * 0.5f;
    const TextPoint topLeft = RotateTextPoint(
        {quad.left, quad.top}, command.position, rotation);
    const TextPoint topRight = RotateTextPoint(
        {quad.right, quad.top}, command.position, rotation);
    const TextPoint bottomRight = RotateTextPoint(
        {quad.right, quad.bottom}, command.position, rotation);
    const TextPoint bottomLeft = RotateTextPoint(
        {quad.left, quad.bottom}, command.position, rotation);
    const std::array<TextVertex, 6> vertices = {{
        {topLeft.x / halfWidth, -topLeft.y / halfHeight, 0, 1, 0, 0},
        {topRight.x / halfWidth, -topRight.y / halfHeight, 0, 1, 1, 0},
        {bottomRight.x / halfWidth, -bottomRight.y / halfHeight, 0, 1, 1, 1},
        {topLeft.x / halfWidth, -topLeft.y / halfHeight, 0, 1, 0, 0},
        {bottomRight.x / halfWidth, -bottomRight.y / halfHeight, 0, 1, 1, 1},
        {bottomLeft.x / halfWidth, -bottomLeft.y / halfHeight, 0, 1, 0, 1}
    }};

    D3D11_MAPPED_SUBRESOURCE mapped{};
    if (FAILED(target.context->Map(implementation->vertexBuffer.Get(), 0,
        D3D11_MAP_WRITE_DISCARD, 0, &mapped))) return false;
    std::memcpy(mapped.pData, vertices.data(), sizeof(vertices));
    target.context->Unmap(implementation->vertexBuffer.Get(), 0);

    const TextTint tint = MakeTextTint(command.style.color,
        command.style.opacity, command.style.renderAlpha);
    if (FAILED(target.context->Map(implementation->constantBuffer.Get(), 0,
        D3D11_MAP_WRITE_DISCARD, 0, &mapped))) return false;
    std::memcpy(mapped.pData, &tint, sizeof(tint));
    target.context->Unmap(implementation->constantBuffer.Get(), 0);

    D3D11_VIEWPORT viewport{};
    viewport.Width = static_cast<float>(target.width);
    viewport.Height = static_cast<float>(target.height);
    viewport.MinDepth = 0.0f;
    viewport.MaxDepth = 1.0f;
    target.context->OMSetRenderTargets(1, &target.renderTarget, nullptr);
    target.context->RSSetViewports(1, &viewport);

    if (command.style.clipRect.has_value())
    {
        const TextRect& clip = *command.style.clipRect;
        D3D11_RECT rectangle{
            static_cast<LONG>((std::max)(0.0f, std::floor(clip.left + halfWidth))),
            static_cast<LONG>((std::max)(0.0f, std::floor(clip.top + halfHeight))),
            static_cast<LONG>((std::min)(static_cast<float>(target.width),
                std::ceil(clip.right + halfWidth))),
            static_cast<LONG>((std::min)(static_cast<float>(target.height),
                std::ceil(clip.bottom + halfHeight)))};
        if (rectangle.right <= rectangle.left || rectangle.bottom <= rectangle.top)
            return false;
        target.context->RSSetState(implementation->scissorRasterizerState.Get());
        target.context->RSSetScissorRects(1, &rectangle);
    }
    else target.context->RSSetState(implementation->rasterizerState.Get());

    const UINT stride = sizeof(TextVertex);
    const UINT offset = 0;
    ID3D11Buffer* vertexBuffer = implementation->vertexBuffer.Get();
    target.context->IASetInputLayout(implementation->inputLayout.Get());
    target.context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    target.context->IASetVertexBuffers(0, 1, &vertexBuffer, &stride, &offset);
    target.context->VSSetShader(implementation->vertexShader.Get(), nullptr, 0);
    target.context->PSSetShader(implementation->pixelShader.Get(), nullptr, 0);
    ID3D11ShaderResourceView* view = cached->shaderResource.Get();
    target.context->PSSetShaderResources(0, 1, &view);
    ID3D11SamplerState* sampler = implementation->sampler.Get();
    target.context->PSSetSamplers(0, 1, &sampler);
    ID3D11Buffer* constant = implementation->constantBuffer.Get();
    target.context->PSSetConstantBuffers(0, 1, &constant);
    const float blendFactor[4]{};
    target.context->OMSetBlendState(
        implementation->blendState.Get(), blendFactor, 0xffffffff);
    target.context->OMSetDepthStencilState(
        implementation->depthStencilState.Get(), 0);
    target.context->Draw(static_cast<UINT>(vertices.size()), 0);
    ID3D11ShaderResourceView* nullView = nullptr;
    target.context->PSSetShaderResources(0, 1, &nullView);
    return true;
}

void TextRenderer::ClearDeviceResources()
{
    std::scoped_lock lock(implementation->mutex);
    implementation->ClearDeviceResourcesUnlocked();
}

TextRenderer& GetFormalTextRenderer()
{
    static TextRenderer renderer;
    return renderer;
}

void ClearFormalTextRendererDeviceResources()
{
    GetFormalTextRenderer().ClearDeviceResources();
}
