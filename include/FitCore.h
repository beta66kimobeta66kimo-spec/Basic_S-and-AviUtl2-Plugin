#pragma once

#include <cstddef>
#include <vector>

// Lightweight model-family identity shared by fit statistics and future
// presentation layers.  Gate A implements only linear regression; future fit
// families can extend this enum without introducing a renderer-side registry.
enum class FitModelType
{
    LinearRegression
};

struct FitResult
{
    FitModelType modelType = FitModelType::LinearRegression;
    bool valid = false;
    size_t finiteCount = 0;
    double sse = 0.0;
    double sst = 0.0;
    double rSquared = 0.0;
    bool rSquaredAvailable = false;
};

struct RegressionObservationResult
{
    size_t sourceIndex = 0;
    double x = 0.0;
    double y = 0.0;
    double predictedY = 0.0;
    double residual = 0.0;
};

struct LinearRegressionResult : FitResult
{
    double slope = 0.0;
    double intercept = 0.0;
    // Preserved for the existing PR #21 presentation/state contract.
    double correlation = 0.0;
    double xMean = 0.0;
    double yMean = 0.0;
    double xMinimum = 0.0;
    double xMaximum = 0.0;
    std::vector<RegressionObservationResult> observations;

    LinearRegressionResult() = default;

    // Compatibility constructor for existing deterministic residual tests and
    // callers that provide a precomputed model.  Full calculated results use
    // CalculateLinearRegression() and populate the FitResult metadata.
    LinearRegressionResult(bool isValid, double modelSlope,
        double modelIntercept, double modelCorrelation)
        : slope(modelSlope), intercept(modelIntercept),
          correlation(modelCorrelation)
    {
        valid = isValid;
    }
};
