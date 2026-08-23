#pragma once

#include "Statistics.h"

#include <cstddef>
#include <optional>
#include <vector>

inline constexpr double kNormalDistributionSigmaEpsilon = 1.0e-12;
inline constexpr double kNormalDistributionDefaultExtent = 4.0;
inline constexpr std::size_t kNormalDistributionDefaultSegments = 192;

struct NormalDistributionParameters
{
    bool valid = false;
    bool degenerate = false;
    std::size_t finiteCount = 0;
    double mean = 0.0;
    double standardDeviation = 0.0;
    StandardDeviationMode mode = StandardDeviationMode::Sample;
};

struct NormalDistributionDomain
{
    bool valid = false;
    double minimum = 0.0;
    double maximum = 0.0;
};

struct NormalDistributionSample
{
    double x = 0.0;
    double density = 0.0;
};

struct NormalDistributionCurve
{
    bool valid = false;
    NormalDistributionDomain domain;
    double peakDensity = 0.0;
    std::vector<NormalDistributionSample> samples;
};

struct NormalDistributionPercentageMetadata
{
    double withinOneSigma = 68.27;
    double withinTwoSigma = 95.45;
    double withinThreeSigma = 99.73;
    double meanToOneSigma = 34.135;
    double oneToTwoSigma = 13.59;
    double twoToThreeSigma = 2.14;
    double outsideThreeSigmaTail = 0.135;
};

[[nodiscard]] NormalDistributionParameters BuildNormalDistributionParameters(
    const std::vector<float>& values,
    StandardDeviationMode mode = StandardDeviationMode::Sample);
[[nodiscard]] std::optional<double> EvaluateNormalPdf(
    const NormalDistributionParameters& parameters, double x);
[[nodiscard]] NormalDistributionDomain BuildNormalDistributionDomain(
    const NormalDistributionParameters& parameters,
    double sigmaExtent = kNormalDistributionDefaultExtent);
[[nodiscard]] NormalDistributionCurve BuildNormalDistributionCurve(
    const NormalDistributionParameters& parameters,
    std::size_t segmentCount = kNormalDistributionDefaultSegments,
    double sigmaExtent = kNormalDistributionDefaultExtent);
[[nodiscard]] constexpr NormalDistributionPercentageMetadata
GetNormalDistributionPercentageMetadata() noexcept
{
    return {};
}
