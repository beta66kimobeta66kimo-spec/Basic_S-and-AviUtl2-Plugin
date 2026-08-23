#include "DistributionCurve.h"

#include <algorithm>
#include <cmath>

namespace
{
constexpr float kMinimumPlotDimension = 4.0f;
constexpr float kPeakTopMarginRatio = 0.08f;
constexpr double kCurveEpsilon = 1.0e-12;

bool IsValidSample(const DensitySample& sample)
{
    return std::isfinite(sample.x) && std::isfinite(sample.density) &&
        sample.density >= 0.0;
}

std::optional<double> InterpolateDensity(
    const FittedDensityCurve& curve, double x)
{
    if (!curve.valid || curve.samples.size() < 2 || !std::isfinite(x) ||
        x < curve.domainMinimum - kCurveEpsilon ||
        x > curve.domainMaximum + kCurveEpsilon)
        return std::nullopt;
    x = std::clamp(x, curve.domainMinimum, curve.domainMaximum);
    const auto upper = std::lower_bound(curve.samples.begin(), curve.samples.end(), x,
        [](const DensitySample& sample, double value) { return sample.x < value; });
    if (upper == curve.samples.begin()) return upper->density;
    if (upper == curve.samples.end()) return curve.samples.back().density;
    if (std::abs(upper->x - x) <= kCurveEpsilon) return upper->density;
    const auto lower = std::prev(upper);
    const double span = upper->x - lower->x;
    if (!(span > 0.0)) return std::nullopt;
    const double t = (x - lower->x) / span;
    const double density = lower->density + (upper->density - lower->density) * t;
    if (!std::isfinite(density) || density < 0.0) return std::nullopt;
    return density;
}

std::vector<DensitySample> ExtractCurveSegment(
    const FittedDensityCurve& curve, double left, double right)
{
    std::vector<DensitySample> result;
    const auto leftDensity = InterpolateDensity(curve, left);
    const auto rightDensity = InterpolateDensity(curve, right);
    if (!leftDensity || !rightDensity || !(right > left)) return result;
    result.push_back({left, *leftDensity});
    for (const auto& sample : curve.samples)
        if (sample.x > left && sample.x < right) result.push_back(sample);
    result.push_back({right, *rightDensity});
    return result;
}

bool ValidateCurve(FittedDensityCurve& result)
{
    if (result.samples.size() < 3 ||
        !std::isfinite(result.domainMinimum) ||
        !std::isfinite(result.domainMaximum) ||
        !(result.domainMaximum > result.domainMinimum) ||
        !std::isfinite(result.peakDensity) || !(result.peakDensity > 0.0) ||
        !std::isfinite(result.peakX) ||
        !std::all_of(result.samples.begin(), result.samples.end(), IsValidSample))
        return false;
    for (std::size_t index = 1; index < result.samples.size(); ++index)
        if (!(result.samples[index].x > result.samples[index - 1].x)) return false;
    return true;
}
}

DistributionFitModels BuildDistributionFitModels(std::span<const float> values,
    StandardDeviationMode normalMode, KernelDensityBandwidthMode bandwidthMode,
    double explicitBandwidth, double normalExtent)
{
    DistributionFitModels result;
    result.observations = BuildDistributionObservationSet(values);
    std::vector<float> finite;
    finite.reserve(result.observations.values.size());
    for (const double value : result.observations.values)
        finite.push_back(static_cast<float>(value));
    // Preserve PR #39 math by adapting the shared finite observation set back
    // into its existing Normal builder rather than reimplementing the model.
    result.normalParameters = BuildNormalDistributionParameters(finite, normalMode);
    result.normalCurve = BuildNormalDistributionCurve(result.normalParameters,
        kNormalDistributionDefaultSegments, normalExtent);
    result.kdeEstimate = BuildKernelDensityEstimate(result.observations,
        bandwidthMode, explicitBandwidth);
    result.kdeCurve = SampleKernelDensity(result.kdeEstimate);
    return result;
}

FittedDensityCurve AdaptNormalDensityCurve(const NormalDistributionCurve& curve)
{
    FittedDensityCurve result;
    result.mode = DistributionFitMode::Normal;
    if (!curve.valid || !curve.domain.valid) return result;
    result.domainMinimum = curve.domain.minimum;
    result.domainMaximum = curve.domain.maximum;
    result.peakDensity = curve.peakDensity;
    result.samples.reserve(curve.samples.size());
    double bestDensity = -1.0;
    for (const auto& sample : curve.samples)
    {
        result.samples.push_back({sample.x, sample.density});
        if (sample.density > bestDensity)
        {
            bestDensity = sample.density;
            result.peakX = sample.x;
        }
    }
    result.valid = ValidateCurve(result);
    if (!result.valid) result = {};
    return result;
}

FittedDensityCurve AdaptKernelDensityCurve(const KernelDensityCurve& curve)
{
    FittedDensityCurve result;
    result.mode = DistributionFitMode::KernelDensityEstimate;
    if (!curve.valid || !curve.domain.valid) return result;
    result.domainMinimum = curve.domain.minimum;
    result.domainMaximum = curve.domain.maximum;
    result.peakDensity = curve.peakDensity;
    result.samples.reserve(curve.samples.size());
    double bestDensity = -1.0;
    for (const auto& sample : curve.samples)
    {
        result.samples.push_back({sample.x, sample.density});
        if (sample.density > bestDensity)
        {
            bestDensity = sample.density;
            result.peakX = sample.x;
        }
    }
    result.valid = ValidateCurve(result);
    if (!result.valid) result = {};
    return result;
}

DensityDisplayScale BuildDensityDisplayScale(const FittedDensityCurve& curve)
{
    if (!curve.valid) return {};
    return {true, curve.domainMinimum, curve.domainMaximum, curve.peakDensity};
}

DensityDisplayScale BuildOverlayDensityDisplayScale(
    const FittedDensityCurve& first, const FittedDensityCurve& second)
{
    if (!first.valid || !second.valid) return {};
    DensityDisplayScale result;
    result.domainMinimum = (std::min)(first.domainMinimum, second.domainMinimum);
    result.domainMaximum = (std::max)(first.domainMaximum, second.domainMaximum);
    result.maximumDensity = (std::max)(first.peakDensity, second.peakDensity);
    result.valid = std::isfinite(result.domainMinimum) &&
        std::isfinite(result.domainMaximum) &&
        result.domainMaximum > result.domainMinimum &&
        std::isfinite(result.maximumDensity) && result.maximumDensity > 0.0;
    if (!result.valid) result = {};
    return result;
}

DistributionQuantileBoundaries BuildDistributionQuantiles(
    std::span<const double> observations)
{
    DistributionQuantileBoundaries result;
    const auto q025 = CalculateLinearQuantile(observations, 0.025);
    const auto q25 = CalculateLinearQuantile(observations, 0.25);
    const auto q50 = CalculateLinearQuantile(observations, 0.5);
    const auto q75 = CalculateLinearQuantile(observations, 0.75);
    const auto q975 = CalculateLinearQuantile(observations, 0.975);
    if (!q025 || !q25 || !q50 || !q75 || !q975) return result;
    result.lower95.x = *q025;
    result.firstQuartile.x = *q25;
    result.median.x = *q50;
    result.thirdQuartile.x = *q75;
    result.upper95.x = *q975;
    result.valid = *q025 <= *q25 && *q25 <= *q50 && *q50 <= *q75 &&
        *q75 <= *q975;
    if (!result.valid) result = {};
    return result;
}

DensityCurveRegion BuildCurveFollowingRegion(const FittedDensityCurve& curve,
    double leftBoundary, double rightBoundary, DistributionRegionKind kind,
    double semanticProbability)
{
    DensityCurveRegion result;
    result.kind = kind;
    result.semanticProbability = semanticProbability;
    if (!curve.valid || !std::isfinite(leftBoundary) ||
        !std::isfinite(rightBoundary) || !(rightBoundary > leftBoundary))
        return result;
    const double left = (std::max)(leftBoundary, curve.domainMinimum);
    const double right = (std::min)(rightBoundary, curve.domainMaximum);
    if (!(right > left + kCurveEpsilon)) return result;
    const auto segment = ExtractCurveSegment(curve, left, right);
    if (segment.size() < 2) return result;
    result.leftBoundary = left;
    result.rightBoundary = right;
    result.polygon.reserve(segment.size() + 2);
    result.polygon.push_back({left, 0.0});
    result.polygon.insert(result.polygon.end(), segment.begin(), segment.end());
    result.polygon.push_back({right, 0.0});
    result.integratedDensityMass = IntegrateDensity(curve, left, right);
    result.valid = result.polygon.size() >= 4 &&
        std::all_of(result.polygon.begin(), result.polygon.end(), IsValidSample);
    if (!result.valid) result = {};
    return result;
}

std::vector<DensityCurveRegion> BuildNormalSigmaRegions(
    const FittedDensityCurve& curve,
    const NormalDistributionParameters& parameters)
{
    std::vector<DensityCurveRegion> result;
    if (!curve.valid || !parameters.valid || parameters.degenerate) return result;
    const auto metadata = GetNormalDistributionPercentageMetadata();
    for (int lowerSigma = -3; lowerSigma < 3; ++lowerSigma)
    {
        const int upperSigma = lowerSigma + 1;
        const int distance = lowerSigma >= 0 ? lowerSigma : -upperSigma;
        const double probability = distance == 0 ? metadata.meanToOneSigma :
            distance == 1 ? metadata.oneToTwoSigma : metadata.twoToThreeSigma;
        auto region = BuildCurveFollowingRegion(curve,
            parameters.mean + lowerSigma * parameters.standardDeviation,
            parameters.mean + upperSigma * parameters.standardDeviation,
            DistributionRegionKind::NormalSigmaInterval, probability / 100.0);
        if (region.valid) result.push_back(std::move(region));
    }
    return result;
}

std::vector<DensityCurveRegion> BuildKdeQuantileRegions(
    const FittedDensityCurve& curve,
    const DistributionQuantileBoundaries& quantiles)
{
    std::vector<DensityCurveRegion> result;
    if (!curve.valid || !quantiles.valid) return result;
    auto central95 = BuildCurveFollowingRegion(curve, quantiles.lower95.x,
        quantiles.upper95.x, DistributionRegionKind::KdeCentral95, 0.95);
    auto central50 = BuildCurveFollowingRegion(curve, quantiles.firstQuartile.x,
        quantiles.thirdQuartile.x, DistributionRegionKind::KdeCentral50, 0.50);
    if (central95.valid) result.push_back(std::move(central95));
    if (central50.valid) result.push_back(std::move(central50));
    return result;
}

std::optional<double> IntegrateDensity(const FittedDensityCurve& curve,
    double xMinimum, double xMaximum)
{
    if (!curve.valid || !std::isfinite(xMinimum) || !std::isfinite(xMaximum) ||
        !(xMaximum > xMinimum)) return std::nullopt;
    const double left = (std::max)(xMinimum, curve.domainMinimum);
    const double right = (std::min)(xMaximum, curve.domainMaximum);
    if (!(right > left)) return 0.0;
    const auto segment = ExtractCurveSegment(curve, left, right);
    if (segment.size() < 2) return std::nullopt;
    double area = 0.0;
    for (std::size_t index = 1; index < segment.size(); ++index)
    {
        const double width = segment[index].x - segment[index - 1].x;
        area += width * (segment[index - 1].density + segment[index].density) * 0.5;
    }
    if (!std::isfinite(area) || area < -kCurveEpsilon) return std::nullopt;
    return std::clamp(area, 0.0, 1.0);
}

FittedDensityPlotGeometry BuildFittedDensityPlotGeometry(
    const FittedDensityCurve& curve, std::span<const DensityCurveRegion> regions,
    const DensityDisplayScale& scale, const PlotArea& plotArea)
{
    FittedDensityPlotGeometry result;
    if (!curve.valid || !scale.valid ||
        !std::isfinite(plotArea.x) || !std::isfinite(plotArea.y) ||
        !std::isfinite(plotArea.width) || !std::isfinite(plotArea.height) ||
        plotArea.width < kMinimumPlotDimension ||
        plotArea.height < kMinimumPlotDimension) return result;
    const double domainSpan = scale.domainMaximum - scale.domainMinimum;
    if (!(domainSpan > 0.0) || !(scale.maximumDensity > 0.0)) return result;
    const float baseline = plotArea.y + plotArea.height;
    const float drawableHeight = plotArea.height * (1.0f - kPeakTopMarginRatio);
    const auto map = [&](const DensitySample& sample)
    {
        return DensityPlotPoint{
            plotArea.x + static_cast<float>((sample.x - scale.domainMinimum) /
                domainSpan) * plotArea.width,
            baseline - static_cast<float>(sample.density / scale.maximumDensity) *
                drawableHeight};
    };
    result.baselineY = baseline;
    result.curvePoints.reserve(curve.samples.size());
    for (const auto& sample : curve.samples)
    {
        const auto point = map(sample);
        if (!std::isfinite(point.x) || !std::isfinite(point.y)) return {};
        result.curvePoints.push_back(point);
    }
    for (const auto& region : regions)
    {
        if (!region.valid) continue;
        DensityPlotRegion mapped;
        mapped.kind = region.kind;
        mapped.semanticProbability = region.semanticProbability;
        mapped.integratedDensityMass = region.integratedDensityMass;
        mapped.polygon.reserve(region.polygon.size());
        for (const auto& sample : region.polygon) mapped.polygon.push_back(map(sample));
        if (mapped.polygon.size() >= 4) result.regions.push_back(std::move(mapped));
    }
    result.valid = result.curvePoints.size() >= 2;
    return result;
}

namespace
{
FittedDensityCurve ClipDensityCurve(const FittedDensityCurve& source,
    double left, double right)
{
    if (!source.valid) return {};
    left = (std::max)(left, source.domainMinimum);
    right = (std::min)(right, source.domainMaximum);
    if (!(right > left + kCurveEpsilon)) return {};
    FittedDensityCurve result = source;
    result.domainMinimum = left;
    result.domainMaximum = right;
    result.samples = ExtractCurveSegment(source, left, right);
    result.peakDensity = 0.0;
    for (const auto& sample : result.samples)
        if (sample.density > result.peakDensity)
        {
            result.peakDensity = sample.density;
            result.peakX = sample.x;
        }
    result.valid = ValidateCurve(result);
    return result.valid ? result : FittedDensityCurve{};
}

std::vector<DensityCurveRegion> ClipDensityRegions(
    const FittedDensityCurve& fullCurve,
    std::span<const DensityCurveRegion> regions, double left, double right)
{
    std::vector<DensityCurveRegion> result;
    for (const auto& region : regions)
    {
        if (!region.valid) continue;
        auto clipped = BuildCurveFollowingRegion(fullCurve,
            (std::max)(left, region.leftBoundary),
            (std::min)(right, region.rightBoundary), region.kind,
            region.semanticProbability);
        if (clipped.valid) result.push_back(std::move(clipped));
    }
    return result;
}
}

DistributionPresentationState BuildDistributionPresentationState(
    const DistributionFitModels& models, DistributionDisplayMode mode,
    bool normalRegionsEnabled, const KdeDistributionStyle& kdeStyle,
    const Animation::RenderState& renderState)
{
    DistributionPresentationState result;
    result.mode = mode;
    const FittedDensityCurve fullNormal = AdaptNormalDensityCurve(models.normalCurve);
    const FittedDensityCurve fullKde = AdaptKernelDensityCurve(models.kdeCurve);
    const bool wantNormal = mode != DistributionDisplayMode::KernelDensityEstimate;
    const bool wantKde = mode != DistributionDisplayMode::Normal;
    const bool hasNormal = wantNormal && fullNormal.valid;
    const bool hasKde = wantKde && fullKde.valid;
    if (!hasNormal && !hasKde) return result;

    if (hasNormal && hasKde)
        result.scale = BuildOverlayDensityDisplayScale(fullNormal, fullKde);
    else
        result.scale = BuildDensityDisplayScale(hasNormal ? fullNormal : fullKde);
    if (!result.scale.valid) return result;

    result.quantiles = BuildDistributionQuantiles(models.observations.values);
    double center = hasKde && result.quantiles.valid
        ? result.quantiles.median.x : models.normalParameters.mean;
    if (!std::isfinite(center))
        center = (result.scale.domainMinimum + result.scale.domainMaximum) * 0.5;
    center = std::clamp(center, result.scale.domainMinimum, result.scale.domainMaximum);

    const double progress = std::clamp(static_cast<double>(renderState.progress), 0.0, 1.0);
    double left = result.scale.domainMinimum;
    double right = result.scale.domainMaximum;
    if (renderState.style == Animation::AnimationStyle::Sweep)
        right = left + (right - left) * progress;
    else if (renderState.style == Animation::AnimationStyle::CenterExpand)
    {
        left = center - (center - left) * progress;
        right = center + (right - center) * progress;
    }
    result.visibility = {right > left + kCurveEpsilon, left, right, center};
    if (!result.visibility.valid) return result;

    const auto fullNormalRegions = normalRegionsEnabled && hasNormal
        ? BuildNormalSigmaRegions(fullNormal, models.normalParameters)
        : std::vector<DensityCurveRegion>{};
    auto fullKdeRegions = kdeStyle.quantileRegionsEnabled && hasKde
        ? BuildKdeQuantileRegions(fullKde, result.quantiles)
        : std::vector<DensityCurveRegion>{};
    fullKdeRegions.erase(std::remove_if(fullKdeRegions.begin(), fullKdeRegions.end(),
        [&](const DensityCurveRegion& region)
        {
            return kdeStyle.quantileRegion == KdeQuantileRegionSelection::Central50
                ? region.kind != DistributionRegionKind::KdeCentral50
                : region.kind != DistributionRegionKind::KdeCentral95;
        }), fullKdeRegions.end());

    if (hasNormal)
    {
        result.normalCurve = ClipDensityCurve(fullNormal, left, right);
        result.normalRegions = ClipDensityRegions(
            fullNormal, fullNormalRegions, left, right);
    }
    if (hasKde)
    {
        result.kdeCurve = ClipDensityCurve(fullKde, left, right);
        result.kdeRegions = ClipDensityRegions(fullKde, fullKdeRegions, left, right);
    }
    result.valid = result.normalCurve.valid || result.kdeCurve.valid;
    return result;
}
