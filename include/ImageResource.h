#pragma once

#include <cstdint>
#include <memory>
#include <mutex>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

enum class ImagePixelFormat { Rgba8 };
enum class ImageResourceError { None, EmptyPath, FileUnavailable, DecodeFailed, InvalidDimensions };

struct ImageResource
{
    std::wstring sourcePath;
    std::wstring normalizedPath;
    ImageResourceError error = ImageResourceError::EmptyPath;
    std::uint32_t width = 0;
    std::uint32_t height = 0;
    std::uint64_t revision = 0;
    ImagePixelFormat pixelFormat = ImagePixelFormat::Rgba8;
    std::vector<std::uint8_t> pixels;
    bool IsValid() const noexcept;
};

// Gate B.1 lifecycle contract: callers must pass this policy before touching
// path normalization, the filesystem, WIC, the cache, or a drawing backend.
struct BackgroundImageRequestState
{
    bool enabled = false;
    std::wstring_view path;
    double opacity = 100.0;
};

bool ShouldRequestBackgroundImageResource(
    const BackgroundImageRequestState& state) noexcept;
bool ShouldDrawBackgroundImage(const BackgroundImageRequestState& state,
    const ImageResource* resource) noexcept;

class ImageResourceCache
{
public:
    std::shared_ptr<const ImageResource> Resolve(const std::wstring& path);
    void Clear();
    std::size_t DecodeCount() const noexcept;
private:
    struct Entry { std::shared_ptr<const ImageResource> resource; std::uint64_t size = 0; std::uint64_t writeTime = 0; };
    mutable std::mutex mutex_;
    std::unordered_map<std::wstring, Entry> entries_;
    std::size_t decodeCount_ = 0;
};

ImageResourceCache& GetSharedImageResourceCache();
std::wstring NormalizeImageResourcePath(const std::wstring& path);
