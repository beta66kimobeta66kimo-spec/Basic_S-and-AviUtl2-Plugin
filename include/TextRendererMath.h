#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <list>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

enum class TextHorizontalAlignment
{
    Left,
    Center,
    Right
};

enum class TextVerticalAlignment
{
    Top,
    Middle,
    Bottom
};

struct TextPoint
{
    float x = 0.0f;
    float y = 0.0f;
};

struct TextSize
{
    float width = 0.0f;
    float height = 0.0f;
};

struct TextPixelSize
{
    std::uint32_t width = 0;
    std::uint32_t height = 0;
};

struct TextQuadBounds
{
    float left = 0.0f;
    float top = 0.0f;
    float right = 0.0f;
    float bottom = 0.0f;
};

[[nodiscard]] inline TextPoint RotateTextPoint(
    TextPoint point, TextPoint center, float radians) noexcept
{
    if (!std::isfinite(radians)) return point;
    const float sine = std::sin(radians);
    const float cosine = std::cos(radians);
    const float x = point.x - center.x;
    const float y = point.y - center.y;
    return {center.x + x * cosine - y * sine,
        center.y + x * sine + y * cosine};
}

struct TextTint
{
    float r = 0.0f;
    float g = 0.0f;
    float b = 0.0f;
    float a = 0.0f;
};

inline constexpr std::uint32_t kTextTextureMaximumWidth = 4096;
inline constexpr std::uint32_t kTextTextureMaximumHeight = 2048;
inline constexpr std::uint64_t kTextTextureMaximumPixels = 4ull * 1024ull * 1024ull;

[[nodiscard]] inline float ClampTextOpacity(float value) noexcept
{
    return (std::clamp)(std::isfinite(value) ? value : 0.0f, 0.0f, 1.0f);
}

[[nodiscard]] inline TextTint MakeTextTint(
    std::uint32_t rgb, float opacity, float renderAlpha) noexcept
{
    const float alpha = ClampTextOpacity(opacity) * ClampTextOpacity(renderAlpha);
    return {
        static_cast<float>((rgb >> 16) & 0xffu) / 255.0f,
        static_cast<float>((rgb >> 8) & 0xffu) / 255.0f,
        static_cast<float>(rgb & 0xffu) / 255.0f,
        alpha
    };
}

[[nodiscard]] inline TextPoint AlignTextTopLeft(
    TextPoint anchor,
    TextSize content,
    TextHorizontalAlignment horizontal,
    TextVerticalAlignment vertical) noexcept
{
    if (horizontal == TextHorizontalAlignment::Center) anchor.x -= content.width * 0.5f;
    else if (horizontal == TextHorizontalAlignment::Right) anchor.x -= content.width;
    if (vertical == TextVerticalAlignment::Middle) anchor.y -= content.height * 0.5f;
    else if (vertical == TextVerticalAlignment::Bottom) anchor.y -= content.height;
    return anchor;
}

[[nodiscard]] inline TextQuadBounds PlaceTextTextureQuad(
    TextPoint anchor,
    TextSize content,
    TextPixelSize texture,
    std::uint32_t padding,
    TextHorizontalAlignment horizontal,
    TextVerticalAlignment vertical) noexcept
{
    const TextPoint contentTopLeft = AlignTextTopLeft(
        anchor, content, horizontal, vertical);
    const float left = contentTopLeft.x - static_cast<float>(padding);
    const float top = contentTopLeft.y - static_cast<float>(padding);
    return {left, top, left + static_cast<float>(texture.width),
        top + static_cast<float>(texture.height)};
}

[[nodiscard]] inline bool TryComputeTextTextureSize(
    TextSize measured,
    std::uint32_t padding,
    TextPixelSize& result) noexcept
{
    result = {};
    if (!std::isfinite(measured.width) || !std::isfinite(measured.height) ||
        measured.width <= 0.0f || measured.height <= 0.0f)
        return false;

    const double width = std::ceil(static_cast<double>(measured.width)) +
        2.0 * static_cast<double>(padding);
    const double height = std::ceil(static_cast<double>(measured.height)) +
        2.0 * static_cast<double>(padding);
    if (width <= 0.0 || height <= 0.0 ||
        width > kTextTextureMaximumWidth || height > kTextTextureMaximumHeight)
        return false;

    const auto pixelWidth = static_cast<std::uint32_t>(width);
    const auto pixelHeight = static_cast<std::uint32_t>(height);
    if (static_cast<std::uint64_t>(pixelWidth) * pixelHeight >
        kTextTextureMaximumPixels)
        return false;
    result = {pixelWidth, pixelHeight};
    return true;
}

[[nodiscard]] inline bool IsDrawableText(std::wstring_view text) noexcept
{
    return std::any_of(text.begin(), text.end(), [](wchar_t value)
    {
        return value != L' ' && value != L'\t' && value != L'\r' && value != L'\n';
    });
}

struct TextTextureCacheKey
{
    std::wstring text;
    std::wstring fontFamily;
    float fontSize = 0.0f;
    std::uint32_t dpi = 96;
    std::uintptr_t deviceIdentity = 0;

    bool operator==(const TextTextureCacheKey&) const = default;
};

struct TextTextureCacheKeyHash
{
    [[nodiscard]] std::size_t operator()(const TextTextureCacheKey& key) const noexcept
    {
        std::size_t hash = std::hash<std::wstring>{}(key.text);
        const auto combine = [&hash](std::size_t value)
        {
            hash ^= value + 0x9e3779b9u + (hash << 6) + (hash >> 2);
        };
        combine(std::hash<std::wstring>{}(key.fontFamily));
        combine(std::hash<float>{}(key.fontSize));
        combine(std::hash<std::uint32_t>{}(key.dpi));
        combine(std::hash<std::uintptr_t>{}(key.deviceIdentity));
        return hash;
    }
};

// Device resources live outside this pure policy. Record() returns keys which
// the owner must evict from its COM-resource map.
class TextTextureCachePolicy
{
public:
    TextTextureCachePolicy(std::size_t maximumEntries, std::size_t maximumBytes)
        : maximumEntries(maximumEntries), maximumBytes(maximumBytes) {}

    [[nodiscard]] bool Contains(const TextTextureCacheKey& key) const
    {
        return entries.find(key) != entries.end();
    }

    void Touch(const TextTextureCacheKey& key)
    {
        const auto found = entries.find(key);
        if (found == entries.end()) return;
        order.splice(order.end(), order, found->second.order);
    }

    [[nodiscard]] std::vector<TextTextureCacheKey> Record(
        TextTextureCacheKey key, std::size_t bytes)
    {
        std::vector<TextTextureCacheKey> evicted;
        const auto existing = entries.find(key);
        if (existing != entries.end())
        {
            totalBytes -= existing->second.bytes;
            existing->second.bytes = bytes;
            totalBytes += bytes;
            Touch(key);
        }
        else
        {
            order.push_back(key);
            auto orderIterator = std::prev(order.end());
            entries.emplace(*orderIterator, Entry{bytes, orderIterator});
            totalBytes += bytes;
        }

        while (!order.empty() &&
            (entries.size() > maximumEntries || totalBytes > maximumBytes))
        {
            TextTextureCacheKey victim = order.front();
            const auto found = entries.find(victim);
            if (found != entries.end())
            {
                totalBytes -= found->second.bytes;
                entries.erase(found);
            }
            order.pop_front();
            evicted.push_back(std::move(victim));
        }
        return evicted;
    }

    void Clear()
    {
        entries.clear();
        order.clear();
        totalBytes = 0;
    }

    [[nodiscard]] std::size_t Size() const noexcept { return entries.size(); }
    [[nodiscard]] std::size_t Bytes() const noexcept { return totalBytes; }

private:
    struct Entry
    {
        std::size_t bytes;
        std::list<TextTextureCacheKey>::iterator order;
    };
    std::size_t maximumEntries;
    std::size_t maximumBytes;
    std::size_t totalBytes = 0;
    std::list<TextTextureCacheKey> order;
    std::unordered_map<TextTextureCacheKey, Entry, TextTextureCacheKeyHash> entries;
};

[[nodiscard]] inline bool TextDeviceChanged(
    const void* previous, const void* current) noexcept
{
    return previous != nullptr && current != nullptr && previous != current;
}
