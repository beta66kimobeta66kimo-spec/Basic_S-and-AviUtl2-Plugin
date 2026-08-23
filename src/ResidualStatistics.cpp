#include "ResidualStatistics.h"

#include <algorithm>
#include <cmath>

ResidualSpreadResult CalculateResidualSpread(size_t finiteCount,
    double sse) noexcept
{
    ResidualSpreadResult result;
    result.finiteCount = finiteCount;
    result.sse = sse;
    if (finiteCount <= 2 || !std::isfinite(sse)) return result;
    if (sse < 0.0)
    {
        if (sse < -kRegressionResidualEpsilon) return result;
        sse = 0.0;
        result.sse = 0.0;
    }

    result.degreesOfFreedom = finiteCount - 2;
    result.residualStandardError = std::sqrt(
        sse / static_cast<double>(result.degreesOfFreedom));
    result.valid = std::isfinite(result.residualStandardError);
    return result;
}

ResidualSpreadResult CalculateResidualSpread(
    const LinearRegressionResult& regression) noexcept
{
    if (!regression.valid ||
        regression.observations.size() != regression.finiteCount)
        return {};
    return CalculateResidualSpread(regression.finiteCount, regression.sse);
}

RegressionOutlierClassification ClassifyRegressionOutliers(
    const LinearRegressionResult& regression,
    const ResidualSpreadResult& spread,
    double multiplier)
{
    RegressionOutlierClassification result;
    result.multiplier = multiplier;
    if (!regression.valid || !spread.valid ||
        spread.finiteCount != regression.finiteCount ||
        regression.observations.size() != regression.finiteCount ||
        !std::isfinite(multiplier) || multiplier < 0.0)
        return result;

    result.threshold = multiplier * spread.residualStandardError;
    if (!std::isfinite(result.threshold)) return result;
    result.observations.reserve(regression.observations.size());
    for (const RegressionObservationResult& observation :
        regression.observations)
    {
        const double absoluteResidual = std::abs(observation.residual);
        if (!std::isfinite(absoluteResidual)) return {};
        const double tolerance = kRegressionResidualEpsilon * (std::max)(
            1.0, (std::max)(absoluteResidual, result.threshold));
        result.observations.push_back({observation.sourceIndex,
            observation.x, observation.y, observation.predictedY,
            observation.residual, absoluteResidual, result.threshold,
            absoluteResidual - result.threshold > tolerance});
    }
    result.valid = true;
    return result;
}
