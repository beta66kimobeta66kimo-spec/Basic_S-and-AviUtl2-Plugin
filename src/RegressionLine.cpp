#include "RegressionLine.h"

#include <cmath>
#include <algorithm>

#include "ChartRenderer.h"
#include "LineRenderer.h"
#include "LineStyle.h"
#include "PlotArea.h"
#include "RegressionGeometry.h"
#include "Scale.h"

namespace
{
    LineStyle ToLineStyle(ReferenceLineStyle style)
    {
        return style == ReferenceLineStyle::Dashed ? LineStyle::Dashed :
            style == ReferenceLineStyle::Dotted ? LineStyle::Dotted : LineStyle::Solid;
    }
}

void DrawScatterRegressionLine(ChartRenderer& renderer, const PlotArea& plotArea,
    const Scale& scale, const std::vector<double>& ordinalX,
    float firstPointX, float lastPointX,
    const LinearRegressionResult& regression, const RegressionLineStyle& style)
{
    if (!style.enabled || !regression.valid || ordinalX.size() < 2 ||
        !std::isfinite(regression.slope) || !std::isfinite(regression.intercept) ||
        !std::isfinite(firstPointX) || !std::isfinite(lastPointX)) return;
    const auto [minimumIt, maximumIt] = std::minmax_element(ordinalX.begin(), ordinalX.end());
    const double xMinimum = *minimumIt, xMaximum = *maximumIt;
    if (!(xMaximum > xMinimum)) return;
    const RegressionLineGeometry geometry = BuildRegressionLineGeometry(
        regression, xMinimum, xMaximum, firstPointX, lastPointX,
        scale, plotArea);
    if (!geometry.valid) return;
    DrawLineByStyle(renderer, ToLineStyle(style.style), geometry.x0,
        geometry.y0, geometry.x1, geometry.y1, style.width, style.color);
}
