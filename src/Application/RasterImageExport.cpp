#include "Application/RasterImageExport.h"

#include <windows.h>
#include <wincodec.h>
#include <wrl/client.h>

#include <limits>

namespace Application
{
namespace
{
using Microsoft::WRL::ComPtr;
struct ComGuard
{
    HRESULT result = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    ~ComGuard() { if (SUCCEEDED(result)) CoUninitialize(); }
};
}

bool EncodePngBgra(const std::wstring& path, int width, int height,
    const std::uint8_t* pixels, std::size_t stride) noexcept
{
    if (path.empty() || !pixels || width <= 0 || height <= 0 ||
        stride < static_cast<std::size_t>(width) * 4u ||
        stride > (std::numeric_limits<UINT>::max)()) return false;
    ComGuard com;
    if (FAILED(com.result) && com.result != RPC_E_CHANGED_MODE) return false;
    ComPtr<IWICImagingFactory> factory;
    if (FAILED(CoCreateInstance(CLSID_WICImagingFactory, nullptr,
        CLSCTX_INPROC_SERVER, IID_PPV_ARGS(factory.GetAddressOf())))) return false;
    ComPtr<IWICStream> stream;
    if (FAILED(factory->CreateStream(stream.GetAddressOf())) ||
        FAILED(stream->InitializeFromFilename(path.c_str(), GENERIC_WRITE)))
        return false;
    ComPtr<IWICBitmapEncoder> encoder;
    if (FAILED(factory->CreateEncoder(GUID_ContainerFormatPng, nullptr,
        encoder.GetAddressOf())) || FAILED(encoder->Initialize(
            stream.Get(), WICBitmapEncoderNoCache))) return false;
    ComPtr<IWICBitmapFrameEncode> frame;
    ComPtr<IPropertyBag2> properties;
    if (FAILED(encoder->CreateNewFrame(frame.GetAddressOf(),
            properties.GetAddressOf())) ||
        FAILED(frame->Initialize(properties.Get())) ||
        FAILED(frame->SetSize(static_cast<UINT>(width),
            static_cast<UINT>(height)))) return false;
    WICPixelFormatGUID format = GUID_WICPixelFormat32bppBGRA;
    if (FAILED(frame->SetPixelFormat(&format)) ||
        format != GUID_WICPixelFormat32bppBGRA) return false;
    const std::size_t bytes = stride * static_cast<std::size_t>(height);
    if (bytes > (std::numeric_limits<UINT>::max)()) return false;
    return SUCCEEDED(frame->WritePixels(static_cast<UINT>(height),
        static_cast<UINT>(stride), static_cast<UINT>(bytes),
        const_cast<BYTE*>(pixels))) && SUCCEEDED(frame->Commit()) &&
        SUCCEEDED(encoder->Commit());
}
}
