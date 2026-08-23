#pragma once

#include <d3d11.h>
#include <wrl/client.h>

#include <memory>
#include <mutex>
#include <unordered_map>
#include <vector>

#include "Rendering/IRenderBackend.h"
#include "TextRenderer.h"
#include "ImageRenderer.h"

class AviUtlRenderBackend : public IRenderBackend, public ITextRenderBackend
    , public IImageRenderBackend
{
public:
    AviUtlRenderBackend(FILTER_PROC_VIDEO* video, int width, int height);
    ~AviUtlRenderBackend();

    AviUtlRenderBackend(const AviUtlRenderBackend&) = delete;
    AviUtlRenderBackend& operator=(const AviUtlRenderBackend&) = delete;

    static void ClearDevicePipelineCache();

    bool IsReady() const;

    // Formal-only text service. IRenderBackend remains unchanged so the
    // Custom Preview backend is not forced to implement a D3D text path.
    [[nodiscard]] TextMetrics MeasureText(
        std::wstring_view text,
        const TextStyle& style) override;
    bool DrawFormalText(const TextDrawCommand& command) override;
    bool DrawImageResource(const ImageResource& resource,
        const ImagePlacement& placement, double alpha) override;

    void DrawPolygon(
        VERTEX_TYPE type,
        const void* vertices,
        int vertexCount,
        LPCWSTR texture = nullptr
    ) override;

private:
    struct BackendVertex
    {
        float x;
        float y;
        float z;
        float w;
        float r;
        float g;
        float b;
        float a;
    };

    struct DevicePipeline;

    static std::mutex pipelineCacheMutex;
    static std::unordered_map<ID3D11Device*, std::shared_ptr<DevicePipeline>> pipelineCache;

    bool Initialize(int width, int height);
    bool EnsureVertexBuffer(size_t requiredVertexCount);
    void DrawColorVertices(
        const VERTEX_COLOR* vertices,
        int vertexCount,
        D3D11_PRIMITIVE_TOPOLOGY topology
    );

    static std::shared_ptr<DevicePipeline> AcquireDevicePipeline(
        ID3D11Device* device
    );
    static std::shared_ptr<DevicePipeline> CreateDevicePipeline(
        ID3D11Device* device
    );

    FILTER_PROC_VIDEO* video;
    int width = 0;
    int height = 0;
    bool ready = false;

    Microsoft::WRL::ComPtr<ID3D11Device> device;
    Microsoft::WRL::ComPtr<ID3D11DeviceContext> context;
    Microsoft::WRL::ComPtr<ID3D11RenderTargetView> renderTarget;
    std::shared_ptr<DevicePipeline> pipeline;

    Microsoft::WRL::ComPtr<ID3D11Buffer> vertexBuffer;
    size_t vertexBufferCapacity = 0;
    std::vector<BackendVertex> backendVertices;
    std::vector<VERTEX_COLOR> triangleVertices;
};
