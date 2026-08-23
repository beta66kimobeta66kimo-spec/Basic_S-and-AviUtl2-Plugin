#include "ResidualGeometry.h"

#include <cmath>

std::vector<ResidualSegment> BuildResidualSegments(
    const std::vector<float>& yValues,
    const LinearRegressionResult& regression)
{
    std::vector<double> ordinalX;
    ordinalX.reserve(yValues.size());
    for (size_t index = 0; index < yValues.size(); ++index)
        ordinalX.push_back(static_cast<double>(index));
    return BuildResidualSegments(ordinalX, yValues, regression);
}

std::vector<ResidualSegment> BuildResidualSegments(
    const std::vector<double>& xValues,
    const std::vector<float>& yValues,
    const LinearRegressionResult& regression)
{
    std::vector<ResidualSegment> result;
    if (xValues.size() != yValues.size() || yValues.size() < 2 || !regression.valid || !std::isfinite(regression.slope) ||
        !std::isfinite(regression.intercept))
    {
        return result;
    }

    result.reserve(yValues.size());
    for (size_t index = 0; index < yValues.size(); ++index)
    {
        const double observedY = static_cast<double>(yValues[index]);
        const double x = static_cast<double>(xValues[index]);
        if (!std::isfinite(x)) continue;
        const double fittedY = regression.intercept + regression.slope * x;
        if (!std::isfinite(observedY) || !std::isfinite(fittedY)) continue;

        const double residual = observedY - fittedY;
        if (!std::isfinite(residual) || std::abs(residual) <= kResidualZeroEpsilon) continue;
        result.push_back({x, observedY, fittedY, residual, index,
            residual > 0.0 ? ResidualSign::Positive : ResidualSign::Negative});
    }
    return result;
}
