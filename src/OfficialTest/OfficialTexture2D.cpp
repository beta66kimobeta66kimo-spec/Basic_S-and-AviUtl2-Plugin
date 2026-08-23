#include "OfficialTexture2D.h"

#include <d3d11.h>
#include <wrl/client.h>

using Microsoft::WRL::ComPtr;
bool OfficialTexture2D(
    FILTER_PROC_VIDEO* video,
    int width,
    int height)
{
    video->set_image_data(nullptr, width, height);

    auto texture = video->get_image_texture2d();

    ComPtr<ID3D11Device> device;
    texture->GetDevice(&device);

    ComPtr<ID3D11DeviceContext> context;
    device->GetImmediateContext(&context);

    D3D11_TEXTURE2D_DESC desc{};
    texture->GetDesc(&desc);

    D3D11_RENDER_TARGET_VIEW_DESC rtvDesc{};
    rtvDesc.Format = desc.Format;
    rtvDesc.ViewDimension = D3D11_RTV_DIMENSION_TEXTURE2D;

    ComPtr<ID3D11RenderTargetView> rtv;

    if (FAILED(device->CreateRenderTargetView(
        texture,
        &rtvDesc,
        &rtv)))
    {
        return false;
    }

    // 先固定測試紅色
    const float clearColor[4] =
    {
        1.0f,
        0.0f,
        0.0f,
        1.0f
    };

    context->ClearRenderTargetView(
        rtv.Get(),
        clearColor);

    return true;
}