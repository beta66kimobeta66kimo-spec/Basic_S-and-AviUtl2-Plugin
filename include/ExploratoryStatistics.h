#pragma once

#include "DatasetStatistics.h"
#include "DistributionFit.h"
#include "FitCore.h"

#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace DataModel
{
struct StatisticalResultProvenance
{
    std::string sourceDatasetId;
    std::vector<std::string> sourceColumnIds;
    std::string method;
    std::string parameters;
    std::size_t sourceObservationCount = 0;
    std::size_t validObservationCount = 0;
    std::size_t excludedObservationCount = 0;
};

struct DatasetKdeResult
{
    StatisticalStatus status = StatisticalStatus::InvalidDataset;
    StatisticalResultProvenance provenance;
    KernelDensityEstimateResult estimate;
    KernelDensityCurve curve;
    std::string diagnostic;
    [[nodiscard]] bool IsReady() const noexcept
    { return status == StatisticalStatus::Ready && estimate.valid && curve.valid; }
};

[[nodiscard]] DatasetKdeResult ComputeDatasetKde(const TypedDataset& dataset,
    const std::string& columnId,
    KernelDensityBandwidthMode mode =
        KernelDensityBandwidthMode::AutomaticSilverman,
    double manualBandwidth = 0.0, std::size_t segments = 256);

struct PearsonCorrelationResult
{
    StatisticalStatus status = StatisticalStatus::InvalidDataset;
    StatisticalResultProvenance provenance;
    double coefficient = 0.0;
    std::string diagnostic;
    [[nodiscard]] bool IsReady() const noexcept
    { return status == StatisticalStatus::Ready; }
};

// Shared numerical kernel used by Dataset analysis and derived chart
// presentations. Callers supply only finite paired observations and the
// original candidate count so exclusion semantics remain explicit.
[[nodiscard]] PearsonCorrelationResult ComputePearsonFromFinitePairs(
    const std::vector<std::pair<double, double>>& pairs,
    std::size_t candidateObservationCount);

[[nodiscard]] PearsonCorrelationResult ComputePearsonCorrelation(
    const TypedDataset& dataset, const std::string& xColumnId,
    const std::string& yColumnId);

[[nodiscard]] PearsonCorrelationResult ComputeSpearmanCorrelation(
    const TypedDataset& dataset, const std::string& xColumnId,
    const std::string& yColumnId);

struct CovarianceResult
{
    StatisticalStatus status = StatisticalStatus::InvalidDataset;
    StatisticalResultProvenance provenance;
    double populationCovariance = 0.0;
    std::optional<double> sampleCovariance;
    std::string diagnostic;
    [[nodiscard]] bool IsReady() const noexcept
    { return status == StatisticalStatus::Ready; }
};
[[nodiscard]] CovarianceResult ComputeCovariance(
    const TypedDataset& dataset, const std::string& xColumnId,
    const std::string& yColumnId);

struct CorrelationMatrixCell
{
    StatisticalStatus status = StatisticalStatus::InvalidDataset;
    double coefficient = 0.0;
    std::size_t pairedCount = 0;
    std::size_t excludedCount = 0;
    std::string diagnostic;
};

struct CorrelationMatrixResult
{
    StatisticalStatus status = StatisticalStatus::InvalidDataset;
    StatisticalResultProvenance provenance;
    std::vector<std::string> columnIds;
    std::vector<std::string> displayNames;
    std::vector<CorrelationMatrixCell> cells;
    std::string diagnostic;
    [[nodiscard]] bool IsReady() const noexcept
    { return status == StatisticalStatus::Ready; }
    [[nodiscard]] const CorrelationMatrixCell* At(
        std::size_t row, std::size_t column) const noexcept;
};

[[nodiscard]] CorrelationMatrixResult ComputeCorrelationMatrix(
    const TypedDataset& dataset, const std::vector<std::string>& columnIds);

struct ViolinGroupResult
{
    std::string stableIdentity;
    std::string displayLabel;
    std::vector<std::uint64_t> sourceRowIds;
    DatasetKdeResult density;
    double firstQuartile = 0.0;
    double median = 0.0;
    double thirdQuartile = 0.0;
};

struct ViolinAnalysisResult
{
    StatisticalStatus status = StatisticalStatus::InvalidDataset;
    StatisticalResultProvenance provenance;
    std::vector<ViolinGroupResult> groups;
    double peakDensity = 0.0;
    std::string diagnostic;
    [[nodiscard]] bool IsReady() const noexcept
    { return status == StatisticalStatus::Ready && !groups.empty(); }
};

[[nodiscard]] ViolinAnalysisResult ComputeViolinAnalysis(
    const TypedDataset& dataset, const std::string& valueColumnId,
    const std::optional<std::string>& groupColumnId = std::nullopt,
    KernelDensityBandwidthMode mode =
        KernelDensityBandwidthMode::AutomaticSilverman,
    double manualBandwidth = 0.0, std::size_t segments = 128);

struct RegressionDiagnosticsResult
{
    StatisticalStatus status = StatisticalStatus::InvalidDataset;
    StatisticalResultProvenance provenance;
    LinearRegressionResult regression;
    double meanSquaredError = 0.0; // SSE / n
    double rootMeanSquaredError = 0.0;
    std::optional<double> residualStandardError; // sqrt(SSE / (n - 2))
    std::vector<std::uint64_t> sourceRowIds;
    std::string diagnostic;
    [[nodiscard]] bool IsReady() const noexcept
    { return status == StatisticalStatus::Ready && regression.valid; }
};

[[nodiscard]] RegressionDiagnosticsResult ComputeRegressionDiagnostics(
    const TypedDataset& dataset, const std::string& xColumnId,
    const std::string& yColumnId);

struct ExplicitIntervalObservation
{
    std::uint64_t sourceRowId = 0;
    std::string categoryLabel;
    double x = 0.0;
    double central = 0.0;
    double lower = 0.0;
    double upper = 0.0;
};

struct ExplicitIntervalResult
{
    StatisticalStatus status = StatisticalStatus::InvalidDataset;
    StatisticalResultProvenance provenance;
    std::vector<ExplicitIntervalObservation> observations;
    std::string diagnostic;
    [[nodiscard]] bool IsReady() const noexcept
    { return status == StatisticalStatus::Ready && !observations.empty(); }
};

enum class SummaryIntervalMode : std::uint8_t
{ MeanStandardDeviation, MeanStandardError, MeanConfidence95 };
struct SummaryIntervalResult
{
    StatisticalStatus status = StatisticalStatus::InvalidParameter;
    SummaryIntervalMode mode = SummaryIntervalMode::MeanStandardDeviation;
    std::size_t sampleCount = 0;
    double mean = 0.0, lower = 0.0, upper = 0.0;
    double sampleStandardDeviation = 0.0, standardError = 0.0;
    double criticalValue = 0.0;
    std::string diagnostic;
    [[nodiscard]] bool IsReady() const noexcept
    { return status == StatisticalStatus::Ready; }
};
[[nodiscard]] SummaryIntervalResult ComputeSummaryInterval(
    const TypedDataset& dataset, const std::string& valueColumnId,
    SummaryIntervalMode mode);

[[nodiscard]] ExplicitIntervalResult ResolveExplicitIntervals(
    const TypedDataset& dataset, const std::string& centralColumnId,
    const std::string& lowerColumnId, const std::string& upperColumnId,
    const std::optional<std::string>& categoryColumnId = std::nullopt,
    const std::optional<std::string>& xColumnId = std::nullopt);
}
