#include "RegressionGeometry.h"

#include <cmath>

#include "LineClipping.h"
#include "Scale.h"

RegressionLineGeometry BuildRegressionLineGeometry(
    const LinearRegressionResult& regression,
    double xMinimum,
    double xMaximum,
    float screenXMinimum,
    float screenXMaximum,
    const Scale& yScale,
    const PlotArea& plotArea) noexcept
{
    RegressionLineGeometry geometry;
    if (!regression.valid || !std::isfinite(regression.slope) ||
        !std::isfinite(regression.intercept) || !std::isfinite(xMinimum) ||
        !std::isfinite(xMaximum) || !(xMaximum > xMinimum) ||
        !std::isfinite(screenXMinimum) || !std::isfinite(screenXMaximum) ||
        !(screenXMaximum > screenXMinimum) || !std::isfinite(plotArea.x) ||
        !std::isfinite(plotArea.y) || !std::isfinite(plotArea.width) ||
        !std::isfinite(plotArea.height) || !(plotArea.width > 0.0f) ||
        !(plotArea.height > 0.0f))
        return geometry;

    geometry.logicalX0 = xMinimum;
    geometry.logicalX1 = xMaximum;
    geometry.logicalY0 = regression.intercept + regression.slope * xMinimum;
    geometry.logicalY1 = regression.intercept + regression.slope * xMaximum;
    if (!std::isfinite(geometry.logicalY0) ||
        !std::isfinite(geometry.logicalY1))
        return {};

    geometry.x0 = screenXMinimum;
    geometry.x1 = screenXMaximum;
    geometry.y0 = yScale.ValueToY(static_cast<float>(geometry.logicalY0));
    geometry.y1 = yScale.ValueToY(static_cast<float>(geometry.logicalY1));
    if (!std::isfinite(geometry.y0) || !std::isfinite(geometry.y1) ||
        !ClipLineSegmentToPlotArea(plotArea, geometry.x0, geometry.y0,
            geometry.x1, geometry.y1))
        return {};

    geometry.valid = true;
    return geometry;
}
