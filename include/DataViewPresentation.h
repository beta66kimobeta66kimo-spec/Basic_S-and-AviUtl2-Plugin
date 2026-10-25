#pragma once

#include "ResolvedChartPresentation.h"
#include "ResolvedAnalysisData.h"

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace DataModel
{
enum class DataViewResolutionStatus
{
    Ready,
    InvalidDataset,
    MissingDimension,
    UnsupportedDimension,
    InvalidSelection,
    EmptySelection,
    ChartResolutionFailed
};

struct DataViewPartition
{
    std::string stableIdentity;
    std::string displayLabel;
    std::vector<std::uint64_t> sourceRowIds;
    bool missing = false;
    auto operator<=>(const DataViewPartition&) const = default;
};

struct DataViewResolution
{
    DataViewResolutionStatus status = DataViewResolutionStatus::InvalidDataset;
    std::string dimensionColumnId;
    std::vector<DataViewPartition> partitions;
    std::string selectedPartitionIdentity;
    std::string diagnostic;
    [[nodiscard]] bool IsReady() const noexcept
    { return status == DataViewResolutionStatus::Ready; }
};

// Pure derived navigation model. It stores stable source row IDs only and
// never clones, sorts, or mutates the canonical Dataset.
[[nodiscard]] DataViewResolution ResolveDataViewPartitions(
    const TypedDataset& dataset, const DatasetChartMapping& mapping);

// Resolves only the selected partition through the normal chart mapping. The
// source Dataset remains canonical; the bounded row subset is ephemeral.
[[nodiscard]] ResolvedChartPresentation ResolveSelectedDataViewPresentation(
    const TypedDataset& dataset, const DatasetChartMapping& mapping,
    std::optional<std::string> sourceResourceId = std::nullopt);

// Shared endpoint selection for Standalone, Workflow Preview and export.
[[nodiscard]] ResolvedChartPresentation ResolveDatasetChartView(
    const TypedDataset& dataset, const DatasetChartMapping& mapping,
    std::optional<std::string> sourceResourceId = std::nullopt);

// Analysis-aware shared endpoint used by Standalone, Workflow Preview and
// export.  It resolves the selected transient Dataset before Data View and
// chart mapping, so all consumers observe identical semantics.
[[nodiscard]] ResolvedChartPresentation ResolveDatasetChartView(
    const TypedDataset& dataset,
    const std::optional<DatasetFilterSpecification>& filter,
    const std::optional<DatasetGroupingSpecification>& grouping,
    const std::vector<DatasetOperationSpecification>& operations,
    const DatasetChartMapping& mapping,
    std::optional<std::string> sourceResourceId = std::nullopt,
    ResolvedAnalysisData* resolvedAnalysis = nullptr);
}
