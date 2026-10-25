#include "FunctionCurveRenderer.h"

#include "ChartRenderer.h"
#include "Color.h"
#include "FunctionAnimationGeometry.h"
#include "FunctionAsymptoteGeometry.h"
#include "LineClipping.h"
#include "LineRenderer.h"

#include <cmath>
void DrawFunctionCurveGeometry(ChartRenderer& renderer, const PlotArea& plotArea,
    const CartesianNumericMapper& mapper,
    const FunctionSampling::FunctionCurveGeometry& geometry,
    const FunctionLayerStyle& style)
{
    if (!IsValidFunctionLayerStyle(style) || !mapper.IsValid()) return;
    Color color = Colors::FromInt(static_cast<int>(style.color));
    color.a = static_cast<float>(style.opacity / 100.0);
    const auto visibleGeometry = BuildAnimatedFunctionCurveGeometry(
        geometry, renderer.GetRenderState());
    for (const auto& segment : visibleGeometry.segments)
        for (std::size_t index = 1; index < segment.points.size(); ++index)
        {
            const auto mappedX0 = mapper.MapX(segment.points[index - 1].x);
            const auto mappedY0 = mapper.MapY(segment.points[index - 1].y);
            const auto mappedX1 = mapper.MapX(segment.points[index].x);
            const auto mappedY1 = mapper.MapY(segment.points[index].y);
            if (!mappedX0 || !mappedY0 || !mappedX1 || !mappedY1) continue;
            float left = static_cast<float>(*mappedX0);
            float top = static_cast<float>(*mappedY0);
            float right = static_cast<float>(*mappedX1);
            float bottom = static_cast<float>(*mappedY1);
            if (!std::isfinite(top) || !std::isfinite(bottom) ||
                !ClipLineSegmentToPlotArea(plotArea, left, top, right, bottom)) continue;
            DrawSolidLine(renderer, left, top, right, bottom,
                static_cast<float>(style.width), color);
        }
}

void DrawFunctionAsymptotes(ChartRenderer& renderer, const PlotArea& plotArea,
    const CartesianNumericMapper& mapper,
    const FunctionSampling::FunctionCurveGeometry& geometry,
    const FunctionAsymptoteStyle& style, std::wstring_view expression,
    double functionXMinimum, double functionXMaximum,
    std::wstring_view diagnosticPath)
{
    if (!ShouldDrawFunctionAsymptotes(style, geometry) || !mapper.IsValid()) return;
    Color color = Colors::FromInt(static_cast<int>(style.color));
    color.a = static_cast<float>(ComposeFunctionAsymptoteAlpha(
        style.opacity, 1.0));
    const FunctionAsymptoteViewport viewport{plotArea.x, plotArea.y,
        plotArea.x + plotArea.width, plotArea.y + plotArea.height,
        mapper.x.minimum, mapper.x.maximum,
        mapper.plot.left, mapper.plot.right,
        mapper.y.minimum, mapper.y.maximum};
    const auto renderGeometry = BuildFunctionAsymptoteRenderGeometry(
        geometry, viewport, style.dashLength, style.gapLength);
    for (const auto& item : renderGeometry.items)
        for (const auto& dash : item.dashes)
            DrawSolidLine(renderer, static_cast<float>(dash.start.x), static_cast<float>(dash.start.y),
                static_cast<float>(dash.end.x), static_cast<float>(dash.end.y),
                static_cast<float>(style.width), color);
    ReportFunctionAsymptoteRenderFailure(diagnosticPath, expression,
        functionXMinimum, functionXMaximum, viewport, renderGeometry);
}
