#include "NormalDistributionGeometry.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace
{
constexpr float kMinimumPlotDimension = 4.0f;
constexpr float kPeakTopMarginRatio = 0.08f;

bool IsFinitePoint(const NormalDistributionPoint& point)
{
    return std::isfinite(point.x) && std::isfinite(point.y);
}

double PercentageForInterval(int lowerSigma, int upperSigma)
{
    const auto metadata = GetNormalDistributionPercentageMetadata();
    if ((lowerSigma == -1 && upperSigma == 0) ||
        (lowerSigma == 0 && upperSigma == 1))
        return metadata.meanToOneSigma;
    if ((lowerSigma == -2 && upperSigma == -1) ||
        (lowerSigma == 1 && upperSigma == 2))
        return metadata.oneToTwoSigma;
    return metadata.twoToThreeSigma;
}
}

NormalDistributionGeometry BuildNormalDistributionGeometry(
    const NormalDistributionParameters& parameters,
    const NormalDistributionCurve& curve,
    const PlotArea& plotArea)
{
    NormalDistributionGeometry result;
    if (!parameters.valid || parameters.degenerate || !curve.valid ||
        !curve.domain.valid || curve.samples.size() < 3 ||
        !(curve.peakDensity > 0.0) ||
        !std::isfinite(plotArea.x) || !std::isfinite(plotArea.y) ||
        !std::isfinite(plotArea.width) || !std::isfinite(plotArea.height) ||
        plotArea.width < kMinimumPlotDimension ||
        plotArea.height < kMinimumPlotDimension)
        return result;

    const double domainSpan = curve.domain.maximum - curve.domain.minimum;
    if (!(domainSpan > 0.0) || !std::isfinite(domainSpan)) return result;
    const float baseline = plotArea.y + plotArea.height;
    const float drawableHeight = plotArea.height * (1.0f - kPeakTopMarginRatio);
    const auto mapX = [&](double value)
    {
        return plotArea.x + static_cast<float>(
            (value - curve.domain.minimum) / domainSpan) * plotArea.width;
    };
    const auto mapY = [&](double density)
    {
        return baseline - static_cast<float>(density / curve.peakDensity) *
            drawableHeight;
    };

    result.baselineY = baseline;
    result.meanX = mapX(parameters.mean);
    for (int sigma = -3; sigma <= 3; ++sigma)
        result.sigmaBoundaryX[static_cast<std::size_t>(sigma + 3)] =
            mapX(parameters.mean + static_cast<double>(sigma) *
                parameters.standardDeviation);

    result.curvePoints.reserve(curve.samples.size());
    for (const auto& sample : curve.samples)
    {
        const NormalDistributionPoint point{mapX(sample.x), mapY(sample.density)};
        if (!IsFinitePoint(point)) return {};
        result.curvePoints.push_back(point);
    }

    for (int lowerSigma = -3; lowerSigma < 3; ++lowerSigma)
    {
        const int upperSigma = lowerSigma + 1;
        const double lowerX = parameters.mean + lowerSigma * parameters.standardDeviation;
        const double upperX = parameters.mean + upperSigma * parameters.standardDeviation;
        const auto lowerDensity = EvaluateNormalPdf(parameters, lowerX);
        const auto upperDensity = EvaluateNormalPdf(parameters, upperX);
        if (!lowerDensity || !upperDensity) return {};

        NormalDistributionIntervalRegion region;
        region.lowerSigma = lowerSigma;
        region.upperSigma = upperSigma;
        region.theoreticalPercentage = PercentageForInterval(lowerSigma, upperSigma);
        region.polygon.push_back({mapX(lowerX), baseline});
        region.polygon.push_back({mapX(lowerX), mapY(*lowerDensity)});
        for (const auto& sample : curve.samples)
        {
            if (sample.x > lowerX && sample.x < upperX)
                region.polygon.push_back({mapX(sample.x), mapY(sample.density)});
        }
        region.polygon.push_back({mapX(upperX), mapY(*upperDensity)});
        region.polygon.push_back({mapX(upperX), baseline});
        if (region.polygon.size() < 4 ||
            !std::all_of(region.polygon.begin(), region.polygon.end(), IsFinitePoint))
            return {};
        result.intervalRegions.push_back(std::move(region));
    }

    result.valid = result.intervalRegions.size() == 6;
    return result;
}
