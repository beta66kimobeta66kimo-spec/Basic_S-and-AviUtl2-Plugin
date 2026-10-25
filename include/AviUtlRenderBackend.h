#pragma once

#include <d3d11.h>
#include <wrl/client.h>

#include <memory>
#include <array>
#include <mutex>
#include <unordered_map>
#include <vector>

#include "filter2.h"
#include "Rendering/IRenderBackend.h"
#include "TextRenderer.h"
#include "ImageRenderer.h"

class AviUtlRenderBackend : public IRenderBackend, public ITextRenderBackend
    , public IImageRenderBackend
{
public:
    struct Viewport
    {
        int outputWidth = 0;
        int outputHeight = 0;
        double x = 0.0;
        double y = 0.0;
        double width = 0.0;
        double height = 0.0;
        bool initializeTarget = true;
        bool clipToTarget = false;
    };

    AviUtlRenderBackend(FILTER_PROC_VIDEO* video, int width, int height);
    AviUtlRenderBackend(FILTER_PROC_VIDEO* video, int logicalWidth,
        int logicalHeight, Viewport viewport);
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
    bool DrawImageResourceQuad(const ImageResource& resource,
        const std::array<std::pair<double, double>, 4>& quad,
        double alpha);

    void DrawColoredPrimitives(
        RenderPrimitiveType type,
        const RenderColorVertex* vertices,
        std::size_t vertexCount) override;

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
    [[nodiscard]] float TransformX(float value) const noexcept;
    [[nodiscard]] float TransformY(float value) const noexcept;
    bool EnsureVertexBuffer(size_t requiredVertexCount);
    bool DrawImageResourceQuadUv(const ImageResource& resource,
        const std::array<std::pair<double,double>,4>& quad,
        const std::array<std::pair<float,float>,4>& uv, double alpha);
    void DrawColorVertices(
        const RenderColorVertex* vertices,
        std::size_t vertexCount,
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
    int outputWidth = 0;
    int outputHeight = 0;
    double targetX = 0.0;
    double targetY = 0.0;
    double targetWidth = 0.0;
    double targetHeight = 0.0;
    bool initializeTarget = true;
    bool clipToTarget = false;
    bool ready = false;

    Microsoft::WRL::ComPtr<ID3D11Device> device;
    Microsoft::WRL::ComPtr<ID3D11DeviceContext> context;
    Microsoft::WRL::ComPtr<ID3D11RenderTargetView> renderTarget;
    std::shared_ptr<DevicePipeline> pipeline;

    Microsoft::WRL::ComPtr<ID3D11Buffer> vertexBuffer;
    size_t vertexBufferCapacity = 0;
    std::vector<BackendVertex> backendVertices;
    std::vector<RenderColorVertex> triangleVertices;
};
