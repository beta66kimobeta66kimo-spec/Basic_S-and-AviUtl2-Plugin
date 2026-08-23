#pragma once

#include <vector>

#include "AreaGeometry.h"
#include "Statistics.h"

// Identifies the statistic that produced an interval without tying the
// foundation to a chart or renderer. Additional sources can be added when a
// concrete feature needs them.
enum class StatisticalIntervalSource
{
    StandardDeviation
};

struct StatisticalInterval
{
    bool valid = false;
    double center = 0.0;
    double lower = 0.0;
    double upper = 0.0;
    double multiplier = 0.0;
    StatisticalIntervalSource source = StatisticalIntervalSource::StandardDeviation;
};

// Builds a descriptive population-standard-deviation interval around the
// observation mean. This is not a standard error, confidence interval, or
// prediction interval.
StatisticalInterval BuildGlobalStandardDeviationInterval(
    const StatisticsSummary& summary,
    double multiplier);

// Converts the explicit Sample/Population result without recomputing or
// changing its finite-observation policy.
StatisticalInterval BuildGlobalStandardDeviationInterval(
    const StandardDeviationResult& result);

// Builds logical horizontal-band geometry over the actual data X domain.
// The polygon order is upper left-to-right, then lower right-to-left. Values
// remain logical coordinates; renderers own value-to-screen mapping/clipping.
std::vector<AreaPoint> BuildHorizontalStatisticalBand(
    float firstX,
    float lastX,
    float lower,
    float upper);
