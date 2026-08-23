#include "DistributionCurve.h"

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
        std::cerr << "DistributionCurveTests: " << message << '\n';
        std::abort();
    }
}

bool Near(double a, double b, double tolerance = 1.0e-9)
{
    return std::abs(a - b) <= tolerance;
}

std::size_t CountLocalMaxima(const FittedDensityCurve& curve)
{
    std::size_t count = 0;
    for (std::size_t index = 1; index + 1 < curve.samples.size(); ++index)
        if (curve.samples[index].density > curve.samples[index - 1].density &&
            curve.samples[index].density > curve.samples[index + 1].density)
            ++count;
    return count;
}
}

int main()
{
    const std::vector<float> normalish{-3, -2, -1, 0, 1, 2, 3};
    const auto models = BuildDistributionFitModels(normalish);
    Require(models.observations.values.size() == normalish.size(),
        "shared finite observation adapter");
    const auto normal = AdaptNormalDensityCurve(models.normalCurve);
    const auto kde = AdaptKernelDensityCurve(models.kdeCurve);
    Require(normal.valid && kde.valid, "Normal and KDE adapters valid");
    Require(normal.samples.size() == models.normalCurve.samples.size() &&
        kde.samples.size() == models.kdeCurve.samples.size(),
        "adapters preserve sample counts");
    Require(Near(normal.samples[17].density,
        models.normalCurve.samples[17].density) &&
        Near(kde.samples[31].density, models.kdeCurve.samples[31].density),
        "adapters preserve statistical density values");
    Require(std::all_of(normal.samples.begin(), normal.samples.end(),
        [](const DensitySample& value) {
            return std::isfinite(value.x) && std::isfinite(value.density) &&
                value.density >= 0.0;
        }) && std::all_of(kde.samples.begin(), kde.samples.end(),
        [](const DensitySample& value) {
            return std::isfinite(value.x) && std::isfinite(value.density) &&
                value.density >= 0.0;
        }), "shared curve samples finite and non-negative");

    for (std::size_t index = 0; index < normal.samples.size(); ++index)
        Require(Near(normal.samples[index].density,
            normal.samples[normal.samples.size() - 1 - index].density, 1.0e-12),
            "Normal adapter remains symmetric");

    const std::vector<float> rightSkewed{0, 0, 0.2f, 0.4f, 0.8f, 1.2f, 2.5f, 5.0f, 11.0f};
    const auto skewModels = BuildDistributionFitModels(rightSkewed,
        StandardDeviationMode::Sample, KernelDensityBandwidthMode::Explicit, 0.7);
    const auto skewKde = AdaptKernelDensityCurve(skewModels.kdeCurve);
    Require(skewKde.valid && skewKde.peakX < skewModels.normalParameters.mean,
        "right-skewed KDE asymmetry survives adaptation");
    Require(std::abs(skewKde.peakX - skewModels.normalParameters.mean) > 0.25,
        "Normal and skewed KDE remain statistically distinct");

    const std::vector<float> bimodal{-4.2f, -4.0f, -3.8f, -3.6f,
        3.6f, 3.8f, 4.0f, 4.2f};
    const auto bimodalModels = BuildDistributionFitModels(bimodal,
        StandardDeviationMode::Sample, KernelDensityBandwidthMode::Explicit, 0.35);
    const auto bimodalKde = AdaptKernelDensityCurve(bimodalModels.kdeCurve);
    Require(bimodalKde.valid && CountLocalMaxima(bimodalKde) >= 2,
        "bimodal KDE remains multimodal");

    const auto normalScale = BuildDensityDisplayScale(normal);
    const auto kdeScale = BuildDensityDisplayScale(kde);
    const auto overlayScale = BuildOverlayDensityDisplayScale(normal, kde);
    Require(normalScale.valid && Near(normalScale.maximumDensity,
        normal.peakDensity), "single Normal density scale");
    Require(kdeScale.valid && Near(kdeScale.maximumDensity,
        kde.peakDensity), "single KDE density scale");
    Require(overlayScale.valid &&
        Near(overlayScale.maximumDensity,
            (std::max)(normal.peakDensity, kde.peakDensity)) &&
        Near(overlayScale.domainMinimum,
            (std::min)(normal.domainMinimum, kde.domainMinimum)) &&
        Near(overlayScale.domainMaximum,
            (std::max)(normal.domainMaximum, kde.domainMaximum)),
        "overlay shared X domain and maximum density");
    const PlotArea plot{10.0f, 20.0f, 500.0f, 240.0f};
    const auto normalOnOverlay = BuildFittedDensityPlotGeometry(
        normal, {}, overlayScale, plot);
    const auto kdeOnOverlay = BuildFittedDensityPlotGeometry(
        kde, {}, overlayScale, plot);
    Require(normalOnOverlay.valid && kdeOnOverlay.valid &&
        Near(normalOnOverlay.baselineY, kdeOnOverlay.baselineY),
        "overlay baseline consistent");
    const auto minY = [](const FittedDensityPlotGeometry& geometry) {
        return std::min_element(geometry.curvePoints.begin(),
            geometry.curvePoints.end(), [](const auto& a, const auto& b) {
                return a.y < b.y;
            })->y;
    };
    if (!Near(normal.peakDensity, kde.peakDensity, 1.0e-6))
    {
        const auto& lowerGeometry = normal.peakDensity < kde.peakDensity
            ? normalOnOverlay : kdeOnOverlay;
        Require(minY(lowerGeometry) > plot.y + plot.height * 0.08f,
            "lower peak is not independently normalized to full height");
    }

    const std::vector<double> quantileValues{0, 10, 20, 30};
    const auto quantiles = BuildDistributionQuantiles(quantileValues);
    Require(quantiles.valid && Near(quantiles.lower95.x, 0.75) &&
        Near(quantiles.firstQuartile.x, 7.5) &&
        Near(quantiles.median.x, 15.0) &&
        Near(quantiles.thirdQuartile.x, 22.5) &&
        Near(quantiles.upper95.x, 29.25),
        "all reference boundaries reuse Type 7 quantiles");
    const auto rightQuantiles = BuildDistributionQuantiles(
        skewModels.kdeEstimate.observations);
    Require(rightQuantiles.valid &&
        rightQuantiles.upper95.x - rightQuantiles.median.x >
            rightQuantiles.median.x - rightQuantiles.lower95.x,
        "right-skewed quantiles remain asymmetric");
    const std::vector<double> leftSkewed{-11, -5, -2.5, -1.2, -0.8, -0.4, -0.2, 0, 0};
    const auto leftQuantiles = BuildDistributionQuantiles(leftSkewed);
    Require(leftQuantiles.valid &&
        leftQuantiles.median.x - leftQuantiles.lower95.x >
            leftQuantiles.upper95.x - leftQuantiles.median.x,
        "left-skewed quantiles remain asymmetric");

    const auto normalRegions = BuildNormalSigmaRegions(normal,
        models.normalParameters);
    Require(normalRegions.size() == 6,
        "Normal sigma strategy produces six curve-following regions");
    const auto kdeQuantiles = BuildDistributionQuantiles(
        models.kdeEstimate.observations);
    const auto kdeRegions = BuildKdeQuantileRegions(kde, kdeQuantiles);
    Require(kdeRegions.size() == 2 &&
        kdeRegions[0].kind == DistributionRegionKind::KdeCentral95 &&
        kdeRegions[1].kind == DistributionRegionKind::KdeCentral50,
        "KDE central 95 and central 50 quantile regions");
    for (const auto& region : kdeRegions)
    {
        Require(region.valid && region.polygon.size() >= 4 &&
            Near(region.polygon.front().density, 0.0) &&
            Near(region.polygon.back().density, 0.0),
            "region polygon closes to density baseline");
        bool varyingTop = false;
        for (std::size_t index = 2; index + 1 < region.polygon.size(); ++index)
            varyingTop = varyingTop || !Near(region.polygon[index].density,
                region.polygon[1].density, 1.0e-8);
        Require(varyingTop, "region follows fitted curve, not rectangular top");
        Require(region.integratedDensityMass.has_value() &&
            *region.integratedDensityMass >= 0.0 &&
            *region.integratedDensityMass <= 1.0,
            "selected KDE region mass finite and bounded");
    }
    const auto clipped = BuildCurveFollowingRegion(kde,
        kde.domainMinimum - 100.0, kde.domainMaximum + 100.0,
        DistributionRegionKind::KdeCentral95, 0.95);
    Require(clipped.valid && Near(clipped.leftBoundary, kde.domainMinimum) &&
        Near(clipped.rightBoundary, kde.domainMaximum),
        "region clipping remains inside fitted domain");
    Require(!BuildCurveFollowingRegion(kde, 2.0, 1.0,
        DistributionRegionKind::KdeCentral50).valid,
        "invalid region boundaries fail safely");

    const auto totalMass = IntegrateDensity(kde,
        kde.domainMinimum, kde.domainMaximum);
    const auto narrowMass = IntegrateDensity(kde,
        kdeQuantiles.firstQuartile.x, kdeQuantiles.thirdQuartile.x);
    const auto wideMass = IntegrateDensity(kde,
        kdeQuantiles.lower95.x, kdeQuantiles.upper95.x);
    Require(totalMass && *totalMass > 0.99 && *totalMass <= 1.0,
        "sampled KDE domain mass near one");
    Require(narrowMass && wideMass && *wideMass >= *narrowMass &&
        Near(*wideMass, *IntegrateDensity(kde,
            kdeQuantiles.lower95.x, kdeQuantiles.upper95.x), 1.0e-15),
        "KDE integration wider interval and deterministic");

    const auto normalCopy = normal;
    const auto kdeCopy = kde;
    (void)BuildOverlayDensityDisplayScale(normal, kde);
    Require(Near(normal.samples[10].density, normalCopy.samples[10].density) &&
        Near(kde.samples[10].density, kdeCopy.samples[10].density),
        "overlay foundation does not mutate either model");

    const std::vector<float> degenerate{5, 5, 5, 5};
    const auto automaticDegenerate = BuildDistributionFitModels(degenerate);
    Require(!automaticDegenerate.normalCurve.valid &&
        !automaticDegenerate.kdeCurve.valid,
        "all-equal automatic models unavailable without fake curves");
    const auto explicitDegenerate = BuildDistributionFitModels(degenerate,
        StandardDeviationMode::Sample, KernelDensityBandwidthMode::Explicit, 0.5);
    Require(!explicitDegenerate.normalCurve.valid &&
        explicitDegenerate.kdeCurve.valid,
        "manual positive KDE bandwidth supports repeated equal observations");

    const std::vector<float> nonFinite{1.0f,
        std::numeric_limits<float>::quiet_NaN(), 2.0f,
        std::numeric_limits<float>::infinity(), 3.0f};
    const auto finiteModels = BuildDistributionFitModels(nonFinite);
    Require(finiteModels.observations.values.size() == 3 &&
        finiteModels.normalParameters.finiteCount == 3 &&
        finiteModels.kdeEstimate.finiteCount == 3,
        "Normal and KDE consume equivalent finite observations");

    KdeDistributionStyle presentationStyle;
    presentationStyle.quantileRegionsEnabled = true;
    presentationStyle.quantileRegion = KdeQuantileRegionSelection::Central50;
    Animation::RenderState animation;
    animation.style = Animation::AnimationStyle::Sweep;
    animation.progress = 0.0f;
    Require(!BuildDistributionPresentationState(skewModels,
        DistributionDisplayMode::KernelDensityEstimate, false,
        presentationStyle, animation).valid,
        "KDE Sweep zero reveals no fitted geometry");
    for (const float progress : {0.25f, 0.5f, 1.0f})
    {
        animation.progress = progress;
        const auto state = BuildDistributionPresentationState(skewModels,
            DistributionDisplayMode::KernelDensityEstimate, false,
            presentationStyle, animation);
        Require(state.valid && state.kdeCurve.valid,
            "KDE Sweep visible presentation valid");
        const double expectedRight = state.scale.domainMinimum +
            (state.scale.domainMaximum - state.scale.domainMinimum) * progress;
        Require(Near(state.visibility.left, state.scale.domainMinimum) &&
            Near(state.visibility.right, expectedRight, 1.0e-6) &&
            Near(state.kdeCurve.domainMaximum, expectedRight, 1.0e-6),
            "KDE Sweep curve and region visibility share domain");
        for (const auto& region : state.kdeRegions)
            Require(region.leftBoundary >= state.visibility.left - 1.0e-9 &&
                region.rightBoundary <= state.visibility.right + 1.0e-9,
                "animated KDE region clipped to curve visibility");
    }
    animation.style = Animation::AnimationStyle::CenterExpand;
    for (const float progress : {0.5f, 1.0f})
    {
        animation.progress = progress;
        const auto state = BuildDistributionPresentationState(skewModels,
            DistributionDisplayMode::KernelDensityEstimate, false,
            presentationStyle, animation);
        Require(state.valid && state.quantiles.valid &&
            Near(state.visibility.center, state.quantiles.median.x),
            "KDE Center Expand uses empirical median");
        Require(Near(state.visibility.left,
            state.visibility.center - (state.visibility.center -
                state.scale.domainMinimum) * progress, 1.0e-6) &&
            Near(state.visibility.right,
                state.visibility.center + (state.scale.domainMaximum -
                    state.visibility.center) * progress, 1.0e-6),
            "KDE Center Expand deterministic shared window");
    }
    animation.progress = 1.0f;
    const auto overlayPresentation = BuildDistributionPresentationState(skewModels,
        DistributionDisplayMode::Overlay, true, presentationStyle, animation);
    Require(overlayPresentation.valid && overlayPresentation.normalCurve.valid &&
        overlayPresentation.kdeCurve.valid &&
        Near(overlayPresentation.scale.maximumDensity,
            (std::max)(AdaptNormalDensityCurve(skewModels.normalCurve).peakDensity,
                AdaptKernelDensityCurve(skewModels.kdeCurve).peakDensity)),
        "overlay presentation preserves shared density scale");
    Require(Near(overlayPresentation.visibility.center,
        overlayPresentation.quantiles.median.x),
        "overlay Center Expand uses shared observation median");
    Require(overlayPresentation.kdeRegions.size() == 1 &&
        overlayPresentation.kdeRegions.front().kind ==
            DistributionRegionKind::KdeCentral50,
        "selected Central 50 region state only");
    presentationStyle.quantileRegion = KdeQuantileRegionSelection::Central95;
    const auto central95 = BuildDistributionPresentationState(skewModels,
        DistributionDisplayMode::KernelDensityEstimate, false,
        presentationStyle, animation);
    Require(central95.kdeRegions.size() == 1 &&
        central95.kdeRegions.front().kind == DistributionRegionKind::KdeCentral95,
        "selected Central 95 region state only");
    Require(Near(skewModels.kdeEstimate.bandwidth, 0.7),
        "presentation animation never mutates bandwidth");
    Require(Near(AdaptKernelDensityCurve(skewModels.kdeCurve).samples[40].density,
        skewKde.samples[40].density),
        "presentation animation never mutates KDE statistical samples");

    std::cout << "DistributionCurveTests passed\n";
    return 0;
}
