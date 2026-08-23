#pragma once

#include "DistributionFit.h"
#include "NormalDistribution.h"
#include "PlotArea.h"
#include "Animation/AnimationTypes.h"

#include <cstddef>
#include <optional>
#include <span>
#include <vector>

struct DensitySample
{
    double x = 0.0;
    double density = 0.0;
};

struct FittedDensityCurve
{
    bool valid = false;
    DistributionFitMode mode = DistributionFitMode::Normal;
    double domainMinimum = 0.0;
    double domainMaximum = 0.0;
    double peakDensity = 0.0;
    double peakX = 0.0;
    std::vector<DensitySample> samples;
};

struct DistributionFitModels
{
    DistributionObservationSet observations;
    NormalDistributionParameters normalParameters;
    NormalDistributionCurve normalCurve;
    KernelDensityEstimateResult kdeEstimate;
    KernelDensityCurve kdeCurve;
};

enum class DistributionDisplayMode
{
    Normal = 0,
    KernelDensityEstimate = 1,
    Overlay = 2
};

enum class KdeQuantileRegionSelection
{
    Central50 = 0,
    Central95 = 1
};

struct KdeDistributionStyle
{
    std::uint32_t curveColor = 0x00D1495B;
    float curveWidth = 2.5f;
    bool quantileRegionsEnabled = true;
    KdeQuantileRegionSelection quantileRegion =
        KdeQuantileRegionSelection::Central50;
    bool quantileBoundariesEnabled = true;
    bool quantileLabelsEnabled = false;
    std::uint32_t regionColor = 0x00E07A8A;
    float regionOpacity = 20.0f;
};

struct DensityDisplayScale
{
    bool valid = false;
    double domainMinimum = 0.0;
    double domainMaximum = 0.0;
    double maximumDensity = 0.0;
};

enum class DistributionRegionMode
{
    Sigma = 0,
    Quantile = 1
};

enum class DistributionRegionKind
{
    NormalSigmaInterval = 0,
    KdeCentral95 = 1,
    KdeCentral50 = 2
};

struct DistributionReferenceBoundary
{
    double probability = 0.0;
    double x = 0.0;
};

struct DistributionQuantileBoundaries
{
    bool valid = false;
    DistributionReferenceBoundary lower95{0.025, 0.0};
    DistributionReferenceBoundary firstQuartile{0.25, 0.0};
    DistributionReferenceBoundary median{0.5, 0.0};
    DistributionReferenceBoundary thirdQuartile{0.75, 0.0};
    DistributionReferenceBoundary upper95{0.975, 0.0};
};

struct DensityCurveRegion
{
    bool valid = false;
    DistributionRegionKind kind = DistributionRegionKind::NormalSigmaInterval;
    double leftBoundary = 0.0;
    double rightBoundary = 0.0;
    double semanticProbability = 0.0;
    std::optional<double> integratedDensityMass;
    // Closed in statistical coordinates: baseline -> fitted curve -> baseline.
    std::vector<DensitySample> polygon;
};

struct DensityPlotPoint
{
    float x = 0.0f;
    float y = 0.0f;
};

struct DensityPlotRegion
{
    DistributionRegionKind kind = DistributionRegionKind::NormalSigmaInterval;
    double semanticProbability = 0.0;
    std::optional<double> integratedDensityMass;
    std::vector<DensityPlotPoint> polygon;
};

struct FittedDensityPlotGeometry
{
    bool valid = false;
    float baselineY = 0.0f;
    std::vector<DensityPlotPoint> curvePoints;
    std::vector<DensityPlotRegion> regions;
};

struct DistributionVisibility
{
    bool valid = false;
    double left = 0.0;
    double right = 0.0;
    double center = 0.0;
};

// Shared Formal/Preview statistical presentation authority. Animation clips
// already-fitted curves; it never refits a partially visible observation set.
struct DistributionPresentationState
{
    bool valid = false;
    DistributionDisplayMode mode = DistributionDisplayMode::Normal;
    FittedDensityCurve normalCurve;
    FittedDensityCurve kdeCurve;
    std::vector<DensityCurveRegion> normalRegions;
    std::vector<DensityCurveRegion> kdeRegions;
    DistributionQuantileBoundaries quantiles;
    DensityDisplayScale scale;
    DistributionVisibility visibility;
};

[[nodiscard]] DistributionFitModels BuildDistributionFitModels(
    std::span<const float> values,
    StandardDeviationMode normalMode = StandardDeviationMode::Sample,
    KernelDensityBandwidthMode bandwidthMode =
        KernelDensityBandwidthMode::AutomaticSilverman,
    double explicitBandwidth = 0.0,
    double normalExtent = kNormalDistributionDefaultExtent);

[[nodiscard]] FittedDensityCurve AdaptNormalDensityCurve(
    const NormalDistributionCurve& curve);
[[nodiscard]] FittedDensityCurve AdaptKernelDensityCurve(
    const KernelDensityCurve& curve);

[[nodiscard]] DensityDisplayScale BuildDensityDisplayScale(
    const FittedDensityCurve& curve);
[[nodiscard]] DensityDisplayScale BuildOverlayDensityDisplayScale(
    const FittedDensityCurve& first, const FittedDensityCurve& second);

[[nodiscard]] DistributionQuantileBoundaries BuildDistributionQuantiles(
    std::span<const double> observations);
[[nodiscard]] DensityCurveRegion BuildCurveFollowingRegion(
    const FittedDensityCurve& curve, double leftBoundary,
    double rightBoundary, DistributionRegionKind kind,
    double semanticProbability = 0.0);
[[nodiscard]] std::vector<DensityCurveRegion> BuildNormalSigmaRegions(
    const FittedDensityCurve& curve,
    const NormalDistributionParameters& parameters);
[[nodiscard]] std::vector<DensityCurveRegion> BuildKdeQuantileRegions(
    const FittedDensityCurve& curve,
    const DistributionQuantileBoundaries& quantiles);

// Deterministic trapezoidal integration over the sampled fitted curve.
// This is an approximation to model mass, not an empirical-quantile identity.
[[nodiscard]] std::optional<double> IntegrateDensity(
    const FittedDensityCurve& curve, double xMinimum, double xMaximum);

[[nodiscard]] FittedDensityPlotGeometry BuildFittedDensityPlotGeometry(
    const FittedDensityCurve& curve,
    std::span<const DensityCurveRegion> regions,
    const DensityDisplayScale& scale, const PlotArea& plotArea);

[[nodiscard]] DistributionPresentationState BuildDistributionPresentationState(
    const DistributionFitModels& models, DistributionDisplayMode mode,
    bool normalRegionsEnabled, const KdeDistributionStyle& kdeStyle,
    const Animation::RenderState& renderState);
