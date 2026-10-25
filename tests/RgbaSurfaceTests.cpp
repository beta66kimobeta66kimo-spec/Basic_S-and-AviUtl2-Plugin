#include "Rendering/RgbaSurface.h"

#include <algorithm>
#include <cstdlib>
#include <array>
#include <iostream>

namespace {

void Expect(bool condition, const char* message) {
    if (!condition) {
        std::cerr << message << '\n';
        std::exit(1);
    }
}

bool Near(std::uint8_t actual, int expected, int tolerance = 1) {
    return actual >= expected - tolerance && actual <= expected + tolerance;
}

} // namespace

int main() {
    using Rendering::IntRect;
    using Rendering::Rgba8;
    using Rendering::RgbaSurface;

    RgbaSurface invalid;
    Expect(!invalid.Resize(-1, 2), "negative dimensions must fail");
    Expect(invalid.Width() == 0 && invalid.Height() == 0,
           "failed resize must preserve the prior surface");

    RgbaSurface transparent;
    Expect(transparent.Resize(4, 3), "valid RGBA surface creation failed");
    transparent.Clear({17, 23, 31, 0});
    Expect(transparent.Pixel(1, 1) == Rgba8{}, "transparent clear must preserve zero alpha");

    transparent.BlendPixel(1, 1, {255, 0, 0, 128});
    transparent.BlendPixel(1, 1, {0, 0, 255, 128});
    const auto overlap = transparent.Pixel(1, 1);
    Expect(Near(overlap.alpha, 192), "source-over alpha is incorrect");
    Expect(Near(overlap.red, 85) && Near(overlap.blue, 170),
           "source-over color ordering is incorrect");

    RgbaSurface child;
    Expect(child.Resize(2, 2), "child surface creation failed");
    child.Clear({0, 255, 0, 128});

    RgbaSurface parent;
    Expect(parent.Resize(4, 4), "parent surface creation failed");
    parent.Clear({0, 0, 0, 0});
    Expect(parent.Composite(child, 1, 1, 0.5, IntRect{2, 1, 4, 3}),
           "translated/clipped composition failed");
    Expect(parent.Pixel(1, 1).alpha == 0, "clip intersection leaked to the left");
    const auto placed = parent.Pixel(2, 1);
    Expect(Near(placed.alpha, 64) && Near(placed.green, 255),
           "layer opacity or viewport translation is incorrect");
    Expect(parent.Pixel(3, 1).alpha == 0, "source bounds leaked beyond translated viewport");

    RgbaSurface nested;
    Expect(nested.Resize(4, 4), "nested surface creation failed");
    nested.Clear({0, 0, 0, 0});
    Expect(nested.Composite(parent, 0, 0, 0.5), "nested composition failed");
    Expect(Near(nested.Pixel(2, 1).alpha, 32), "nested opacity is incorrect");

    const auto flattened = nested.FlattenRgb({255, 255, 255, 0});
    Expect(flattened.size() == 16, "opaque compatibility conversion changed dimensions");
    Expect(flattened.front() == 0x00FFFFFFu, "transparent pixel did not flatten to background");
    Expect(nested.ByteSize() == 4u * 4u * 4u, "RGBA byte accounting is incorrect");
    std::vector<std::uint32_t> reusable(16);
    const auto* reusableStorage = reusable.data();
    Expect(nested.FlattenRgbInto({255, 255, 255, 0}, reusable),
           "reusable opaque compatibility conversion failed");
    Expect(reusable == flattened,
           "reusable conversion differs from compatibility conversion");
    Expect(reusable.data() == reusableStorage,
           "same-sized repeated conversion changed caller storage");
    Expect(nested.FlattenRgbInto({255, 255, 255, 0}, reusable),
           "repeated reusable conversion failed");
    std::array<std::uint32_t, 15> undersized{};
    Expect(!nested.FlattenRgbInto({255, 255, 255, 0}, undersized),
           "mismatched destination must fail closed");

    RgbaSurface alphaCases;
    Expect(alphaCases.Resize(3, 1), "alpha-case surface creation failed");
    alphaCases.Clear({0, 0, 0, 0});
    alphaCases.BlendPixel(1, 0, {200, 100, 50, 128});
    alphaCases.BlendPixel(2, 0, {12, 34, 56, 255});
    std::array<std::uint32_t, 3> alphaOutput{};
    const Rgba8 nontrivialBackground{17, 31, 47, 0};
    Expect(alphaCases.FlattenRgbInto(nontrivialBackground, alphaOutput),
           "alpha-case conversion failed");
    Expect(alphaOutput[0] == 0x00111F2Fu,
           "transparent pixel did not preserve the nontrivial background");
    Expect(alphaOutput[2] == 0x000C2238u,
           "opaque fast path changed channel ordering");
    Expect(alphaOutput[1] == 0x006C4130u,
           "partial-alpha conversion changed exact source-over rounding");
    Expect(alphaCases.FlattenRgb(nontrivialBackground) ==
               std::vector<std::uint32_t>(alphaOutput.begin(), alphaOutput.end()),
           "allocating and reusable conversion APIs differ");
    const auto* retainedStorage = reusable.data();
    reusable.resize(alphaOutput.size());
    Expect(reusable.data() == retainedStorage,
           "downsizing reusable storage unexpectedly reallocated");
    Expect(alphaCases.FlattenRgbInto(nontrivialBackground, reusable),
           "different-dimension reusable conversion failed");
    Expect(std::equal(reusable.begin(), reusable.end(), alphaOutput.begin()),
           "different-dimension reusable conversion changed pixels");
    RgbaSurface larger;
    Expect(larger.Resize(5, 5), "larger conversion surface creation failed");
    larger.Clear({1, 2, 3, 255});
    reusable.resize(25);
    Expect(larger.FlattenRgbInto({9, 8, 7, 0}, reusable),
           "resized reusable conversion failed");
    Expect(std::all_of(reusable.begin(), reusable.end(),
               [](std::uint32_t pixel) { return pixel == 0x00010203u; }),
           "resized reusable conversion changed opaque pixels");
    std::span<std::uint32_t> emptyOutput;
    Expect(invalid.FlattenRgbInto({1, 2, 3, 0}, emptyOutput),
           "empty surface conversion must be a valid empty operation");
    const std::uint32_t legacy[] = {0x00112233u, 0x00AABBCCu};
    RgbaSurface imported;
    Expect(imported.ImportOpaqueRgb(legacy, 2, 1),
           "legacy opaque import failed");
    Expect(imported.FlattenRgb({0, 0, 0, 255}) ==
               std::vector<std::uint32_t>(std::begin(legacy), std::end(legacy)),
           "legacy opaque compatibility changed pixel format");

    RgbaSurface primitives;
    Expect(primitives.Resize(8, 8), "primitive surface creation failed");
    primitives.Clear({0, 0, 0, 0});
    const std::pair<double, double> triangle[]{{1, 1}, {6, 1}, {1, 6}};
    primitives.FillPolygon(triangle, {255, 0, 0, 255});
    Expect(primitives.Pixel(2, 2).red == 255,
           "deterministic polygon fill missed its interior");
    Expect(primitives.Pixel(7, 7).alpha == 0,
           "polygon fill escaped its geometry");
    const std::pair<double, double> line[]{{0, 7}, {7, 0}};
    primitives.StrokePath(line, {0, 0, 255, 255});
    Expect(primitives.Pixel(3, 4).blue == 255,
           "deterministic path rasterization failed");

    std::cout << "RgbaSurfaceTests passed\n";
    return 0;
}
