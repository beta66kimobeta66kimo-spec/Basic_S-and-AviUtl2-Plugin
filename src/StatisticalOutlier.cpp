#include "StatisticalOutlier.h"

#include <cmath>

#include "BoxPlotStats.h"
#include "Statistics.h"

std::vector<bool> DetectOutliers(const std::vector<float>& values,
    OutlierDetectionMode mode, float iqrThreshold, float zThreshold)
{
    std::vector<bool> result(values.size(), false);
    if (values.empty() || mode == OutlierDetectionMode::Off) return result;
    for (const float value : values) if (!std::isfinite(value)) return result;
    if (mode == OutlierDetectionMode::Iqr)
    {
        if (!std::isfinite(iqrThreshold) || iqrThreshold < 0.0f) return result;
        const BoxPlotStats statistics = CalculateBoxPlotStats(values, BoxWhiskerMode::Iqr15);
        const float lowerFence = statistics.q1 - iqrThreshold * statistics.iqr;
        const float upperFence = statistics.q3 + iqrThreshold * statistics.iqr;
        for (size_t index = 0; index < values.size(); ++index)
            result[index] = std::isfinite(values[index]) && (values[index] < lowerFence || values[index] > upperFence);
        return result;
    }
    if (!std::isfinite(zThreshold) || zThreshold < 0.0f) return result;
    const StatisticsSummary statistics = CalculateStatisticsSummary(values);
    if (statistics.count == 0 || !std::isfinite(statistics.mean) || statistics.standardDeviation <= 0.0) return result;
    for (size_t index = 0; index < values.size(); ++index)
        if (std::isfinite(values[index])) result[index] = std::abs(CalculateZScore(values[index], statistics)) >= zThreshold;
    return result;
}
