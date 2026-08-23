#pragma once

#include <cstddef>
#include <vector>

#include "FitCore.h"

// Shared descriptive-statistics contract. Variance and covariance use the
// population denominator (N); callers that need a sample estimate can apply
// their own N/(N-1) conversion where N > 1.
struct StatisticsSummary
{
    size_t count = 0;
    double mean = 0.0;
    double median = 0.0;
    double variance = 0.0;
    double standardDeviation = 0.0;
};

struct StatisticsRange
{
    bool valid = false;
    float minimum = 0.0f;
    float maximum = 0.0f;
};

enum class StandardDeviationMode
{
    Sample,
    Population
};

constexpr StandardDeviationMode StandardDeviationModeFromValue(int value)
{
    return value == 1 ? StandardDeviationMode::Population : StandardDeviationMode::Sample;
}

constexpr int StandardDeviationModeToValue(StandardDeviationMode mode)
{
    return mode == StandardDeviationMode::Population ? 1 : 0;
}

// Stable, finite-observation-only statistics used by the Line Chart standard
// deviation band.  This is intentionally separate from StatisticsSummary so
// existing mean/regression behavior is not silently changed.
struct StandardDeviationResult
{
    bool valid = false;
    size_t finiteCount = 0;
    double mean = 0.0;
    double standardDeviation = 0.0;
    double lowerBound = 0.0;
    double upperBound = 0.0;
    double multiplier = 1.0;
    StandardDeviationMode mode = StandardDeviationMode::Sample;
};

StatisticsSummary CalculateStatisticsSummary(const std::vector<float>& values);
StatisticsRange CalculateFiniteRange(const std::vector<float>& values);
StandardDeviationResult CalculateStandardDeviation(
    const std::vector<float>& values,
    StandardDeviationMode mode = StandardDeviationMode::Sample,
    double multiplier = 1.0);

// Returns 0.0 when the inputs are empty or have different lengths.
double CalculateCovariance(const std::vector<float>& xValues, const std::vector<float>& yValues);

// Returns 0.0 when either series has zero variance or the input is invalid.
double CalculatePearsonCorrelation(const std::vector<float>& xValues, const std::vector<float>& yValues);

// Regression is valid only for paired data with at least two points and a
// non-zero X variance.
LinearRegressionResult CalculateLinearRegression(const std::vector<float>& xValues, const std::vector<float>& yValues);
LinearRegressionResult CalculateLinearRegression(const std::vector<double>& xValues, const std::vector<float>& yValues);

// Returns 0.0 when the summary has zero standard deviation.
double CalculateZScore(double value, const StatisticsSummary& summary);
