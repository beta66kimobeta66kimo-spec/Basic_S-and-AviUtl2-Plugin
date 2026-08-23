#include "DistributionFit.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace
{
constexpr double kSilvermanFactor = 0.9;
constexpr double kIqrNormalScale = 1.34;

DistributionObservationSet BuildObservations(std::span<const double> values)
{
    DistributionObservationSet result;
    result.sourceCount = values.size();
    result.values.reserve(values.size());
    for (const double value : values)
        if (std::isfinite(value)) result.values.push_back(value);
    return result;
}

double QuantileFromSorted(std::span<const double> sorted, double probability)
{
    const double position = static_cast<double>(sorted.size() - 1) * probability;
    const std::size_t lower = static_cast<std::size_t>(std::floor(position));
    const std::size_t upper = static_cast<std::size_t>(std::ceil(position));
    const double fraction = position - static_cast<double>(lower);
    return sorted[lower] + (sorted[upper] - sorted[lower]) * fraction;
}
}

DistributionObservationSet BuildDistributionObservationSet(
    std::span<const float> values)
{
    std::vector<double> converted;
    converted.reserve(values.size());
    for (const float value : values) converted.push_back(static_cast<double>(value));
    return BuildObservations(converted);
}

DistributionObservationSet BuildDistributionObservationSet(
    std::span<const double> values)
{
    return BuildObservations(values);
}

std::optional<double> CalculateLinearQuantile(
    std::span<const double> values, double probability)
{
    if (values.empty() || !std::isfinite(probability) ||
        probability < 0.0 || probability > 1.0)
        return std::nullopt;
    std::vector<double> finite;
    finite.reserve(values.size());
    for (const double value : values)
        if (std::isfinite(value)) finite.push_back(value);
    if (finite.empty()) return std::nullopt;
    std::sort(finite.begin(), finite.end());
    return QuantileFromSorted(finite, probability);
}

KernelDensityEstimateResult BuildKernelDensityEstimate(
    const DistributionObservationSet& input,
    KernelDensityBandwidthMode bandwidthMode, double explicitBandwidth)
{
    KernelDensityEstimateResult result;
    result.bandwidthMode = bandwidthMode;
    result.observations.reserve(input.values.size());
    for (const double value : input.values)
        if (std::isfinite(value)) result.observations.push_back(value);
    result.finiteCount = result.observations.size();
    if (result.finiteCount < kKernelDensityMinimumObservationCount) return result;

    std::sort(result.observations.begin(), result.observations.end());
    result.dataMinimum = result.observations.front();
    result.dataMaximum = result.observations.back();

    double mean = 0.0;
    double sumSquaredDeviations = 0.0;
    std::size_t count = 0;
    for (const double value : result.observations)
    {
        ++count;
        const double delta = value - mean;
        mean += delta / static_cast<double>(count);
        sumSquaredDeviations += delta * (value - mean);
    }
    result.mean = mean;
    result.sampleStandardDeviation =
        std::sqrt(sumSquaredDeviations / static_cast<double>(count - 1));
    result.firstQuartile = QuantileFromSorted(result.observations, 0.25);
    result.thirdQuartile = QuantileFromSorted(result.observations, 0.75);
    result.interquartileRange = result.thirdQuartile - result.firstQuartile;

    if (bandwidthMode == KernelDensityBandwidthMode::Explicit)
    {
        if (!std::isfinite(explicitBandwidth) || explicitBandwidth <= 0.0)
            return result;
        result.bandwidth = explicitBandwidth;
    }
    else if (bandwidthMode == KernelDensityBandwidthMode::AutomaticSilverman)
    {
        const bool validSd = std::isfinite(result.sampleStandardDeviation) &&
            result.sampleStandardDeviation > 0.0;
        const double robustSpread = result.interquartileRange / kIqrNormalScale;
        const bool validIqr = std::isfinite(robustSpread) && robustSpread > 0.0;
        double scale = 0.0;
        if (validSd && validIqr)
        {
            scale = (std::min)(result.sampleStandardDeviation, robustSpread);
            result.automaticBandwidthBasis = scale == robustSpread
                ? AutomaticBandwidthBasis::InterquartileRange
                : AutomaticBandwidthBasis::SampleStandardDeviation;
        }
        else if (validSd)
        {
            scale = result.sampleStandardDeviation;
            result.automaticBandwidthBasis =
                AutomaticBandwidthBasis::SampleStandardDeviation;
        }
        else
        {
            return result;
        }
        result.bandwidth = kSilvermanFactor * scale *
            std::pow(static_cast<double>(result.finiteCount), -0.2);
    }
    else
    {
        return result;
    }

    if (!std::isfinite(result.bandwidth) || result.bandwidth <= 0.0)
        return result;
    result.inverseBandwidth = 1.0 / result.bandwidth;
    result.normalization = result.inverseBandwidth /
        (static_cast<double>(result.finiteCount) *
            std::sqrt(2.0 * std::numbers::pi_v<double>));
    result.valid = std::isfinite(result.inverseBandwidth) &&
        std::isfinite(result.normalization) && result.normalization > 0.0;
    if (!result.valid)
    {
        result.inverseBandwidth = 0.0;
        result.normalization = 0.0;
    }
    return result;
}

KernelDensityEstimateResult BuildKernelDensityEstimate(
    std::span<const float> values, KernelDensityBandwidthMode bandwidthMode,
    double explicitBandwidth)
{
    return BuildKernelDensityEstimate(BuildDistributionObservationSet(values),
        bandwidthMode, explicitBandwidth);
}

std::optional<double> EvaluateKernelDensity(
    const KernelDensityEstimateResult& estimate, double x)
{
    if (!estimate.valid || !std::isfinite(x) ||
        estimate.finiteCount != estimate.observations.size() ||
        estimate.finiteCount < kKernelDensityMinimumObservationCount ||
        !std::isfinite(estimate.bandwidth) || estimate.bandwidth <= 0.0 ||
        !std::isfinite(estimate.normalization) || estimate.normalization <= 0.0)
        return std::nullopt;
    double kernelSum = 0.0;
    for (const double observation : estimate.observations)
    {
        const double standardized = (x - observation) * estimate.inverseBandwidth;
        kernelSum += std::exp(-0.5 * standardized * standardized);
    }
    const double density = estimate.normalization * kernelSum;
    if (!std::isfinite(density) || density < 0.0) return std::nullopt;
    return density;
}

KernelDensityDomain BuildKernelDensityDomain(
    const KernelDensityEstimateResult& estimate, double tailBandwidths)
{
    KernelDensityDomain result;
    if (!estimate.valid || !std::isfinite(tailBandwidths) ||
        tailBandwidths <= 0.0)
        return result;
    result.minimum = estimate.dataMinimum - tailBandwidths * estimate.bandwidth;
    result.maximum = estimate.dataMaximum + tailBandwidths * estimate.bandwidth;
    result.valid = std::isfinite(result.minimum) &&
        std::isfinite(result.maximum) && result.maximum > result.minimum;
    if (!result.valid) result = {};
    return result;
}

KernelDensityCurve SampleKernelDensity(
    const KernelDensityEstimateResult& estimate, std::size_t segmentCount,
    double tailBandwidths)
{
    KernelDensityCurve result;
    result.domain = BuildKernelDensityDomain(estimate, tailBandwidths);
    if (!result.domain.valid || segmentCount < 2) return result;
    result.samples.reserve(segmentCount + 1);
    const double span = result.domain.maximum - result.domain.minimum;
    for (std::size_t index = 0; index <= segmentCount; ++index)
    {
        const double x = result.domain.minimum + span *
            static_cast<double>(index) / static_cast<double>(segmentCount);
        const auto density = EvaluateKernelDensity(estimate, x);
        if (!density)
        {
            result.samples.clear();
            return result;
        }
        result.samples.push_back({x, *density});
        result.peakDensity = (std::max)(result.peakDensity, *density);
    }
    result.valid = result.peakDensity > 0.0;
    return result;
}
