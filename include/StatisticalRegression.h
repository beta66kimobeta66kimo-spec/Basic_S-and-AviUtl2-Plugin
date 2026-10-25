#pragma once

#include "StatisticalInference.h"

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace Statistics
{
enum class RegressionStatus : std::uint8_t
{ Ready, InvalidDataset, MissingColumn, IncompatibleType, InsufficientSample,
  RankDeficient, NumericalFailure };

struct RegressionCoefficient
{
    std::string columnId;
    double estimate=0.0;
    double standardError=0.0;
    double tStatistic=0.0;
    double pValue=0.0;
    ConfidenceInterval confidenceInterval;
};

struct LinearModelResult
{
    RegressionStatus status=RegressionStatus::InvalidDataset;
    std::string sourceDatasetId;
    std::string responseColumnId;
    std::vector<std::string> predictorColumnIds;
    std::size_t candidateObservationCount=0;
    std::size_t observationCount=0;
    std::size_t excludedObservationCount=0;
    std::size_t rank=0;
    double confidenceLevel=0.95;
    std::vector<RegressionCoefficient> coefficients;
    std::vector<std::uint64_t> rowIds;
    std::vector<double> fittedValues;
    std::vector<double> residuals;
    double residualSumOfSquares=0.0;
    double totalSumOfSquares=0.0;
    double rSquared=0.0;
    double adjustedRSquared=0.0;
    double residualStandardError=0.0;
    double degreesOfFreedom=0.0;
    std::vector<std::string> assumptions;
    std::vector<std::string> diagnostics;
    std::vector<std::string> warnings;
    [[nodiscard]] bool IsReady() const noexcept
    { return status==RegressionStatus::Ready; }
};

// Ordinary least squares solved by Householder QR. An intercept is included.
[[nodiscard]] LinearModelResult FitLinearModel(
    const DataModel::TypedDataset& dataset,const std::string& responseColumnId,
    const std::vector<std::string>& predictorColumnIds,double confidenceLevel=0.95);
}
