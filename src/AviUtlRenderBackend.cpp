#include "AviUtlRenderBackend.h"

#include "plugin2.h"
#include "CompositeFormalLayout.h"
#include <algorithm>
#include <array>
#include <cstring>
#include <limits>
#include <mutex>
#include <unordered_map>
#include <functional>

#include <d3dcompiler.h>

namespace
{
constexpr char ShaderSource[] = R"(
struct VS_INPUT
{
    float4 position : POSITION;
    float4 color : COLOR;
};

struct VS_OUTPUT
{
    float4 position : SV_POSITION;
    float4 color : COLOR;
};

VS_OUTPUT VSMain(VS_INPUT input)
{
    VS_OUTPUT output;
    output.position = input.position;
    output.color = input.color;
    return output;
}

float4 PSMain(VS_OUTPUT input) : SV_TARGET
{
    return input.color;
}
)";

}

struct AviUtlRenderBackend::DevicePipeline
{
    Microsoft::WRL::ComPtr<ID3D11VertexShader> vertexShader;
    Microsoft::WRL::ComPtr<ID3D11PixelShader> pixelShader;
    Microsoft::WRL::ComPtr<ID3D11InputLayout> inputLayout;
    Microsoft::WRL::ComPtr<ID3D11BlendState> blendState;
    Microsoft::WRL::ComPtr<ID3D11RasterizerState> rasterizerState;
    Microsoft::WRL::ComPtr<ID3D11DepthStencilState> depthStencilState;
};
std::mutex AviUtlRenderBackend::pipelineCacheMutex;
std::unordered_map<ID3D11Device*, std::shared_ptr<AviUtlRenderBackend::DevicePipeline>>
    AviUtlRenderBackend::pipelineCache;


AviUtlRenderBackend::AviUtlRenderBackend(
    FILTER_PROC_VIDEO* video,
    int width,
    int height
)
    : AviUtlRenderBackend(video, width, height,
        Viewport{width, height, 0.0, 0.0,
            static_cast<double>(width), static_cast<double>(height), true, false})
{
}

AviUtlRenderBackend::AviUtlRenderBackend(FILTER_PROC_VIDEO* video,
    int logicalWidth, int logicalHeight, Viewport viewport)
    : video(video)
    , width(logicalWidth)
    , height(logicalHeight)
    , outputWidth(viewport.outputWidth)
    , outputHeight(viewport.outputHeight)
    , targetX(viewport.x)
    , targetY(viewport.y)
    , targetWidth(viewport.width)
    , targetHeight(viewport.height)
    , initializeTarget(viewport.initializeTarget)
    , clipToTarget(viewport.clipToTarget)
{
    ready = Initialize(outputWidth, outputHeight);
}

AviUtlRenderBackend::~AviUtlRenderBackend() = default;

void AviUtlRenderBackend::ClearDevicePipelineCache()
{
    std::scoped_lock lock(pipelineCacheMutex);
    pipelineCache.clear();
    ClearFormalTextRendererDeviceResources();
}

bool AviUtlRenderBackend::IsReady() const
{
    return ready;
}

TextMetrics AviUtlRenderBackend::MeasureText(
    std::wstring_view text, const TextStyle& style)
{
    IDWriteFont* borrowedFont = nullptr;
    if (video != nullptr && video->edit != nullptr &&
        video->edit->get_font != nullptr && !style.fontFamily.empty())
        borrowedFont = video->edit->get_font(style.fontFamily.c_str());
    // SDK ownership is undocumented: the pointer is borrowed only for this
    // call and is never retained, AddRef'd, or Release'd.
    TextStyle scaled = style;
    const double scale = (std::min)(targetWidth / (std::max)(width, 1),
        targetHeight / (std::max)(height, 1));
    scaled.fontSize = static_cast<float>(style.fontSize * scale);
    return GetFormalTextRenderer().MeasureText(text, scaled, borrowedFont);
}

bool AviUtlRenderBackend::DrawFormalText(const TextDrawCommand& command)
{
    if (!ready) return false;
    IDWriteFont* borrowedFont = nullptr;
    if (video != nullptr && video->edit != nullptr &&
        video->edit->get_font != nullptr && !command.style.fontFamily.empty())
        borrowedFont = video->edit->get_font(command.style.fontFamily.c_str());
    TextDrawCommand transformed = command;
    transformed.position = {TransformX(command.position.x),
        TransformY(command.position.y)};
    const double scale = (std::min)(targetWidth / (std::max)(width, 1),
        targetHeight / (std::max)(height, 1));
    transformed.style.fontSize = static_cast<float>(command.style.fontSize * scale);
    transformed.style.clipRect = TextRect{
        static_cast<float>(targetX - outputWidth * 0.5),
        static_cast<float>(targetY - outputHeight * 0.5),
        static_cast<float>(targetX + targetWidth - outputWidth * 0.5),
        static_cast<float>(targetY + targetHeight - outputHeight * 0.5)};
    const FormalTextRenderTarget target{device.Get(), context.Get(),
        renderTarget.Get(), outputWidth, outputHeight};
    return GetFormalTextRenderer().RenderText(target, transformed, borrowedFont);
}

bool AviUtlRenderBackend::DrawImageResource(const ImageResource& resource,
    const ImagePlacement& placement, double alpha)
{
    if (!placement.valid || !resource.IsValid()) return false;
    const auto& d=placement.destination;
    const float u0=static_cast<float>(placement.source.left/resource.width);
    const float v0=static_cast<float>(placement.source.top/resource.height);
    const float u1=static_cast<float>(placement.source.right/resource.width);
    const float v1=static_cast<float>(placement.source.bottom/resource.height);
    return DrawImageResourceQuadUv(resource, {{{d.left,d.top},{d.right,d.top},
        {d.right,d.bottom},{d.left,d.bottom}}},
        {{{u0,v0},{u1,v0},{u1,v1},{u0,v1}}},alpha);
}

bool AviUtlRenderBackend::DrawImageResourceQuad(const ImageResource& resource,
    const std::array<std::pair<double, double>, 4>& quad, double alpha)
{
    return DrawImageResourceQuadUv(resource,quad,
        {{{0.0f,0.0f},{1.0f,0.0f},{1.0f,1.0f},{0.0f,1.0f}}},alpha);
}

bool AviUtlRenderBackend::DrawImageResourceQuadUv(const ImageResource& resource,
    const std::array<std::pair<double,double>,4>& quad,
    const std::array<std::pair<float,float>,4>& uv,double alpha)
{
    if (!ready || !resource.IsValid() || alpha <= 0.0 ||
        video == nullptr || video->create_image_resource == nullptr ||
        video->get_image_resource_texture2d == nullptr ||
        video->draw_poly_to_resource == nullptr)
    {
        return false;
    }
    const std::size_t key = std::hash<std::wstring>{}(resource.normalizedPath) ^
        (static_cast<std::size_t>(resource.width) << 1) ^ resource.height ^
        static_cast<std::size_t>(resource.revision);
    const std::wstring name = L"resource:basic_s_background_" +
        std::to_wstring(static_cast<unsigned long long>(key));
    if (video->get_image_resource_texture2d(name.c_str()) == nullptr)
    {
        video->create_image_resource(name.c_str(),
            reinterpret_cast<const PIXEL_RGBA*>(resource.pixels.data()),
            static_cast<int>(resource.width), static_cast<int>(resource.height));
    }
    if (video->get_image_resource_texture2d(name.c_str()) == nullptr)
    {
        return false;
    }
    const float a=static_cast<float>((std::clamp)(alpha,0.0,1.0));
    const VERTEX_TEXTURE vertices[4]={
        {TransformX(static_cast<float>(quad[0].first)),TransformY(static_cast<float>(quad[0].second)),0,uv[0].first,uv[0].second,a},
        {TransformX(static_cast<float>(quad[1].first)),TransformY(static_cast<float>(quad[1].second)),0,uv[1].first,uv[1].second,a},
        {TransformX(static_cast<float>(quad[2].first)),TransformY(static_cast<float>(quad[2].second)),0,uv[2].first,uv[2].second,a},
        {TransformX(static_cast<float>(quad[3].first)),TransformY(static_cast<float>(quad[3].second)),0,uv[3].first,uv[3].second,a}};

    // The Basic_S chart is rendered into the current object image established
    // by set_image_data().  draw_poly() targets the Host framebuffer instead,
    // so a successful submission there does not become part of this object's
    // output.  Keep the official textured-quad contract, but explicitly target
    // the current object resource.
    if (video->set_culling_state != nullptr)
        video->set_culling_state(false);
    if (video->set_sampler_mode != nullptr)
        video->set_sampler_mode(SAMPLER_MODE::CLAMP);
    if (video->set_blend_mode != nullptr)
        video->set_blend_mode(BLEND_MODE::NONE);

    const bool submitted = video->draw_poly_to_resource(
        L"object", VERTEX_TYPE::QUAD_TEXTURE, vertices, 4, name.c_str());
    return submitted;
}

bool AviUtlRenderBackend::Initialize(int outputWidth, int outputHeight)
{
    if (video == nullptr || outputWidth <= 0 || outputHeight <= 0)
    {
        return false;
    }

    if (initializeTarget)
        video->set_image_data(nullptr, outputWidth, outputHeight);

    ID3D11Texture2D* texture = video->get_image_texture2d();
    if (texture == nullptr)
    {
        return false;
    }

    Microsoft::WRL::ComPtr<ID3D11Device> currentDevice;
    texture->GetDevice(currentDevice.GetAddressOf());
    if (currentDevice == nullptr)
    {
        return false;
    }

    Microsoft::WRL::ComPtr<ID3D11DeviceContext> currentContext;
    currentDevice->GetImmediateContext(currentContext.GetAddressOf());
    if (currentContext == nullptr)
    {
        return false;
    }

    Microsoft::WRL::ComPtr<ID3D11RenderTargetView> currentRenderTarget;
    if (FAILED(currentDevice->CreateRenderTargetView(
        texture,
        nullptr,
        currentRenderTarget.GetAddressOf())))
    {
        return false;
    }

    std::shared_ptr<DevicePipeline> currentPipeline =
        AcquireDevicePipeline(currentDevice.Get());
    if (currentPipeline == nullptr)
    {
        return false;
    }

    device = std::move(currentDevice);
    context = std::move(currentContext);
    renderTarget = std::move(currentRenderTarget);
    pipeline = std::move(currentPipeline);

    // A Composite child shares the already-created object render target.
    // Only the outer canvas owns target initialization/clearing; clearing from
    // a child viewport would erase all previously rendered lower-z elements.
    if (initializeTarget)
    {
        const float clearColor[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
        context->ClearRenderTargetView(renderTarget.Get(), clearColor);
    }

    D3D11_VIEWPORT viewport{};
    viewport.Width = static_cast<float>(outputWidth);
    viewport.Height = static_cast<float>(outputHeight);
    viewport.MinDepth = 0.0f;
    viewport.MaxDepth = 1.0f;

    context->OMSetRenderTargets(1, renderTarget.GetAddressOf(), nullptr);
    context->RSSetViewports(1, &viewport);

    return true;
}

float AviUtlRenderBackend::TransformX(float value) const noexcept
{
    const double scaled = value * targetWidth / (std::max)(width, 1);
    return static_cast<float>(targetX + targetWidth * 0.5 + scaled -
        outputWidth * 0.5);
}

float AviUtlRenderBackend::TransformY(float value) const noexcept
{
    const double scaled = value * targetHeight / (std::max)(height, 1);
    return static_cast<float>(targetY + targetHeight * 0.5 + scaled -
        outputHeight * 0.5);
}

std::shared_ptr<AviUtlRenderBackend::DevicePipeline>
AviUtlRenderBackend::AcquireDevicePipeline(ID3D11Device* device)
{
    std::scoped_lock lock(pipelineCacheMutex);

    const auto existing = pipelineCache.find(device);
    if (existing != pipelineCache.end())
    {
        return existing->second;
    }

    std::shared_ptr<DevicePipeline> pipeline = CreateDevicePipeline(device);
    if (pipeline != nullptr)
    {
        pipelineCache.emplace(device, pipeline);
    }

    return pipeline;
}

std::shared_ptr<AviUtlRenderBackend::DevicePipeline>
AviUtlRenderBackend::CreateDevicePipeline(ID3D11Device* device)
{
    Microsoft::WRL::ComPtr<ID3DBlob> vertexShaderBlob;
    Microsoft::WRL::ComPtr<ID3DBlob> pixelShaderBlob;

    if (FAILED(D3DCompile(
        ShaderSource,
        sizeof(ShaderSource) - 1,
        nullptr,
        nullptr,
        nullptr,
        "VSMain",
        "vs_5_0",
        0,
        0,
        vertexShaderBlob.GetAddressOf(),
        nullptr)))
    {
        return nullptr;
    }

    if (FAILED(D3DCompile(
        ShaderSource,
        sizeof(ShaderSource) - 1,
        nullptr,
        nullptr,
        nullptr,
        "PSMain",
        "ps_5_0",
        0,
        0,
        pixelShaderBlob.GetAddressOf(),
        nullptr)))
    {
        return nullptr;
    }

    auto pipeline = std::make_shared<DevicePipeline>();

    if (FAILED(device->CreateVertexShader(
        vertexShaderBlob->GetBufferPointer(),
        vertexShaderBlob->GetBufferSize(),
        nullptr,
        pipeline->vertexShader.GetAddressOf())))
    {
        return nullptr;
    }

    if (FAILED(device->CreatePixelShader(
        pixelShaderBlob->GetBufferPointer(),
        pixelShaderBlob->GetBufferSize(),
        nullptr,
        pipeline->pixelShader.GetAddressOf())))
    {
        return nullptr;
    }

    const std::array<D3D11_INPUT_ELEMENT_DESC, 2> inputElements =
    {{
        { "POSITION", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 0,
            D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "COLOR", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0,
            D3D11_APPEND_ALIGNED_ELEMENT, D3D11_INPUT_PER_VERTEX_DATA, 0 }
    }};

    if (FAILED(device->CreateInputLayout(
        inputElements.data(),
        static_cast<UINT>(inputElements.size()),
        vertexShaderBlob->GetBufferPointer(),
        vertexShaderBlob->GetBufferSize(),
        pipeline->inputLayout.GetAddressOf())))
    {
        return nullptr;
    }

    D3D11_BLEND_DESC blendDescription{};
    blendDescription.RenderTarget[0].BlendEnable = TRUE;
    blendDescription.RenderTarget[0].SrcBlend = D3D11_BLEND_SRC_ALPHA;
    blendDescription.RenderTarget[0].DestBlend = D3D11_BLEND_INV_SRC_ALPHA;
    blendDescription.RenderTarget[0].BlendOp = D3D11_BLEND_OP_ADD;
    blendDescription.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ONE;
    blendDescription.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_INV_SRC_ALPHA;
    blendDescription.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
    blendDescription.RenderTarget[0].RenderTargetWriteMask =
        D3D11_COLOR_WRITE_ENABLE_ALL;

    if (FAILED(device->CreateBlendState(
        &blendDescription,
        pipeline->blendState.GetAddressOf())))
    {
        return nullptr;
    }

    D3D11_RASTERIZER_DESC rasterizerDescription{};
    rasterizerDescription.FillMode = D3D11_FILL_SOLID;
    rasterizerDescription.CullMode = D3D11_CULL_NONE;
    rasterizerDescription.DepthClipEnable = TRUE;
    rasterizerDescription.ScissorEnable = TRUE;

    if (FAILED(device->CreateRasterizerState(
        &rasterizerDescription,
        pipeline->rasterizerState.GetAddressOf())))
    {
        return nullptr;
    }

    D3D11_DEPTH_STENCIL_DESC depthStencilDescription{};
    depthStencilDescription.DepthEnable = FALSE;
    depthStencilDescription.StencilEnable = FALSE;

    if (FAILED(device->CreateDepthStencilState(
        &depthStencilDescription,
        pipeline->depthStencilState.GetAddressOf())))
    {
        return nullptr;
    }

    return pipeline;
}

bool AviUtlRenderBackend::EnsureVertexBuffer(size_t requiredVertexCount)
{
    if (vertexBuffer != nullptr && vertexBufferCapacity >= requiredVertexCount)
    {
        return true;
    }

    const size_t maxVertexCount =
        (std::numeric_limits<UINT>::max)() / sizeof(BackendVertex);
    if (requiredVertexCount == 0 || requiredVertexCount > maxVertexCount)
    {
        return false;
    }

    const size_t doubledCapacity = vertexBufferCapacity > maxVertexCount / 2
        ? maxVertexCount
        : vertexBufferCapacity * 2;
    const size_t newCapacity = (std::max)((std::max)(requiredVertexCount, doubledCapacity), size_t{ 64 });

    D3D11_BUFFER_DESC bufferDescription{};
    bufferDescription.ByteWidth = static_cast<UINT>(
        newCapacity * sizeof(BackendVertex));
    bufferDescription.Usage = D3D11_USAGE_DYNAMIC;
    bufferDescription.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    bufferDescription.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;

    Microsoft::WRL::ComPtr<ID3D11Buffer> replacementBuffer;
    if (FAILED(device->CreateBuffer(
        &bufferDescription,
        nullptr,
        replacementBuffer.GetAddressOf())))
    {
        return false;
    }

    vertexBuffer = std::move(replacementBuffer);
    vertexBufferCapacity = newCapacity;
    return true;
}

void AviUtlRenderBackend::DrawColoredPrimitives(
    RenderPrimitiveType type,
    const RenderColorVertex* vertices,
    std::size_t vertexCount)
{
    if (!ready || vertices == nullptr ||
        !IsValidRenderPrimitiveCount(type, vertexCount))
    {
        return;
    }

    if (type == RenderPrimitiveType::TriangleList)
    {
        DrawColorVertices(
            vertices,
            vertexCount,
            D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST
        );
        return;
    }

    triangleVertices.clear();
    triangleVertices.reserve(static_cast<size_t>(vertexCount / 4) * 6);

    for (std::size_t index = 0; index < vertexCount; index += 4)
    {
        triangleVertices.push_back(vertices[index]);
        triangleVertices.push_back(vertices[index + 1]);
        triangleVertices.push_back(vertices[index + 2]);
        triangleVertices.push_back(vertices[index]);
        triangleVertices.push_back(vertices[index + 2]);
        triangleVertices.push_back(vertices[index + 3]);
    }

    DrawColorVertices(
        triangleVertices.data(),
        triangleVertices.size(),
        D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST
    );
}

void AviUtlRenderBackend::DrawColorVertices(
    const RenderColorVertex* vertices,
    std::size_t vertexCount,
    D3D11_PRIMITIVE_TOPOLOGY topology
)
{
    const size_t count = vertexCount;
    const size_t maxVertexCount =
        (std::numeric_limits<UINT>::max)() / sizeof(BackendVertex);
    if (count > maxVertexCount || !EnsureVertexBuffer(count))
    {
        return;
    }

    backendVertices.resize(count);

    const float halfWidth = static_cast<float>(outputWidth) * 0.5f;
    const float halfHeight = static_cast<float>(outputHeight) * 0.5f;

    for (std::size_t index = 0; index < vertexCount; ++index)
    {
        const RenderColorVertex& vertex = vertices[index];
        backendVertices[index] = {
            TransformX(vertex.x) / halfWidth,
            -TransformY(vertex.y) / halfHeight,
            0.0f,
            1.0f,
            vertex.r,
            vertex.g,
            vertex.b,
            vertex.a
        };
    }

    D3D11_MAPPED_SUBRESOURCE mappedResource{};
    if (FAILED(context->Map(
        vertexBuffer.Get(),
        0,
        D3D11_MAP_WRITE_DISCARD,
        0,
        &mappedResource)))
    {
        return;
    }

    std::memcpy(
        mappedResource.pData,
        backendVertices.data(),
        backendVertices.size() * sizeof(BackendVertex));
    context->Unmap(vertexBuffer.Get(), 0);

    const UINT stride = sizeof(BackendVertex);
    const UINT offset = 0;
    const float blendFactor[4] = { 0.0f, 0.0f, 0.0f, 0.0f };

    context->OMSetRenderTargets(1, renderTarget.GetAddressOf(), nullptr);
    context->IASetInputLayout(pipeline->inputLayout.Get());
    context->IASetPrimitiveTopology(topology);
    context->IASetVertexBuffers(
        0,
        1,
        vertexBuffer.GetAddressOf(),
        &stride,
        &offset
    );
    context->VSSetShader(pipeline->vertexShader.Get(), nullptr, 0);
    context->PSSetShader(pipeline->pixelShader.Get(), nullptr, 0);
    context->OMSetBlendState(pipeline->blendState.Get(), blendFactor, 0xffffffff);
    context->RSSetState(pipeline->rasterizerState.Get());
    D3D11_RECT scissor{};
    if (clipToTarget)
    {
        CompositeFormal::ElementViewport viewport;
        viewport.outputX = targetX;
        viewport.outputY = targetY;
        viewport.outputWidth = targetWidth;
        viewport.outputHeight = targetHeight;
        const auto clip = CompositeFormal::CalculateClipRect(viewport,
            outputWidth, outputHeight);
        scissor = {clip.left, clip.top, clip.right, clip.bottom};
    }
    else
    {
        scissor.right = outputWidth;
        scissor.bottom = outputHeight;
    }
    context->RSSetScissorRects(1, &scissor);
    context->OMSetDepthStencilState(pipeline->depthStencilState.Get(), 0);
    context->Draw(static_cast<UINT>(backendVertices.size()), 0);
}



