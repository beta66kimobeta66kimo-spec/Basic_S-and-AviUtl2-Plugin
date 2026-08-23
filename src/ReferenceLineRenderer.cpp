#include "ReferenceLineRenderer.h"

#include <cmath>

#include "ChartRenderer.h"
#include "LineRenderer.h"
#include "LineStyle.h"
#include "Animation/AnimationCapabilities.h"

namespace
{
    LineStyle ToLineStyle(ReferenceLineStyle style)
    {
        switch (style)
        {
        case ReferenceLineStyle::Dashed: return LineStyle::Dashed;
        case ReferenceLineStyle::Dotted: return LineStyle::Dotted;
        case ReferenceLineStyle::Solid:
        default: return LineStyle::Solid;
        }
    }
}

void DrawMeanReferenceLine(ChartRenderer& renderer, const PlotArea& plotArea,
    const Scale& scale, const std::vector<float>& values, const ReferenceLine& line)
{
    if (!line.enabled || line.source != ReferenceLineSource::Mean || values.empty() || !IsValidReferenceLine(line)) return;

    if (!std::isfinite(line.value)) return;
    const float y = scale.ValueToY(line.value);
    if (!std::isfinite(y)) return;

    Color color = line.color;
    color.a *= Animation::CalculateSemanticLayerProgress(
        renderer.GetRenderState(), Animation::SemanticLayer::Annotation);
    if (color.a <= 0.0f) return;
    DrawLineByStyle(renderer, ToLineStyle(line.style), plotArea.x, y,
        plotArea.x + plotArea.width, y, line.width, color);
}
