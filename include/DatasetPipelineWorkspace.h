#pragma once

#include "DatasetPipelineInspection.h"

#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace DataModel
{
struct DatasetPipelineStageResult
{
    DatasetPipelineStageKind kind = DatasetPipelineStageKind::Original;
    DatasetPipelineStageStatus status = DatasetPipelineStageStatus::Invalid;
    TypedDataset dataset;
    std::vector<ResolvedAnalysisRowProvenance> provenance;
    std::string diagnostic;
    [[nodiscard]] bool IsReady() const noexcept
    { return status == DatasetPipelineStageStatus::Ready; }
};

[[nodiscard]] DatasetPipelineStageResult ResolveDatasetPipelineStage(
    const TypedDataset& dataset,
    const std::optional<DatasetFilterSpecification>& filter,
    const std::optional<DatasetGroupingSpecification>& grouping,
    const std::vector<DatasetOperationSpecification>& operations,
    const DatasetChartMapping& mapping, DatasetPipelineStageKind stage);

struct DatasetPipelineCellDifference
{
    std::uint64_t beforeRowId = 0;
    std::uint64_t afterRowId = 0;
    std::string rowIdentity;
    std::string columnId;
    DatasetCell before;
    DatasetCell after;
    std::optional<double> numericDelta;
};

struct DatasetPipelineAggregateRowSummary
{
    std::string groupIdentity;
    std::size_t sourceObservationCount = 0;
    std::vector<std::uint64_t> sourceRowIds;
};

struct DatasetPipelineComparison
{
    DatasetPipelineStageKind beforeStage = DatasetPipelineStageKind::Original;
    DatasetPipelineStageKind afterStage = DatasetPipelineStageKind::Original;
    DatasetPipelineStageStatus beforeStatus = DatasetPipelineStageStatus::Invalid;
    DatasetPipelineStageStatus afterStatus = DatasetPipelineStageStatus::Invalid;
    std::size_t beforeRows = 0, afterRows = 0;
    std::size_t beforeColumns = 0, afterColumns = 0;
    std::vector<std::string> addedColumnIds;
    std::vector<std::string> removedColumnIds;
    std::vector<std::string> sharedColumnIds;
    std::size_t matchedRows = 0;
    std::size_t addedRows = 0;
    std::size_t removedRows = 0;
    std::vector<DatasetPipelineCellDifference> changedCells;
    bool changesTruncated = false;
    bool aggregateLevelComparison = false;
    bool oneToOneComparisonUnavailable = false;
    std::vector<DatasetPipelineAggregateRowSummary> beforeAggregateRows;
    std::vector<DatasetPipelineAggregateRowSummary> afterAggregateRows;
    bool aggregateRowsTruncated = false;
    std::string diagnostic;
    [[nodiscard]] bool IsReady() const noexcept
    {
        return beforeStatus == DatasetPipelineStageStatus::Ready &&
            afterStatus == DatasetPipelineStageStatus::Ready;
    }
};

[[nodiscard]] DatasetPipelineComparison CompareDatasetPipelineStages(
    const TypedDataset& dataset,
    const std::optional<DatasetFilterSpecification>& filter,
    const std::optional<DatasetGroupingSpecification>& grouping,
    const std::vector<DatasetOperationSpecification>& operations,
    const DatasetChartMapping& mapping, DatasetPipelineStageKind before,
    DatasetPipelineStageKind after, std::size_t maximumChangedCells = 200);

enum class DatasetAnalysisOperationKind
{
    Source, Derived, Filter, Group, Aggregate, ChartMapping
};

struct DatasetAnalysisOperationEntry
{
    DatasetAnalysisOperationKind kind = DatasetAnalysisOperationKind::Source;
    std::string stableIdentity;
    std::string displayName;
    std::vector<std::string> inputColumnIds;
    std::vector<std::string> outputColumnIds;
    std::string parameters;
    std::size_t executionOrder = 0;
    bool active = true;
    bool valid = true;
    std::string diagnostic;
};

[[nodiscard]] std::vector<DatasetAnalysisOperationEntry>
BuildDatasetAnalysisOperations(
    const TypedDataset& dataset,
    const std::optional<DatasetFilterSpecification>& filter,
    const std::optional<DatasetGroupingSpecification>& grouping,
    const std::vector<DatasetOperationSpecification>& operations,
    const DatasetChartMapping& mapping);

enum class DatasetDelimitedFormat { Csv, Tsv };

struct DatasetDelimitedExportOptions
{
    DatasetDelimitedFormat format = DatasetDelimitedFormat::Csv;
    bool includeUtf8Bom = false;
    std::string missingToken = "<missing>";
    std::string undefinedToken = "<undefined>";
    std::string absentToken = "<absent>";
    bool includeHeaders = true;
};

enum class DatasetDelimitedExportStatus
{
    Success, InvalidDataset, InvalidOptions, DestinationExists, IoError
};

struct DatasetDelimitedExportResult
{
    DatasetDelimitedExportStatus status = DatasetDelimitedExportStatus::IoError;
    std::string diagnostic;
    [[nodiscard]] bool IsSuccess() const noexcept
    { return status == DatasetDelimitedExportStatus::Success; }
};

[[nodiscard]] DatasetDelimitedExportResult SerializeDatasetDelimited(
    const TypedDataset& dataset, const DatasetDelimitedExportOptions& options,
    std::string& utf8Bytes);

[[nodiscard]] DatasetDelimitedExportResult WriteDatasetDelimitedFile(
    const TypedDataset& dataset, const DatasetDelimitedExportOptions& options,
    const std::filesystem::path& destination, bool overwrite);
}
