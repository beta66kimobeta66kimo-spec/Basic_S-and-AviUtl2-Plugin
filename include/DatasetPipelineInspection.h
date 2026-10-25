#pragma once

#include "ResolvedAnalysisData.h"

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace DataModel
{
enum class DatasetPipelineStageKind
{
    Original,
    Derived,
    Filtered,
    GroupedAggregated,
    ChartMapping
};

enum class DatasetPipelineStageStatus
{
    Inactive,
    Ready,
    Invalid
};

enum class DatasetAnalysisRole
{
    Source,
    DerivedInput,
    DerivedOutput,
    FilterPredicate,
    GroupDimension,
    AggregateValue,
    AggregateOutput
};

struct DatasetPipelinePreviewRow
{
    std::uint64_t stableRowId = 0;
    std::vector<std::uint64_t> sourceRowIds;
    std::string groupIdentity;
    std::vector<DatasetCell> cells;
};

// A bounded, derived inspection view. It deliberately does not own a full
// Dataset copy and is never serialized or used as a runtime data authority.
struct DatasetPipelinePreview
{
    std::vector<DatasetColumn> columns;
    std::vector<DatasetPipelinePreviewRow> rows;
    std::size_t totalColumnCount = 0;
    std::size_t totalRowCount = 0;
    bool columnsTruncated = false;
    bool rowsTruncated = false;
};

struct DatasetPipelineStage
{
    DatasetPipelineStageKind kind = DatasetPipelineStageKind::Original;
    DatasetPipelineStageStatus status = DatasetPipelineStageStatus::Inactive;
    bool selectedForChart = false;
    std::size_t inputRowCount = 0;
    std::size_t inputColumnCount = 0;
    std::size_t outputRowCount = 0;
    std::size_t outputColumnCount = 0;
    std::string diagnostic;
    DatasetPipelinePreview preview;
};

struct DatasetColumnSemanticRole
{
    std::string columnId;
    std::string displayName;
    DatasetValueType physicalType = DatasetValueType::Numeric;
    DatasetColumnRole storageRole = DatasetColumnRole::Value;
    std::vector<DatasetAnalysisRole> analysisRoles;
    std::vector<DatasetChartMappingRole> chartRoles;
};

struct DatasetPipelineInspection
{
    std::string datasetIdentity;
    DatasetChartSource selectedSource = DatasetChartSource::Original;
    std::vector<DatasetPipelineStage> stages;
    std::vector<DatasetColumnSemanticRole> columns;
    DatasetChartMappingValidation mappingValidation;
};

[[nodiscard]] DatasetPipelineInspection InspectDatasetPipeline(
    const TypedDataset& materializedDataset,
    const std::optional<DatasetFilterSpecification>& filter,
    const std::optional<DatasetGroupingSpecification>& grouping,
    const std::vector<DatasetOperationSpecification>& operations,
    const DatasetChartMapping& mapping,
    std::size_t maximumPreviewRows = 12,
    std::size_t maximumPreviewColumns = 12);
}
