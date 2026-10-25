#pragma once

#include <algorithm>
#include <vector>

enum class BoxWhiskerMode { MinMax = 0, Iqr15 = 1 };

struct BoxPlotStats
{
    int count = 0;
    float minimum = 0.0f, q1 = 0.0f, median = 0.0f, q3 = 0.0f, maximum = 0.0f, iqr = 0.0f;
    float lowerWhisker = 0.0f, upperWhisker = 0.0f;
    std::vector<float> outliers;
};

inline float BoxPlotMedian(const std::vector<float>& values, size_t first, size_t last)
{
    const size_t count = last - first;
    if (count == 0) return 0.0f;
    const size_t middle = first + count / 2;
    return count % 2 == 0 ? (values[middle - 1] + values[middle]) * 0.5f : values[middle];
}

inline BoxPlotStats CalculateBoxPlotStats(std::vector<float> values,
    BoxWhiskerMode whiskerMode, float whiskerMultiplier = 1.5f)
{
    BoxPlotStats result;
    if (values.empty()) return result;
    std::sort(values.begin(), values.end());
    result.count = static_cast<int>(values.size());
    result.minimum = values.front(); result.maximum = values.back();
    result.median = BoxPlotMedian(values, 0, values.size());
    if (values.size() == 1) { result.q1 = result.q3 = result.median; result.lowerWhisker = result.upperWhisker = result.median; return result; }
    const size_t half = values.size() / 2;
    result.q1 = BoxPlotMedian(values, 0, half);
    result.q3 = BoxPlotMedian(values, values.size() % 2 == 0 ? half : half + 1, values.size());
    result.iqr = result.q3 - result.q1;
    if (whiskerMode == BoxWhiskerMode::MinMax) { result.lowerWhisker = result.minimum; result.upperWhisker = result.maximum; return result; }
    whiskerMultiplier = (std::max)(0.0f, whiskerMultiplier);
    const float lowerFence = result.q1 - whiskerMultiplier * result.iqr,
        upperFence = result.q3 + whiskerMultiplier * result.iqr;
    result.lowerWhisker = result.q3; result.upperWhisker = result.q1;
    for (const float value : values)
    {
        if (value < lowerFence || value > upperFence) result.outliers.push_back(value);
        else { result.lowerWhisker = (std::min)(result.lowerWhisker, value); result.upperWhisker = (std::max)(result.upperWhisker, value); }
    }
    return result;
}
