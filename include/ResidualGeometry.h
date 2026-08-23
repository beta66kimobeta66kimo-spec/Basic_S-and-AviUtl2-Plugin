#pragma once

#include <cstddef>
#include <vector>

#include "Statistics.h"

constexpr double kResidualZeroEpsilon = 1.0e-9;

enum class ResidualSign
{
    Negative,
    Positive
};

// Logical residual geometry. X is the current Scatter ordinal domain
// (0..N-1); Formal and Preview renderers own value-to-pixel mapping.
struct ResidualSegment
{
    double x = 0.0;
    double observedY = 0.0;
    double fittedY = 0.0;
    double residual = 0.0;
    size_t index = 0;
    ResidualSign sign = ResidualSign::Positive;
};

// Consumes an already-computed regression. It never fits a second model.
// Invalid/non-finite observations are skipped. Residuals within
// kResidualZeroEpsilon are omitted as zero-length segments.
std::vector<ResidualSegment> BuildResidualSegments(
    const std::vector<float>& yValues,
    const LinearRegressionResult& regression);

std::vector<ResidualSegment> BuildResidualSegments(
    const std::vector<double>& xValues,
    const std::vector<float>& yValues,
    const LinearRegressionResult& regression);
