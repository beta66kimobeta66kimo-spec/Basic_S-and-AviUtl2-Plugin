#include "RegressionResidualBand.h"

#include <cmath>

#include "Scale.h"

RegressionResidualBandGeometry BuildRegressionResidualBandGeometry(
    const LinearRegressionResult& regression,
    const ResidualSpreadResult& spread,
    double multiplier,
    double xMinimum,
    double xMaximum,
    float screenXMinimum,
    float screenXMaximum,
    const Scale& yScale,
    const PlotArea& plotArea)
{
    RegressionResidualBandGeometry result;
    result.residualSpread = spread;
    if (!regression.valid || !spread.valid || !std::isfinite(multiplier) ||
        multiplier < 0.0 || !std::isfinite(xMinimum) ||
        !std::isfinite(xMaximum) || !(xMaximum > xMinimum) ||
        !std::isfinite(screenXMinimum) || !std::isfinite(screenXMaximum) ||
        !(screenXMaximum > screenXMinimum) || !(plotArea.width > 0.0f) ||
        !(plotArea.height > 0.0f))
        return result;

    result.threshold = multiplier * spread.residualStandardError;
    if (!std::isfinite(result.threshold)) return {};

    LinearRegressionResult upper(true, regression.slope,
        regression.intercept + result.threshold, regression.correlation);
    LinearRegressionResult lower(true, regression.slope,
        regression.intercept - result.threshold, regression.correlation);
    result.upperBoundary = BuildRegressionLineGeometry(upper, xMinimum,
        xMaximum, screenXMinimum, screenXMaximum, yScale, plotArea);
    result.lowerBoundary = BuildRegressionLineGeometry(lower, xMinimum,
        xMaximum, screenXMinimum, screenXMaximum, yScale, plotArea);

    const double upperLeftY = upper.intercept + upper.slope * xMinimum;
    const double upperRightY = upper.intercept + upper.slope * xMaximum;
    const double lowerLeftY = lower.intercept + lower.slope * xMinimum;
    const double lowerRightY = lower.intercept + lower.slope * xMaximum;
    if (!std::isfinite(upperLeftY) || !std::isfinite(upperRightY) ||
        !std::isfinite(lowerLeftY) || !std::isfinite(lowerRightY))
        return {};

    const std::vector<AreaPoint> upperPoints = {
        {screenXMinimum, yScale.ValueToY(static_cast<float>(upperLeftY))},
        {screenXMaximum, yScale.ValueToY(static_cast<float>(upperRightY))}
    };
    const std::vector<AreaPoint> lowerPoints = {
        {screenXMinimum, yScale.ValueToY(static_cast<float>(lowerLeftY))},
        {screenXMaximum, yScale.ValueToY(static_cast<float>(lowerRightY))}
    };
    result.fillPolygon = ClipAreaPolygonToRect(
        BuildBandPolygon(upperPoints, lowerPoints), plotArea.x, plotArea.y,
        plotArea.x + plotArea.width, plotArea.y + plotArea.height);

    // A zero-RSE band intentionally collapses to the regression line.  The
    // fill polygon is empty, while coincident boundary geometry remains valid.
    result.valid = result.upperBoundary.valid || result.lowerBoundary.valid ||
        !result.fillPolygon.empty();
    return result;
}

std::vector<bool> BuildRegressionOutlierFlags(
    const RegressionOutlierClassification& classification,
    size_t displayPointCount)
{
    std::vector<bool> result(displayPointCount, false);
    if (!classification.valid) return result;
    for (const RegressionOutlierResult& observation :
        classification.observations)
    {
        if (observation.sourceIndex >= displayPointCount) return {};
        result[observation.sourceIndex] = observation.isOutlier;
    }
    return result;
}

Color ResolveRegressionOutlierPointColor(const Color& existingColor,
    bool highlightEnabled, bool isOutlier, const Color& outlierColor) noexcept
{
    if (!highlightEnabled || !isOutlier) return existingColor;
    Color result = outlierColor;
    result.a *= existingColor.a;
    return result;
}
