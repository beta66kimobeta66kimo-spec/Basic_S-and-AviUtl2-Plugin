#pragma once

#include <vector>

enum class OutlierDetectionMode { Off = 0, Iqr = 1, ZScore = 2 };

// FILTER_ITEM_SELECT values are a public Host contract.  Keep their mapping
// explicit instead of relying on the enum's underlying ordinal.
constexpr OutlierDetectionMode OutlierDetectionModeFromFilterValue(int value)
{
    switch (value)
    {
    case 1: return OutlierDetectionMode::Iqr;
    case 2: return OutlierDetectionMode::ZScore;
    default: return OutlierDetectionMode::Off;
    }
}

// Shared formal/preview-ready outlier result. IQR uses the BoxPlotStats
// quartile convention; Z-score uses Gate A population standard deviation.
std::vector<bool> DetectOutliers(const std::vector<float>& values,
    OutlierDetectionMode mode, float iqrThreshold, float zThreshold);
