#include "Workflow/GeneratedVisualSurfaceRenderer.h"

#include <cassert>

namespace {
class ResourceAdapter final : public Workflow::IGeneratedSurfaceResourceAdapter {
public:
    bool DrawText(Rendering::RgbaSurface& target, std::wstring_view,
        Mathematics::MathRectD bounds, std::uint32_t, double opacity,
        double) override {
        target.BlendPixel(static_cast<int>(bounds.left),
            static_cast<int>(bounds.top), {255, 255, 255, 255}, opacity);
        return true;
    }
    bool DrawImage(Rendering::RgbaSurface&, std::wstring_view,
        std::span<const std::pair<double, double>, 4>, double) override {
        return true;
    }
};
}

int main() {
    Rendering::RgbaSurface surface;
    assert(surface.Resize(32, 32));
    surface.Clear({0, 0, 0, 0});

    Workflow::CrossVisualTransitionFrame transition;
    transition.valid = true;
    transition.elements.push_back({{{.1, .1}, {.9, .1}, {.5, .9}},
        0x00FF0000u, .5, true});
    const auto first = Workflow::RenderGeneratedTransitionFrame(transition,
        surface, {0, 0, 32, 32});
    assert(first.IsRendered() && first.primitivesRendered == 1);
    assert(surface.Pixel(16, 12).alpha > 0);

    Rendering::RgbaSurface repeated;
    assert(repeated.Resize(32, 32));
    repeated.Clear({0, 0, 0, 0});
    const auto second = Workflow::RenderGeneratedTransitionFrame(transition,
        repeated, {0, 0, 32, 32});
    assert(second.IsRendered());
    assert(surface.FlattenRgb({0, 0, 0, 255}) ==
        repeated.FlattenRgb({0, 0, 0, 255}));

    transition.valid = false;
    assert(!Workflow::RenderGeneratedTransitionFrame(transition, surface,
        {0, 0, 32, 32}).IsRendered());

    Mathematics::EvaluatedMathematicalGeometry mathematics;
    mathematics.valid = true;
    mathematics.bounds = {0, 0, 10, 10};
    Mathematics::EvaluatedMathematicalElement label;
    label.drawable = Mathematics::MathDrawableKind::Text;
    label.bounds = {1, 1, 9, 4};
    label.text = L"x";
    label.opacity = 1.0;
    mathematics.elements.push_back(label);
    assert(Workflow::RenderGeneratedMathematicalFrame(mathematics, surface,
        {0, 0, 32, 32}).status ==
        Workflow::GeneratedSurfaceRenderStatus::UnsupportedText);
    ResourceAdapter resources;
    assert(Workflow::RenderGeneratedMathematicalFrame(mathematics, surface,
        {0, 0, 32, 32}, 0x00FFFFFFu, 0x0000C8FFu, &resources).IsRendered());
}
