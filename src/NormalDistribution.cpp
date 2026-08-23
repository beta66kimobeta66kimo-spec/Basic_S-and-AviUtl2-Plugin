#include "NormalDistribution.h"

#include <cmath>
#include <numbers>

NormalDistributionParameters BuildNormalDistributionParameters(
    const std::vector<float>& values, StandardDeviationMode mode)
{
    const StandardDeviationResult statistics =
        CalculateStandardDeviation(values, mode, 1.0);
    NormalDistributionParameters result;
    result.valid = statistics.valid;
    result.finiteCount = statistics.finiteCount;
    result.mean = statistics.mean;
    result.standardDeviation = statistics.standardDeviation;
    result.mode = statistics.mode;
    result.degenerate = result.valid &&
        result.standardDeviation <= kNormalDistributionSigmaEpsilon;
    return result;
}

std::optional<double> EvaluateNormalPdf(
    const NormalDistributionParameters& parameters, double x)
{
    if (!parameters.valid || parameters.degenerate ||
        !std::isfinite(parameters.mean) ||
        !std::isfinite(parameters.standardDeviation) ||
        !std::isfinite(x) ||
        parameters.standardDeviation <= kNormalDistributionSigmaEpsilon)
        return std::nullopt;

    const double sigma = parameters.standardDeviation;
    const double z = (x - parameters.mean) / sigma;
    const double normalization =
        sigma * std::sqrt(2.0 * std::numbers::pi_v<double>);
    const double density = std::exp(-0.5 * z * z) / normalization;
    if (!std::isfinite(density) || density < 0.0) return std::nullopt;
    return density;
}

NormalDistributionDomain BuildNormalDistributionDomain(
    const NormalDistributionParameters& parameters, double sigmaExtent)
{
    NormalDistributionDomain result;
    if (!parameters.valid || parameters.degenerate ||
        !std::isfinite(parameters.mean) ||
        !std::isfinite(parameters.standardDeviation) ||
        !std::isfinite(sigmaExtent) || sigmaExtent <= 0.0)
        return result;
    result.minimum = parameters.mean - sigmaExtent * parameters.standardDeviation;
    result.maximum = parameters.mean + sigmaExtent * parameters.standardDeviation;
    result.valid = std::isfinite(result.minimum) &&
        std::isfinite(result.maximum) && result.maximum > result.minimum;
    if (!result.valid) result = {};
    return result;
}

NormalDistributionCurve BuildNormalDistributionCurve(
    const NormalDistributionParameters& parameters,
    std::size_t segmentCount, double sigmaExtent)
{
    NormalDistributionCurve result;
    result.domain = BuildNormalDistributionDomain(parameters, sigmaExtent);
    if (!result.domain.valid || segmentCount < 2) return result;
    const auto peak = EvaluateNormalPdf(parameters, parameters.mean);
    if (!peak || !(*peak > 0.0)) return result;

    result.samples.reserve(segmentCount + 1);
    const double span = result.domain.maximum - result.domain.minimum;
    for (std::size_t index = 0; index <= segmentCount; ++index)
    {
        const double x = result.domain.minimum + span *
            static_cast<double>(index) / static_cast<double>(segmentCount);
        const auto density = EvaluateNormalPdf(parameters, x);
        if (!density)
        {
            result.samples.clear();
            return result;
        }
        result.samples.push_back({x, *density});
    }
    result.peakDensity = *peak;
    result.valid = true;
    return result;
}
