#include "StandardDeviationBand.h"

#include <algorithm>
#include <cmath>

StandardDeviationBandGeometry BuildStandardDeviationBandGeometry(
    const StatisticalInterval& interval,
    float firstX,
    float lastX,
    const Scale& scale,
    const PlotArea& plotArea)
{
    StandardDeviationBandGeometry geometry;
    const float plotRight = plotArea.x + plotArea.width;
    const float plotBottom = plotArea.y + plotArea.height;
    if (!interval.valid || !std::isfinite(interval.lower) || !std::isfinite(interval.upper) ||
        interval.upper < interval.lower || !std::isfinite(firstX) || !std::isfinite(lastX) ||
        lastX <= firstX || !std::isfinite(plotArea.x) || !std::isfinite(plotArea.y) ||
        !std::isfinite(plotArea.width) || !std::isfinite(plotArea.height) ||
        plotArea.width <= 0.0f || plotArea.height <= 0.0f)
    {
        return geometry;
    }

    geometry.left = (std::max)(firstX, plotArea.x);
    geometry.right = (std::min)(lastX, plotRight);
    if (geometry.right <= geometry.left) return geometry;

    geometry.upperY = scale.ValueToY(static_cast<float>(interval.upper));
    geometry.lowerY = scale.ValueToY(static_cast<float>(interval.lower));
    if (!std::isfinite(geometry.upperY) || !std::isfinite(geometry.lowerY)) return geometry;

    geometry.valid = true;
    geometry.upperBoundaryVisible = geometry.upperY >= plotArea.y && geometry.upperY <= plotBottom;
    geometry.lowerBoundaryVisible = geometry.lowerY >= plotArea.y && geometry.lowerY <= plotBottom;

    // The screen Y axis is inverted, so the statistical upper bound has the
    // smaller screen coordinate.  Clipping owns all out-of-range behavior.
    const std::vector<AreaPoint> polygon = {
        { firstX, geometry.upperY },
        { lastX, geometry.upperY },
        { lastX, geometry.lowerY },
        { firstX, geometry.lowerY }
    };
    geometry.fillPolygon = ClipAreaPolygonToRect(polygon,
        plotArea.x, plotArea.y, plotRight, plotBottom);
    return geometry;
}
