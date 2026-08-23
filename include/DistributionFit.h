#pragma once

#include <cstddef>
#include <optional>
#include <span>
#include <vector>

enum class DistributionFitMode
{
    Normal = 0,
    KernelDensityEstimate = 1
};

enum class KernelDensityBandwidthMode
{
    AutomaticSilverman = 0,
    Explicit = 1
};

enum class AutomaticBandwidthBasis
{
    None = 0,
    InterquartileRange = 1,
    SampleStandardDeviation = 2
};

inline constexpr std::size_t kKernelDensityMinimumObservationCount = 2;
inline constexpr std::size_t kKernelDensityDefaultSegments = 256;
inline constexpr double kKernelDensityTailBandwidths = 4.0;

struct DistributionObservationSet
{
    std::vector<double> values;
    std::size_t sourceCount = 0;
};

struct KernelDensityEstimateResult
{
    bool valid = false;
    std::size_t finiteCount = 0;
    double bandwidth = 0.0;
    KernelDensityBandwidthMode bandwidthMode =
        KernelDensityBandwidthMode::AutomaticSilverman;
    AutomaticBandwidthBasis automaticBandwidthBasis =
        AutomaticBandwidthBasis::None;
    double dataMinimum = 0.0;
    double dataMaximum = 0.0;
    double mean = 0.0;
    double sampleStandardDeviation = 0.0;
    double firstQuartile = 0.0;
    double thirdQuartile = 0.0;
    double interquartileRange = 0.0;
    double inverseBandwidth = 0.0;
    double normalization = 0.0;
    std::vector<double> observations;
};

struct KernelDensityDomain
{
    bool valid = false;
    double minimum = 0.0;
    double maximum = 0.0;
};

struct KernelDensitySample
{
    double x = 0.0;
    double density = 0.0;
};

struct KernelDensityCurve
{
    bool valid = false;
    KernelDensityDomain domain;
    double peakDensity = 0.0;
    std::vector<KernelDensitySample> samples;
};

[[nodiscard]] DistributionObservationSet BuildDistributionObservationSet(
    std::span<const float> values);
[[nodiscard]] DistributionObservationSet BuildDistributionObservationSet(
    std::span<const double> values);

// Hyndman/Fan type 7: sort finite observations, position=(n-1)*q, then
// linearly interpolate between the adjacent ordered observations.
[[nodiscard]] std::optional<double> CalculateLinearQuantile(
    std::span<const double> values, double probability);

[[nodiscard]] KernelDensityEstimateResult BuildKernelDensityEstimate(
    const DistributionObservationSet& observations,
    KernelDensityBandwidthMode bandwidthMode =
        KernelDensityBandwidthMode::AutomaticSilverman,
    double explicitBandwidth = 0.0);
[[nodiscard]] KernelDensityEstimateResult BuildKernelDensityEstimate(
    std::span<const float> values,
    KernelDensityBandwidthMode bandwidthMode =
        KernelDensityBandwidthMode::AutomaticSilverman,
    double explicitBandwidth = 0.0);

[[nodiscard]] std::optional<double> EvaluateKernelDensity(
    const KernelDensityEstimateResult& estimate, double x);
[[nodiscard]] KernelDensityDomain BuildKernelDensityDomain(
    const KernelDensityEstimateResult& estimate,
    double tailBandwidths = kKernelDensityTailBandwidths);
[[nodiscard]] KernelDensityCurve SampleKernelDensity(
    const KernelDensityEstimateResult& estimate,
    std::size_t segmentCount = kKernelDensityDefaultSegments,
    double tailBandwidths = kKernelDensityTailBandwidths);
