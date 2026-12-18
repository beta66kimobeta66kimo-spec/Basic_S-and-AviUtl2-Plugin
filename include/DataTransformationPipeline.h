#pragma once

#include "DatasetIdentity.h"
#include "DatasetRelationalTransform.h"
#include "DatasetStatistics.h"
#include "TypedDataset.h"

#include <compare>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace DataModel
{
enum class TransformationStepKind : std::uint8_t
{
    MissingValues,
    FilterRows,
    SortRows,
    RemoveDuplicates,
    ConvertType,
    FlagOutliers,
    ZScore,
    MinMax,
    Logarithm,
    CalculatedColumn,
    ScaleOffset,
    BinNumeric,
    JoinDatasets,
    GroupAggregate,
    ParseTemporal,
    CumulativeSum,
    CumulativeProduct,
    ReverseCumulativeSum
};

enum class MissingValueMethod : std::uint8_t
{ Keep, DropRows, ReplaceConstant, ReplaceMean, ReplaceMedian };
enum class FilterCombination : std::uint8_t { All, Any };
enum class SortDirection : std::uint8_t { Ascending, Descending };
enum class MissingSortOrder : std::uint8_t { First, Last };
enum class DuplicateKeep : std::uint8_t { All, First, Last };
enum class StandardDeviationConvention : std::uint8_t { Population, Sample };
enum class LogarithmBase : std::uint8_t { Natural, Base10 };
enum class OutlierRule : std::uint8_t { ZScore, Iqr };

struct TransformationSortKey
{
    std::string columnId;
    SortDirection direction = SortDirection::Ascending;
    MissingSortOrder missingOrder = MissingSortOrder::Last;
    auto operator<=>(const TransformationSortKey&) const = default;
};

struct TransformationStep
{
    std::string stableId;
    TransformationStepKind kind = TransformationStepKind::MissingValues;
    bool enabled = true;
    std::vector<std::string> columnIds;

    MissingValueMethod missingMethod = MissingValueMethod::Keep;
    double constant = 0.0;
    std::vector<DatasetFilterSpecification> filters;
    FilterCombination filterCombination = FilterCombination::All;
    std::vector<TransformationSortKey> sortKeys;
    DuplicateKeep duplicateKeep = DuplicateKeep::All;
    DatasetValueType targetType = DatasetValueType::Numeric;

    std::string outputColumnId;
    std::string outputDisplayName;
    std::optional<std::string> outputUnit;
    StandardDeviationConvention standardDeviation =
        StandardDeviationConvention::Population;
    double outputMinimum = 0.0;
    double outputMaximum = 1.0;
    LogarithmBase logarithmBase = LogarithmBase::Natural;
    std::string expression;
    double scale = 1.0;
    double offset = 0.0;
    std::vector<double> binEdges;
    OutlierRule outlierRule = OutlierRule::ZScore;
    double threshold = 3.0;

    DatasetJoinSpecification join;
    DatasetGroupedAggregationSpecification grouping;
    DatasetTemporalParseSpecification temporal;

    auto operator<=>(const TransformationStep&) const = default;
};

struct TransformationPipeline
{
    std::string stableId;
    DatasetId sourceDatasetId;
    DatasetId outputDatasetId;
    std::wstring outputDisplayName;
    std::vector<TransformationStep> steps;
    // Appended to preserve source compatibility with the existing aggregate
    // initialization order used by legacy single-source pipelines.
    std::optional<DatasetId> secondarySourceDatasetId;
    auto operator<=>(const TransformationPipeline&) const = default;
};

enum class TransformationStatus : std::uint8_t
{
    Ready,
    InvalidPipeline,
    MissingSource,
    MissingColumn,
    IncompatibleType,
    InvalidParameter,
    EvaluationFailed,
    Cycle
};

struct TransformationStepResult
{
    std::string stepId;
    TransformationStatus status = TransformationStatus::InvalidPipeline;
    std::string diagnostic;
    std::size_t inputRows = 0;
    std::size_t outputRows = 0;
    std::size_t modifiedCells = 0;
    std::size_t addedColumns = 0;
    auto operator<=>(const TransformationStepResult&) const = default;
};

struct TransformationResult
{
    TransformationStatus status = TransformationStatus::InvalidPipeline;
    TypedDataset dataset;
    std::vector<TransformationStepResult> steps;
    std::vector<std::string> diagnostics;
    std::size_t inputRows = 0;
    std::size_t outputRows = 0;
    std::size_t inputColumns = 0;
    std::size_t outputColumns = 0;
    [[nodiscard]] bool IsReady() const noexcept
    { return status == TransformationStatus::Ready && dataset.IsValid(); }
};

[[nodiscard]] bool ValidateTransformationPipeline(
    const TransformationPipeline&, std::string& diagnostic);
[[nodiscard]] TransformationResult EvaluateTransformationPipeline(
    const TypedDataset& source, const TransformationPipeline& pipeline);
[[nodiscard]] TransformationResult EvaluateTransformationPipeline(
    const TypedDataset& source, const TypedDataset* secondary,
    const TransformationPipeline& pipeline);
// Evaluates exactly the first stepCount ordered steps through the same
// production evaluator.  Editors use this derived result as the authoritative
// input schema for inserting or editing a downstream step.
[[nodiscard]] TransformationResult EvaluateTransformationPipelinePrefix(
    const TypedDataset& source, const TypedDataset* secondary,
    const TransformationPipeline& pipeline, std::size_t stepCount);
[[nodiscard]] bool HasTransformationDependencyCycle(
    const std::vector<TransformationPipeline>& pipelines,
    std::string* diagnostic = nullptr);
}
