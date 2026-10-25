#pragma once

#include "DatasetStatistics.h"
#include "ResolvedChartPresentation.h"

#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <string>
#include <vector>

namespace Statistics
{
enum class DistributionKind : std::uint8_t
{
    Normal,
    StudentT,
    ChiSquare,
    FisherF
};

struct DistributionParameters
{
    DistributionKind kind = DistributionKind::Normal;
    double location = 0.0;
    double scale = 1.0;
    double degreesOfFreedom = 1.0;
    double numeratorDegreesOfFreedom = 1.0;
    double denominatorDegreesOfFreedom = 1.0;
};

struct ProbabilityResult
{
    bool valid = false;
    double value = std::numeric_limits<double>::quiet_NaN();
    std::string diagnostic;
};

[[nodiscard]] bool ValidateDistribution(
    const DistributionParameters& parameters, std::string& diagnostic) noexcept;
[[nodiscard]] ProbabilityResult ProbabilityDensity(
    const DistributionParameters& parameters, double x) noexcept;
[[nodiscard]] ProbabilityResult CumulativeProbability(
    const DistributionParameters& parameters, double x) noexcept;
[[nodiscard]] ProbabilityResult SurvivalProbability(
    const DistributionParameters& parameters, double x) noexcept;
[[nodiscard]] ProbabilityResult Quantile(
    const DistributionParameters& parameters, double probability) noexcept;

enum class InferenceMethod : std::uint8_t
{
    OneSampleMeanInterval,
    WelchMeanDifferenceInterval,
    PairedMeanDifferenceInterval,
    WilsonProportionInterval,
    OneSampleTTest,
    WelchTTest,
    PairedTTest,
    PooledTTest,
    ChiSquareGoodnessOfFit,
    ChiSquareIndependence
};

enum class AlternativeHypothesis : std::uint8_t
{
    TwoSided,
    Less,
    Greater
};

enum class StatisticalResultStatus : std::uint8_t
{
    Ready,
    InvalidParameter,
    InsufficientSample,
    DegenerateSample,
    MissingColumn,
    IncompatibleType,
    InvalidPairing,
    NumericalFailure
};

struct ConfidenceInterval
{
    double level = 0.95;
    double lower = 0.0;
    double upper = 0.0;
};

struct StatisticalEstimate
{
    std::string id;
    double value = 0.0;
};

// Numerical values and stable identifiers are authoritative. Localization and
// number formatting belong to presentation adapters, never this result DTO.
struct StatisticalResult
{
    StatisticalResultStatus status = StatisticalResultStatus::InvalidParameter;
    InferenceMethod method = InferenceMethod::OneSampleMeanInterval;
    std::string sourceDatasetId;
    std::vector<std::string> sourceColumnIds;
    std::size_t sampleSize = 0;
    std::size_t secondSampleSize = 0;
    std::size_t excludedObservations = 0;
    std::vector<StatisticalEstimate> estimates;
    std::optional<double> standardError;
    std::optional<double> testStatistic;
    std::optional<double> degreesOfFreedom;
    std::optional<double> pValue;
    std::optional<double> effectSize;
    std::optional<ConfidenceInterval> confidenceInterval;
    AlternativeHypothesis alternative = AlternativeHypothesis::TwoSided;
    double nullValue = 0.0;
    std::vector<std::string> assumptions;
    std::vector<std::string> diagnostics;
    std::vector<std::string> warnings;

    [[nodiscard]] bool IsReady() const noexcept
    { return status == StatisticalResultStatus::Ready; }
};

struct NumericSample
{
    std::string sourceDatasetId;
    std::string sourceColumnId;
    std::vector<std::uint64_t> rowIds;
    std::vector<double> values;
    std::size_t excludedObservations = 0;
};

struct PairedNumericSample
{
    std::string sourceDatasetId;
    std::string firstColumnId;
    std::string secondColumnId;
    std::vector<std::uint64_t> rowIds;
    std::vector<double> first;
    std::vector<double> second;
    std::size_t excludedPairs = 0;
};

[[nodiscard]] std::optional<NumericSample> ExtractNumericSample(
    const DataModel::TypedDataset& dataset, const std::string& columnId,
    std::string& diagnostic);
[[nodiscard]] std::optional<PairedNumericSample> ExtractPairedNumericSample(
    const DataModel::TypedDataset& dataset, const std::string& firstColumnId,
    const std::string& secondColumnId, std::string& diagnostic);

[[nodiscard]] StatisticalResult OneSampleMeanConfidenceInterval(
    const NumericSample& sample, double confidenceLevel = 0.95);
[[nodiscard]] StatisticalResult WelchMeanDifferenceConfidenceInterval(
    const NumericSample& first, const NumericSample& second,
    double confidenceLevel = 0.95);
[[nodiscard]] StatisticalResult PairedMeanDifferenceConfidenceInterval(
    const PairedNumericSample& sample, double confidenceLevel = 0.95);
[[nodiscard]] StatisticalResult WilsonProportionConfidenceInterval(
    std::size_t successes, std::size_t sampleSize,
    double confidenceLevel = 0.95);

[[nodiscard]] StatisticalResult OneSampleTTest(const NumericSample& sample,
    double nullMean = 0.0,
    AlternativeHypothesis alternative = AlternativeHypothesis::TwoSided,
    double confidenceLevel = 0.95);
[[nodiscard]] StatisticalResult WelchTTest(const NumericSample& first,
    const NumericSample& second, double nullDifference = 0.0,
    AlternativeHypothesis alternative = AlternativeHypothesis::TwoSided,
    double confidenceLevel = 0.95);
[[nodiscard]] StatisticalResult PairedTTest(const PairedNumericSample& sample,
    double nullDifference = 0.0,
    AlternativeHypothesis alternative = AlternativeHypothesis::TwoSided,
    double confidenceLevel = 0.95);
[[nodiscard]] StatisticalResult PooledTTest(const NumericSample& first,
    const NumericSample& second, double nullDifference = 0.0,
    AlternativeHypothesis alternative = AlternativeHypothesis::TwoSided,
    double confidenceLevel = 0.95);

[[nodiscard]] StatisticalResult ChiSquareGoodnessOfFitTest(
    const std::vector<double>& observed, const std::vector<double>& expected);
[[nodiscard]] StatisticalResult ChiSquareIndependenceTest(
    const std::vector<std::vector<double>>& observed);

// Read-only adapter for the existing Error Bar chart contract. Results remain
// the semantic authority; this presentation is rebuilt and never persisted.
[[nodiscard]] DataModel::ResolvedChartPresentation
BuildConfidenceIntervalPresentation(
    const std::vector<StatisticalResult>& results);
}
