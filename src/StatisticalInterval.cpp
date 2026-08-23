#include "StatisticalInterval.h"

#include <cmath>

StatisticalInterval BuildGlobalStandardDeviationInterval(
    const StatisticsSummary& summary,
    double multiplier)
{
    StatisticalInterval interval;
    interval.multiplier = multiplier;
    if (summary.count == 0 || !std::isfinite(summary.mean) ||
        !std::isfinite(summary.standardDeviation) || summary.standardDeviation < 0.0 ||
        !std::isfinite(multiplier) || multiplier <= 0.0)
    {
        return interval;
    }

    const double extent = multiplier * summary.standardDeviation;
    const double lower = summary.mean - extent;
    const double upper = summary.mean + extent;
    if (!std::isfinite(extent) || !std::isfinite(lower) || !std::isfinite(upper))
    {
        return interval;
    }

    interval.valid = true;
    interval.center = summary.mean;
    interval.lower = lower;
    interval.upper = upper;
    return interval;
}

StatisticalInterval BuildGlobalStandardDeviationInterval(
    const StandardDeviationResult& result)
{
    StatisticalInterval interval;
    interval.multiplier = result.multiplier;
    if (!result.valid || result.finiteCount == 0 ||
        !std::isfinite(result.mean) || !std::isfinite(result.standardDeviation) ||
        !std::isfinite(result.lowerBound) || !std::isfinite(result.upperBound) ||
        result.standardDeviation < 0.0 || result.multiplier < 0.0 ||
        result.upperBound < result.lowerBound)
    {
        return interval;
    }

    interval.valid = true;
    interval.center = result.mean;
    interval.lower = result.lowerBound;
    interval.upper = result.upperBound;
    return interval;
}

std::vector<AreaPoint> BuildHorizontalStatisticalBand(
    float firstX,
    float lastX,
    float lower,
    float upper)
{
    if (!std::isfinite(firstX) || !std::isfinite(lastX) ||
        !std::isfinite(lower) || !std::isfinite(upper) ||
        lastX <= firstX || upper < lower)
    {
        return {};
    }

    const std::vector<AreaPoint> upperBoundary = {{firstX, upper}, {lastX, upper}};
    const std::vector<AreaPoint> lowerBoundary = {{firstX, lower}, {lastX, lower}};
    return BuildBandPolygon(upperBoundary, lowerBoundary);
}
