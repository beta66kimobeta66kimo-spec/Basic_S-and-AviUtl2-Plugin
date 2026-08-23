#pragma once

#include <cstddef>
#include <vector>

#include "FitCore.h"

inline constexpr double kRegressionResidualEpsilon = 1.0e-10;

struct ResidualSpreadResult
{
    bool valid = false;
    size_t finiteCount = 0;
    size_t degreesOfFreedom = 0;
    double sse = 0.0;
    double residualStandardError = 0.0;
};

struct RegressionOutlierResult
{
    size_t sourceIndex = 0;
    double x = 0.0;
    double y = 0.0;
    double predictedY = 0.0;
    double residual = 0.0;
    double absoluteResidual = 0.0;
    double threshold = 0.0;
    bool isOutlier = false;
};

struct RegressionOutlierClassification
{
    bool valid = false;
    double multiplier = 0.0;
    double threshold = 0.0;
    std::vector<RegressionOutlierResult> observations;
};

// Simple linear regression fits two parameters, so RSE is available only for
// n > 2 and is sqrt(SSE / (n - 2)).
ResidualSpreadResult CalculateResidualSpread(size_t finiteCount,
    double sse) noexcept;
ResidualSpreadResult CalculateResidualSpread(
    const LinearRegressionResult& regression) noexcept;

// This is a configurable residual-distance rule, not a confidence/prediction
// interval or a hypothesis test.  Equality is an inlier: only a residual
// greater than the threshold (beyond centralized numeric tolerance) is an
// outlier.
RegressionOutlierClassification ClassifyRegressionOutliers(
    const LinearRegressionResult& regression,
    const ResidualSpreadResult& spread,
    double multiplier);
