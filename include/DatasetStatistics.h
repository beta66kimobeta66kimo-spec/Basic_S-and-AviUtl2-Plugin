#pragma once

#include "TypedDataset.h"

#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <vector>

namespace DataModel
{
enum class StatisticalStatus : std::uint8_t
{
    Ready,
    InvalidDataset,
    MissingColumn,
    IncompatibleType,
    EmptySelection,
    InsufficientSample,
    InvalidParameter,
    DuplicateIdentity,
    DependencyInvalid,
    Cancelled
};

enum class MissingValuePolicy : std::uint8_t
{
    Exclude,
    Fail
};

// Quantiles use the deterministic Hyndman/Fan type-7 convention used by R's
// default and many spreadsheet packages: h=(n-1)*p with linear interpolation.
struct DescriptiveStatisticsResult
{
    StatisticalStatus status = StatisticalStatus::InvalidDataset;
    std::string diagnostic;
    std::string sourceDatasetId;
    std::string sourceColumnId;
    MissingValuePolicy missingPolicy = MissingValuePolicy::Exclude;
    std::vector<double> requestedPercentiles;
    std::size_t count = 0;
    std::size_t validCount = 0;
    std::size_t missingCount = 0;
    std::size_t nonFiniteCount = 0;
    std::size_t invalidCount = 0;
    double sum = 0.0;
    double mean = 0.0;
    double median = 0.0;
    double minimum = 0.0;
    double maximum = 0.0;
    double range = 0.0;
    std::optional<double> populationVariance;
    std::optional<double> sampleVariance;
    std::optional<double> populationStandardDeviation;
    std::optional<double> sampleStandardDeviation;
    std::optional<double> firstQuartile;
    std::optional<double> thirdQuartile;
    std::optional<double> interquartileRange;
    // Bias-corrected Fisher-Pearson sample skewness (requires n >= 3).
    std::optional<double> sampleSkewness;
    // Bias-corrected excess kurtosis (requires n >= 4; normal == 0).
    std::optional<double> sampleExcessKurtosis;
    std::vector<double> quantiles;
    [[nodiscard]] bool IsReady() const noexcept
    { return status == StatisticalStatus::Ready; }
};

struct StatisticsExecutionControl
{
    std::function<bool()> cancelled;
    std::function<void(std::size_t,std::size_t)> progress;
};

[[nodiscard]] DescriptiveStatisticsResult ComputeDescriptiveStatistics(
    const TypedDataset& dataset, const std::string& columnId,
    const std::vector<double>& percentiles = {0.25, 0.5, 0.75},
    MissingValuePolicy policy = MissingValuePolicy::Exclude,
    const std::vector<std::uint64_t>* selectedRows = nullptr,
    const StatisticsExecutionControl* execution = nullptr);

enum class DatasetFilterComparison : std::uint8_t
{
    Equal,
    NotEqual,
    Less,
    LessOrEqual,
    Greater,
    GreaterOrEqual,
    IsMissing,
    IsNotMissing
};

struct DatasetFilterSpecification
{
    std::string columnId;
    DatasetFilterComparison comparison = DatasetFilterComparison::Equal;
    DatasetCell operand;
    auto operator<=>(const DatasetFilterSpecification&) const = default;
};

struct DatasetRowSelection
{
    StatisticalStatus status = StatisticalStatus::InvalidDataset;
    std::string diagnostic;
    std::string sourceDatasetId;
    DatasetFilterSpecification specification;
    std::vector<std::uint64_t> sourceRowIds;
    [[nodiscard]] bool IsReady() const noexcept
    { return status == StatisticalStatus::Ready; }
};

[[nodiscard]] DatasetRowSelection FilterDatasetRows(
    const TypedDataset& dataset, const DatasetFilterSpecification& filter);

enum class DatasetAggregationKind : std::uint8_t
{
    Count,
    Sum,
    Mean,
    Minimum,
    Maximum,
    SampleStandardDeviation
};

struct DatasetGroupingSpecification
{
    std::string dimensionColumnId;
    std::string valueColumnId;
    DatasetAggregationKind aggregation = DatasetAggregationKind::Mean;
    bool includeMissingGroup = false;
    auto operator<=>(const DatasetGroupingSpecification&) const = default;
};

struct DatasetGroupResult
{
    std::string stableIdentity;
    DatasetCell key;
    std::string displayLabel;
    std::vector<std::uint64_t> sourceRowIds;
    DatasetCell value;
    std::size_t validCount = 0;
    std::size_t missingCount = 0;
    auto operator<=>(const DatasetGroupResult&) const = default;
};

struct DatasetAggregationResult
{
    StatisticalStatus status = StatisticalStatus::InvalidDataset;
    std::string diagnostic;
    std::string sourceDatasetId;
    DatasetGroupingSpecification specification;
    std::vector<DatasetGroupResult> groups;
    [[nodiscard]] bool IsReady() const noexcept
    { return status == StatisticalStatus::Ready; }
};

[[nodiscard]] DatasetAggregationResult AggregateDatasetGroups(
    const TypedDataset& dataset, const DatasetGroupingSpecification& spec);

enum class DerivedColumnOperationKind : std::uint8_t
{
    AddConstant,
    SubtractConstant,
    MultiplyConstant,
    DivideConstant,
    AddColumns,
    SubtractColumns,
    MultiplyColumns,
    DivideColumns,
    MeanCenter
};

struct DatasetOperationSpecification
{
    std::string operationId;
    DerivedColumnOperationKind kind = DerivedColumnOperationKind::AddConstant;
    std::vector<std::string> inputColumnIds;
    double constant = 0.0;
    MissingValuePolicy missingPolicy = MissingValuePolicy::Exclude;
    std::string outputColumnId;
    std::string outputDisplayName;
    std::optional<std::string> outputUnit;
    auto operator<=>(const DatasetOperationSpecification&) const = default;
};

struct DerivedDatasetResult
{
    StatisticalStatus status = StatisticalStatus::InvalidDataset;
    std::string diagnostic;
    TypedDataset dataset;
    std::vector<std::uint64_t> sourceRowIds;
    [[nodiscard]] bool IsReady() const noexcept
    { return status == StatisticalStatus::Ready; }
};

[[nodiscard]] DerivedDatasetResult DeriveDatasetColumn(
    const TypedDataset& source, const DatasetOperationSpecification& spec);

[[nodiscard]] bool ValidateDatasetOperation(
    const TypedDataset& source, const DatasetOperationSpecification& spec,
    std::string& diagnostic);
}
