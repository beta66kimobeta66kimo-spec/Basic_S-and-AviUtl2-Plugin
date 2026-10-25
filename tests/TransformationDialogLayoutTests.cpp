#include "Standalone/TransformationDialogLayout.h"

#include <array>
#include <cassert>

using namespace Standalone;

namespace
{
bool Contains(TransformationDialogRect outer, TransformationDialogRect inner)
{
    return inner.IsPositive() && inner.x >= outer.x && inner.y >= outer.y &&
        inner.Right() <= outer.Right() && inner.Bottom() <= outer.Bottom();
}

void VerifyPixels(int width, int height, int dpi)
{
    const auto layout = ComputeTransformationDialogLayout(width, height, dpi);
    const TransformationDialogRect client{0, 0, width, height};
    assert(Contains(client, layout.pipelineRegion));
    assert(Contains(client, layout.stepRegion));
    assert(Contains(client, layout.previewRegion));
    assert(Contains(client, layout.footerRegion));
    assert(!Overlaps(layout.pipelineRegion, layout.stepRegion));
    assert(!Overlaps(layout.pipelineRegion, layout.previewRegion));
    assert(!Overlaps(layout.stepRegion, layout.previewRegion));
    assert(!Overlaps(layout.previewRegion, layout.footerRegion));
    assert(Contains(layout.pipelineRegion, layout.sourceLabel));
    assert(Contains(layout.pipelineRegion, layout.sourceControl));
    assert(Contains(layout.pipelineRegion, layout.outputLabel));
    assert(Contains(layout.pipelineRegion, layout.outputControl));
    assert(Contains(layout.pipelineRegion, layout.steps));
    for (const auto& action : layout.stepActions)
    {
        assert(Contains(layout.pipelineRegion, action));
        assert(!Overlaps(layout.steps, action));
    }
    for (std::size_t i = 0; i < layout.editorControls.size(); ++i)
    {
        assert(Contains(layout.stepRegion, layout.editorLabels[i]));
        assert(Contains(layout.stepRegion, layout.editorControls[i]));
        assert(!Overlaps(layout.editorLabels[i], layout.editorControls[i]));
    }
    assert(Contains(layout.stepRegion, layout.addStep));
    assert(Contains(layout.stepRegion, layout.updateStep));
    assert(!Overlaps(layout.addStep, layout.updateStep));
    assert(!Overlaps(layout.addStep, layout.editorControls.back()));
    assert(Contains(layout.previewRegion, layout.beforeTable));
    assert(Contains(layout.previewRegion, layout.afterTable));
    assert(!Overlaps(layout.beforeTable, layout.afterTable));
    assert(Contains(layout.footerRegion, layout.apply));
    assert(Contains(layout.footerRegion, layout.cancel));
    assert(!Overlaps(layout.apply, layout.cancel));
}

void Verify(int logicalWidth, int logicalHeight, int dpi)
{
    VerifyPixels(ScaleTransformationDialogPixel(logicalWidth, dpi),
        ScaleTransformationDialogPixel(logicalHeight, dpi), dpi);
}
}

int main()
{
    for (int dpi : {96, 120, 144, 192})
    {
        Verify(680, 560, dpi);
        Verify(1080, 680, dpi);
        Verify(1600, 900, dpi);
    }
    // Representative 1920x1080 work-area-constrained 200% DPI client.
    VerifyPixels(1850, 970, 192);
}
