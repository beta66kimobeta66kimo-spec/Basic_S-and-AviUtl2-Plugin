#include "TextRendererMath.h"

#include <cassert>
#include <cmath>
#include <limits>

namespace
{
bool Near(float left, float right)
{
    return std::abs(left - right) <= 1.0e-6f;
}
}

int main()
{
    const TextSize size{100.0f, 20.0f};
    const TextPoint anchor{50.0f, 40.0f};
    assert(Near(AlignTextTopLeft(anchor, size,
        TextHorizontalAlignment::Left, TextVerticalAlignment::Top).x, 50.0f));
    assert(Near(AlignTextTopLeft(anchor, size,
        TextHorizontalAlignment::Center, TextVerticalAlignment::Top).x, 0.0f));
    assert(Near(AlignTextTopLeft(anchor, size,
        TextHorizontalAlignment::Right, TextVerticalAlignment::Top).x, -50.0f));
    assert(Near(AlignTextTopLeft(anchor, size,
        TextHorizontalAlignment::Left, TextVerticalAlignment::Top).y, 40.0f));
    assert(Near(AlignTextTopLeft(anchor, size,
        TextHorizontalAlignment::Left, TextVerticalAlignment::Middle).y, 30.0f));
    assert(Near(AlignTextTopLeft(anchor, size,
        TextHorizontalAlignment::Left, TextVerticalAlignment::Bottom).y, 20.0f));

    const TextQuadBounds quad = PlaceTextTextureQuad(anchor, size,
        {104, 24}, 2, TextHorizontalAlignment::Center,
        TextVerticalAlignment::Middle);
    assert(Near(quad.left, -2.0f) && Near(quad.top, 28.0f));
    assert(Near(quad.right, 102.0f) && Near(quad.bottom, 52.0f));

    const TextTint red = MakeTextTint(0x00FF0000, 1.0f, 1.0f);
    const TextTint green = MakeTextTint(0x0000FF00, 1.0f, 1.0f);
    const TextTint blue = MakeTextTint(0x000000FF, 1.0f, 1.0f);
    assert(Near(red.r, 1.0f) && Near(red.g, 0.0f) && Near(red.b, 0.0f));
    assert(Near(green.r, 0.0f) && Near(green.g, 1.0f) && Near(green.b, 0.0f));
    assert(Near(blue.r, 0.0f) && Near(blue.g, 0.0f) && Near(blue.b, 1.0f));
    const TextTint composed = MakeTextTint(0x00804020, 0.5f, 0.25f);
    assert(Near(composed.a, 0.125f));
    assert(Near(ClampTextOpacity(-1.0f), 0.0f));
    assert(Near(ClampTextOpacity(0.0f), 0.0f));
    assert(Near(ClampTextOpacity(2.0f), 1.0f));
    assert(Near(ClampTextOpacity(
        (std::numeric_limits<float>::quiet_NaN)()), 0.0f));

    assert(!IsDrawableText(L""));
    assert(!IsDrawableText(L" \t\r\n"));
    assert(IsDrawableText(L"\u6E2C\u8A66 \u03BC \u00B1 \u03C3"));

    const TextPoint rotated = RotateTextPoint({12.0f, 10.0f}, {10.0f, 10.0f},
        -1.57079632679489661923f);
    assert(Near(rotated.x, 10.0f) && Near(rotated.y, 8.0f));
    const TextPoint unchanged = RotateTextPoint({12.0f, 10.0f}, {10.0f, 10.0f}, 0.0f);
    assert(Near(unchanged.x, 12.0f) && Near(unchanged.y, 10.0f));

    TextPixelSize pixels;
    assert(TryComputeTextTextureSize({100.2f, 20.1f}, 2, pixels));
    assert(pixels.width == 105 && pixels.height == 25);
    assert(!TryComputeTextTextureSize({0.0f, 10.0f}, 2, pixels));
    assert(!TryComputeTextTextureSize({5000.0f, 10.0f}, 2, pixels));
    assert(!TryComputeTextTextureSize({4090.0f, 2040.0f}, 2, pixels));

    int firstDevice = 0;
    int secondDevice = 0;
    assert(!TextDeviceChanged(nullptr, &firstDevice));
    assert(!TextDeviceChanged(&firstDevice, &firstDevice));
    assert(TextDeviceChanged(&firstDevice, &secondDevice));

    const TextTextureCacheKey keyA{L"10", L"Font|400|0|5", 12.0f, 96, 1};
    const TextTextureCacheKey keyA2 = keyA;
    const TextTextureCacheKey keyColorIndependent = keyA;
    const TextTextureCacheKey keyB{L"20", L"Font|400|0|5", 12.0f, 96, 1};
    const TextTextureCacheKey keyOtherDevice{L"10", L"Font|400|0|5", 12.0f, 96, 2};
    assert(keyA == keyA2 && keyA == keyColorIndependent);
    assert(!(keyA == keyB) && !(keyA == keyOtherDevice));

    TextTextureCachePolicy cache(2, 100);
    assert(cache.Record(keyA, 40).empty());
    assert(cache.Record(keyB, 40).empty());
    cache.Touch(keyA);
    const auto evicted = cache.Record(keyOtherDevice, 40);
    assert(evicted.size() == 1 && evicted.front() == keyB);
    assert(cache.Contains(keyA) && cache.Contains(keyOtherDevice));
    assert(!cache.Contains(keyB));
    const TextTextureCacheKey large{L"large", L"Font", 12.0f, 96, 2};
    const auto byteEvictions = cache.Record(large, 120);
    assert(!byteEvictions.empty());
    assert(cache.Size() == 0 && cache.Bytes() == 0);
    return 0;
}
