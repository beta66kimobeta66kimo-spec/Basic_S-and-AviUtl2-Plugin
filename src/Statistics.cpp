#include "Statistics.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <numeric>

namespace
{
    bool HaveMatchingPairs(const std::vector<float>& xValues, const std::vector<float>& yValues)
    {
        return !xValues.empty() && xValues.size() == yValues.size();
    }

    double CalculateMean(const std::vector<float>& values)
    {
        const double sum = std::accumulate(values.begin(), values.end(), 0.0);
        return sum / static_cast<double>(values.size());
    }

    struct CompensatedSum
    {
        void Add(double value)
        {
            const double adjusted = value - correction;
            const double next = sum + adjusted;
            correction = (next - sum) - adjusted;
            sum = next;
        }

        double sum = 0.0;
        double correction = 0.0;
    };

    template <typename X>
    LinearRegressionResult CalculateLinearRegressionImpl(
        const std::vector<X>& xValues,
        const std::vector<float>& yValues)
    {
        LinearRegressionResult result;
        if (xValues.size() != yValues.size() || xValues.empty()) return result;

        // Welford means avoid summing large-offset coordinates directly.  A
        // pair is part of the fit only when both coordinates are finite.
        double xMean = 0.0;
        double yMean = 0.0;
        for (size_t index = 0; index < xValues.size(); ++index)
        {
            const double x = static_cast<double>(xValues[index]);
            const double y = static_cast<double>(yValues[index]);
            if (!std::isfinite(x) || !std::isfinite(y)) continue;

            ++result.finiteCount;
            const double count = static_cast<double>(result.finiteCount);
            xMean += (x - xMean) / count;
            yMean += (y - yMean) / count;
            if (result.observations.empty())
            {
                result.xMinimum = x;
                result.xMaximum = x;
            }
            else
            {
                result.xMinimum = (std::min)(result.xMinimum, x);
                result.xMaximum = (std::max)(result.xMaximum, x);
            }
            result.observations.push_back({index, x, y, 0.0, 0.0});
        }

        result.xMean = xMean;
        result.yMean = yMean;
        if (result.finiteCount < 2) return result;

        CompensatedSum sxx;
        CompensatedSum sxy;
        CompensatedSum syy;
        double maximumCenteredX = 0.0;
        double maximumCenteredY = 0.0;
        for (const RegressionObservationResult& observation : result.observations)
        {
            const double dx = observation.x - xMean;
            const double dy = observation.y - yMean;
            sxx.Add(dx * dx);
            sxy.Add(dx * dy);
            syy.Add(dy * dy);
            maximumCenteredX = (std::max)(maximumCenteredX, std::abs(dx));
            maximumCenteredY = (std::max)(maximumCenteredY, std::abs(dy));
        }

        constexpr double kFitEpsilon = 1.0e-12;
        const double count = static_cast<double>(result.finiteCount);
        const double sxxTolerance = kFitEpsilon * (std::max)(
            1.0, maximumCenteredX * maximumCenteredX * count);
        if (!(sxx.sum > sxxTolerance) || !std::isfinite(sxx.sum) ||
            !std::isfinite(sxy.sum) || !std::isfinite(syy.sum))
            return result;

        result.slope = sxy.sum / sxx.sum;
        result.intercept = yMean - result.slope * xMean;
        result.sst = syy.sum;
        if (!std::isfinite(result.slope) || !std::isfinite(result.intercept) ||
            !std::isfinite(result.sst))
            return result;

        CompensatedSum sse;
        for (RegressionObservationResult& observation : result.observations)
        {
            observation.predictedY = result.intercept + result.slope * observation.x;
            observation.residual = observation.y - observation.predictedY;
            if (!std::isfinite(observation.predictedY) ||
                !std::isfinite(observation.residual))
                return result;
            sse.Add(observation.residual * observation.residual);
        }
        result.sse = sse.sum;
        if (!std::isfinite(result.sse)) return result;

        const double sstTolerance = kFitEpsilon * (std::max)(
            1.0, maximumCenteredY * maximumCenteredY * count);
        if (result.sst > sstTolerance)
        {
            result.rSquared = 1.0 - result.sse / result.sst;
            result.rSquaredAvailable = std::isfinite(result.rSquared);
            result.correlation = sxy.sum / std::sqrt(sxx.sum * result.sst);
        }
        else
        {
            // Constant-Y data has no conventional correlation.  A fitted
            // horizontal line with only round-off residuals is nevertheless a
            // deterministic perfect fit for presentation purposes.
            const double residualTolerance = kFitEpsilon * (std::max)(
                1.0, std::abs(yMean) * std::abs(yMean) * count);
            result.rSquaredAvailable = result.sse <= residualTolerance;
            result.rSquared = result.rSquaredAvailable ? 1.0 : 0.0;
            result.correlation = 0.0;
        }

        result.valid = result.rSquaredAvailable &&
            std::isfinite(result.correlation);
        if (!result.valid)
        {
            result.slope = 0.0;
            result.intercept = 0.0;
            result.correlation = 0.0;
        }
        return result;
    }
}

StatisticsSummary CalculateStatisticsSummary(const std::vector<float>& values)
{
    StatisticsSummary result;
    if (values.empty()) return result;

    result.count = values.size();
    result.mean = CalculateMean(values);

    std::vector<float> sorted = values;
    std::sort(sorted.begin(), sorted.end());
    const size_t middle = sorted.size() / 2;
    result.median = sorted.size() % 2 == 0
        ? (static_cast<double>(sorted[middle - 1]) + static_cast<double>(sorted[middle])) * 0.5
        : static_cast<double>(sorted[middle]);

    double squaredDifferenceSum = 0.0;
    for (const float value : values)
    {
        const double difference = static_cast<double>(value) - result.mean;
        squaredDifferenceSum += difference * difference;
    }
    result.variance = squaredDifferenceSum / static_cast<double>(result.count);
    result.standardDeviation = std::sqrt(result.variance);
    return result;
}

StatisticsRange CalculateFiniteRange(const std::vector<float>& values)
{
    StatisticsRange result;
    for (const float value : values)
    {
        if (!std::isfinite(value)) continue;
        if (!result.valid)
        {
            result.minimum = value;
            result.maximum = value;
            result.valid = true;
        }
        else
        {
            result.minimum = (std::min)(result.minimum, value);
            result.maximum = (std::max)(result.maximum, value);
        }
    }
    return result;
}

StandardDeviationResult CalculateStandardDeviation(
    const std::vector<float>& values,
    StandardDeviationMode mode,
    double multiplier)
{
    StandardDeviationResult result;
    result.mode = mode;
    result.multiplier = multiplier;

    // Welford's online algorithm avoids the cancellation inherent in
    // E[X^2] - E[X]^2 and naturally supports the finite-observation policy.
    double mean = 0.0;
    double m2 = 0.0;
    for (const float value : values)
    {
        if (!std::isfinite(value)) continue;
        ++result.finiteCount;
        const double delta = static_cast<double>(value) - mean;
        mean += delta / static_cast<double>(result.finiteCount);
        const double delta2 = static_cast<double>(value) - mean;
        m2 += delta * delta2;
    }
    result.mean = mean;

    if (!std::isfinite(multiplier) || multiplier < 0.0) return result;
    const size_t requiredCount = mode == StandardDeviationMode::Sample ? 2u : 1u;
    if (result.finiteCount < requiredCount || !std::isfinite(mean) || !std::isfinite(m2))
        return result;

    const double denominator = mode == StandardDeviationMode::Sample
        ? static_cast<double>(result.finiteCount - 1)
        : static_cast<double>(result.finiteCount);
    // Round-off can only make a theoretically non-negative M2 minutely
    // negative.  Reject material corruption; clamp numerical noise to zero.
    if (m2 < 0.0)
    {
        const double tolerance = 1.0e-12 * (std::max)(1.0, std::abs(mean));
        if (m2 < -tolerance) return result;
        m2 = 0.0;
    }
    const double variance = m2 / denominator;
    const double standardDeviation = std::sqrt(variance);
    const double extent = multiplier * standardDeviation;
    const double lower = mean - extent;
    const double upper = mean + extent;
    if (!std::isfinite(standardDeviation) || !std::isfinite(extent) ||
        !std::isfinite(lower) || !std::isfinite(upper))
        return result;

    result.valid = true;
    result.standardDeviation = standardDeviation;
    result.lowerBound = lower;
    result.upperBound = upper;
    return result;
}

double CalculateCovariance(const std::vector<float>& xValues, const std::vector<float>& yValues)
{
    if (!HaveMatchingPairs(xValues, yValues)) return 0.0;

    const double meanX = CalculateMean(xValues);
    const double meanY = CalculateMean(yValues);
    double sum = 0.0;
    for (size_t index = 0; index < xValues.size(); ++index)
    {
        sum += (static_cast<double>(xValues[index]) - meanX) *
            (static_cast<double>(yValues[index]) - meanY);
    }
    return sum / static_cast<double>(xValues.size());
}

double CalculatePearsonCorrelation(const std::vector<float>& xValues, const std::vector<float>& yValues)
{
    if (!HaveMatchingPairs(xValues, yValues)) return 0.0;

    const StatisticsSummary xSummary = CalculateStatisticsSummary(xValues);
    const StatisticsSummary ySummary = CalculateStatisticsSummary(yValues);
    const double denominator = xSummary.standardDeviation * ySummary.standardDeviation;
    return denominator > 0.0 ? CalculateCovariance(xValues, yValues) / denominator : 0.0;
}

LinearRegressionResult CalculateLinearRegression(const std::vector<float>& xValues, const std::vector<float>& yValues)
{
    return CalculateLinearRegressionImpl(xValues, yValues);
}

LinearRegressionResult CalculateLinearRegression(const std::vector<double>& xValues, const std::vector<float>& yValues)
{
    return CalculateLinearRegressionImpl(xValues, yValues);
}

double CalculateZScore(double value, const StatisticsSummary& summary)
{
    return summary.standardDeviation > 0.0 ? (value - summary.mean) / summary.standardDeviation : 0.0;
}
