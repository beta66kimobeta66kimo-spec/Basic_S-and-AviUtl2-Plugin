#include "DistributionFit.h"
#include "NormalDistribution.h"

#include <algorithm>
#include <cassert>
#include <cmath>
#include <iostream>
#include <limits>
#include <vector>

namespace
{
void Require(bool condition, const char* message)
{
    if (!condition)
    {
        std::cerr << "KernelDensityEstimateTests: " << message << '\n';
        std::abort();
    }
}

bool Near(double left, double right, double tolerance = 1.0e-9)
{
    return std::abs(left - right) <= tolerance;
}

double Integrate(const KernelDensityCurve& curve)
{
    double area = 0.0;
    for (std::size_t index = 1; index < curve.samples.size(); ++index)
    {
        const auto& previous = curve.samples[index - 1];
        const auto& current = curve.samples[index];
        area += (current.x - previous.x) *
            (current.density + previous.density) * 0.5;
    }
    return area;
}
}

int main()
{
    const std::vector<double> quartileValues{0, 10, 20, 30};
    Require(Near(*CalculateLinearQuantile(quartileValues, 0.25), 7.5) &&
        Near(*CalculateLinearQuantile(quartileValues, 0.5), 15.0) &&
        Near(*CalculateLinearQuantile(quartileValues, 0.75), 22.5),
        "type-7 linear interpolation quantiles are deterministic");
    Require(!CalculateLinearQuantile(quartileValues, -0.1) &&
        !CalculateLinearQuantile({}, 0.5),
        "invalid quantile requests fail safely");

    const std::vector<float> normalish{-2, -1, -0.5f, 0, 0.5f, 1, 2};
    const auto automatic = BuildKernelDensityEstimate(normalish);
    const auto automaticAgain = BuildKernelDensityEstimate(normalish);
    Require(automatic.valid && automatic.finiteCount == normalish.size() &&
        std::isfinite(automatic.bandwidth) && automatic.bandwidth > 0.0,
        "normal-ish data produces a positive finite automatic bandwidth");
    Require(automatic.bandwidth == automaticAgain.bandwidth &&
        automatic.automaticBandwidthBasis == automaticAgain.automaticBandwidthBasis,
        "automatic bandwidth is deterministic");

    const std::vector<float> iqrDominated{0, 1, 2, 3, 4, 5, 100};
    const auto iqrBandwidth = BuildKernelDensityEstimate(iqrDominated);
    Require(iqrBandwidth.valid && iqrBandwidth.automaticBandwidthBasis ==
        AutomaticBandwidthBasis::InterquartileRange,
        "robust Silverman path uses IQR when it is the smaller spread");

    const std::vector<float> zeroIqr{0, 0, 0, 0, 10};
    const auto sdFallback = BuildKernelDensityEstimate(zeroIqr);
    Require(sdFallback.valid && sdFallback.interquartileRange == 0.0 &&
        sdFallback.automaticBandwidthBasis ==
            AutomaticBandwidthBasis::SampleStandardDeviation,
        "zero IQR deterministically falls back to sample SD");

    const auto manual = BuildKernelDensityEstimate(normalish,
        KernelDensityBandwidthMode::Explicit, 0.5);
    Require(manual.valid && manual.bandwidth == 0.5 &&
        manual.bandwidthMode == KernelDensityBandwidthMode::Explicit,
        "positive finite manual bandwidth is accepted");
    for (const double invalid : {0.0, -1.0,
        std::numeric_limits<double>::quiet_NaN(),
        std::numeric_limits<double>::infinity()})
    {
        Require(!BuildKernelDensityEstimate(normalish,
            KernelDensityBandwidthMode::Explicit, invalid).valid,
            "invalid manual bandwidth is rejected");
    }
    Require(!BuildKernelDensityEstimate(std::vector<float>{3, 3, 3, 3}).valid,
        "all-equal automatic data is safely unavailable");
    Require(!BuildKernelDensityEstimate(std::vector<float>{1}).valid,
        "fewer than two finite observations is unavailable");

    const std::vector<float> nonFinite{1,
        std::numeric_limits<float>::quiet_NaN(), 2,
        std::numeric_limits<float>::infinity(), 3};
    const auto filtered = BuildKernelDensityEstimate(nonFinite,
        KernelDensityBandwidthMode::Explicit, 0.5);
    Require(filtered.valid && filtered.finiteCount == 3 &&
        filtered.observations == std::vector<double>({1, 2, 3}),
        "NaN and infinity are excluded from the KDE observation count");

    for (const double x : {-100.0, -1.0, 0.0, 1.0, 100.0})
    {
        const auto density = EvaluateKernelDensity(manual, x);
        Require(density && std::isfinite(*density) && *density >= 0.0,
            "evaluated density is finite and non-negative");
    }
    Require(Near(*EvaluateKernelDensity(manual, -0.75),
        *EvaluateKernelDensity(manual, 0.75), 1.0e-12),
        "symmetric observations produce symmetric KDE density");
    Require(*EvaluateKernelDensity(manual, 0.0) >
        *EvaluateKernelDensity(manual, 20.0),
        "density near observations exceeds far-tail density");
    Require(!EvaluateKernelDensity({}, 0.0) &&
        !EvaluateKernelDensity(manual,
            std::numeric_limits<double>::quiet_NaN()),
        "invalid KDE models and non-finite x cannot evaluate");

    const std::vector<float> separated{-2, -1.8f, 1.8f, 2};
    const auto narrow = BuildKernelDensityEstimate(separated,
        KernelDensityBandwidthMode::Explicit, 0.15);
    const auto wide = BuildKernelDensityEstimate(separated,
        KernelDensityBandwidthMode::Explicit, 1.5);
    Require(*EvaluateKernelDensity(narrow, -2.0) >
        *EvaluateKernelDensity(wide, -2.0) &&
        *EvaluateKernelDensity(wide, 0.0) >
            *EvaluateKernelDensity(narrow, 0.0),
        "narrow bandwidth is sharper while wide bandwidth fills valleys");

    const auto integrationCurve = SampleKernelDensity(manual, 4096, 6.0);
    Require(integrationCurve.valid && Near(Integrate(integrationCurve), 1.0, 2.0e-4),
        "KDE integrates numerically to approximately one");

    const std::vector<float> rightSkew{0, 0, 0.1f, 0.2f, 0.4f, 4};
    const std::vector<float> leftSkew{0, 0, -0.1f, -0.2f, -0.4f, -4};
    const auto right = BuildKernelDensityEstimate(rightSkew,
        KernelDensityBandwidthMode::Explicit, 0.5);
    const auto left = BuildKernelDensityEstimate(leftSkew,
        KernelDensityBandwidthMode::Explicit, 0.5);
    Require(*EvaluateKernelDensity(right, 2.0) >
        *EvaluateKernelDensity(right, -2.0) &&
        *EvaluateKernelDensity(left, -2.0) >
            *EvaluateKernelDensity(left, 2.0),
        "right- and left-skewed observations retain opposite asymmetry");

    const std::vector<float> bimodal{-3.2f, -3, -2.8f, 2.8f, 3, 3.2f};
    const auto twoModes = BuildKernelDensityEstimate(bimodal,
        KernelDensityBandwidthMode::Explicit, 0.35);
    const double centerDensity = *EvaluateKernelDensity(twoModes, 0.0);
    Require(*EvaluateKernelDensity(twoModes, -3.0) > centerDensity * 5.0 &&
        *EvaluateKernelDensity(twoModes, 3.0) > centerDensity * 5.0,
        "bimodal observations retain two separated density regions");

    const auto domain = BuildKernelDensityDomain(manual);
    Require(domain.valid && std::isfinite(domain.minimum) &&
        std::isfinite(domain.maximum) &&
        Near(domain.minimum, manual.dataMinimum - 4.0 * manual.bandwidth) &&
        Near(domain.maximum, manual.dataMaximum + 4.0 * manual.bandwidth),
        "KDE domain extends four bandwidths beyond observed extrema");
    const auto sampled = SampleKernelDensity(manual);
    Require(sampled.valid && sampled.samples.size() ==
        kKernelDensityDefaultSegments + 1 &&
        sampled.samples.front().x == sampled.domain.minimum &&
        sampled.samples.back().x == sampled.domain.maximum,
        "default sampling count and endpoints are deterministic");
    for (std::size_t index = 0; index < sampled.samples.size(); ++index)
    {
        Require(std::isfinite(sampled.samples[index].x) &&
            std::isfinite(sampled.samples[index].density) &&
            sampled.samples[index].density >= 0.0 &&
            (index == 0 || sampled.samples[index - 1].x < sampled.samples[index].x),
            "sampled KDE points are ordered, finite, and non-negative");
    }

    const NormalDistributionParameters normalBefore =
        BuildNormalDistributionParameters(normalish);
    const auto kdeParallel = BuildKernelDensityEstimate(normalish);
    const NormalDistributionParameters normalAfter =
        BuildNormalDistributionParameters(normalish);
    Require(normalBefore.valid && kdeParallel.valid &&
        normalBefore.finiteCount == kdeParallel.finiteCount &&
        normalBefore.mean == normalAfter.mean &&
        normalBefore.standardDeviation == normalAfter.standardDeviation,
        "Normal and KDE consume the same observations without mutating Normal");
    const double kdeBandwidthBeforeNormalExtent = kdeParallel.bandwidth;
    (void)BuildNormalDistributionDomain(normalBefore, 8.0);
    Require(kdeParallel.bandwidth == kdeBandwidthBeforeNormalExtent,
        "KDE is independent of Normal sigma extent");

    std::cout << "KernelDensityEstimateTests passed\n";
    return 0;
}
