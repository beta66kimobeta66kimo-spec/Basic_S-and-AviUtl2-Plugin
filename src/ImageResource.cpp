#include "ImageResource.h"

#include <windows.h>
#include <wincodec.h>
#include <wrl/client.h>
#include <limits>
#include <algorithm>

using Microsoft::WRL::ComPtr;

namespace
{
bool Metadata(const std::wstring& path, std::uint64_t& size, std::uint64_t& write)
{
    WIN32_FILE_ATTRIBUTE_DATA data{};
    if (path.empty() || !GetFileAttributesExW(path.c_str(), GetFileExInfoStandard, &data) ||
        (data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) return false;
    size = (static_cast<std::uint64_t>(data.nFileSizeHigh) << 32) | data.nFileSizeLow;
    write = (static_cast<std::uint64_t>(data.ftLastWriteTime.dwHighDateTime) << 32) |
        data.ftLastWriteTime.dwLowDateTime;
    return true;
}

std::shared_ptr<ImageResource> Decode(const std::wstring& original,
    const std::wstring& normalized)
{
    auto result = std::make_shared<ImageResource>();
    result->sourcePath = original; result->normalizedPath = normalized;
    if (normalized.empty()) { result->error = ImageResourceError::EmptyPath; return result; }
    std::uint64_t ignoredSize = 0, ignoredWrite = 0;
    if (!Metadata(normalized, ignoredSize, ignoredWrite))
    { result->error = ImageResourceError::FileUnavailable; return result; }
    struct ComGuard { HRESULT result; ~ComGuard(){ if(result==S_OK||result==S_FALSE) CoUninitialize(); } };
    ComGuard com{CoInitializeEx(nullptr, COINIT_MULTITHREADED)};
    ComPtr<IWICImagingFactory> factory;
    HRESULT hr = CoCreateInstance(CLSID_WICImagingFactory, nullptr,
        CLSCTX_INPROC_SERVER, IID_PPV_ARGS(factory.GetAddressOf()));
    ComPtr<IWICBitmapDecoder> decoder; ComPtr<IWICBitmapFrameDecode> frame;
    ComPtr<IWICFormatConverter> converter;
    if (SUCCEEDED(hr)) hr = factory->CreateDecoderFromFilename(normalized.c_str(),
        nullptr, GENERIC_READ, WICDecodeMetadataCacheOnLoad, decoder.GetAddressOf());
    if (SUCCEEDED(hr)) hr = decoder->GetFrame(0, frame.GetAddressOf());
    if (SUCCEEDED(hr)) hr = factory->CreateFormatConverter(converter.GetAddressOf());
    if (SUCCEEDED(hr)) hr = converter->Initialize(frame.Get(), GUID_WICPixelFormat32bppRGBA,
        WICBitmapDitherTypeNone, nullptr, 0.0, WICBitmapPaletteTypeCustom);
    UINT width = 0, height = 0;
    if (SUCCEEDED(hr)) hr = converter->GetSize(&width, &height);
    const std::uint64_t bytes = static_cast<std::uint64_t>(width) * height * 4;
    if (SUCCEEDED(hr) && (width == 0 || height == 0 || bytes > (std::numeric_limits<UINT>::max)()))
    { result->error = ImageResourceError::InvalidDimensions; hr = E_INVALIDARG; }
    if (SUCCEEDED(hr))
    {
        result->pixels.resize(static_cast<std::size_t>(bytes));
        hr = converter->CopyPixels(nullptr, width * 4, static_cast<UINT>(bytes), result->pixels.data());
    }
    if (SUCCEEDED(hr))
    { result->width = width; result->height = height; result->error = ImageResourceError::None; }
    else if (result->error != ImageResourceError::InvalidDimensions)
        result->error = ImageResourceError::DecodeFailed;
    return result;
}
}

bool ImageResource::IsValid() const noexcept
{ return error == ImageResourceError::None && width > 0 && height > 0 && pixels.size() == static_cast<std::size_t>(width) * height * 4; }

bool ShouldRequestBackgroundImageResource(
    const BackgroundImageRequestState& state) noexcept
{
    return state.enabled && !state.path.empty() &&
        state.opacity > 0.0 && state.opacity <= 100.0;
}

bool ShouldDrawBackgroundImage(const BackgroundImageRequestState& state,
    const ImageResource* resource) noexcept
{
    return ShouldRequestBackgroundImageResource(state) && resource != nullptr &&
        resource->IsValid();
}

std::wstring NormalizeImageResourcePath(const std::wstring& path)
{
    if (path.empty()) return {};
    const DWORD required = GetFullPathNameW(path.c_str(), 0, nullptr, nullptr);
    if (required == 0) return {};
    std::wstring normalized(required, L'\0');
    const DWORD written = GetFullPathNameW(path.c_str(), required, normalized.data(), nullptr);
    if (written == 0 || written >= required) return {};
    normalized.resize(written);
    std::replace(normalized.begin(), normalized.end(), L'/', L'\\');
    CharLowerBuffW(normalized.data(), static_cast<DWORD>(normalized.size()));
    return normalized;
}

std::shared_ptr<const ImageResource> ImageResourceCache::Resolve(const std::wstring& path)
{
    const std::wstring normalized = NormalizeImageResourcePath(path);
    std::uint64_t size = 0, write = 0; Metadata(normalized, size, write);
    std::scoped_lock lock(mutex_);
    const auto found = entries_.find(normalized);
    if (found != entries_.end() && found->second.size == size && found->second.writeTime == write)
    {
        return found->second.resource;
    }
    auto resource = Decode(path, normalized); ++decodeCount_;
    resource->revision = write ^ (size + 0x9e3779b97f4a7c15ULL + (write << 6) + (write >> 2));
    entries_[normalized] = {resource, size, write};
    return resource;
}
void ImageResourceCache::Clear() { std::scoped_lock lock(mutex_); entries_.clear(); decodeCount_ = 0; }
std::size_t ImageResourceCache::DecodeCount() const noexcept { std::scoped_lock lock(mutex_); return decodeCount_; }
ImageResourceCache& GetSharedImageResourceCache() { static ImageResourceCache cache; return cache; }
