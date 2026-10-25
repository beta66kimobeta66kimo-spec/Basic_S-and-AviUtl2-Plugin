#pragma once

#include "DatasetChartAdapter.h"
#include "DatasetStatistics.h"

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace DataModel
{
enum class ResolvedAnalysisDataStatus
{
    Ready,
    InvalidDataset,
    MissingSpecification,
    InvalidDerivedOperation,
    InvalidFilter,
    InvalidGrouping,
    EmptyResult
};

// Provenance is deliberately separate from TypedDataset row identity.  An
// aggregate row can represent many observations and must never masquerade as
// one original source row.
struct ResolvedAnalysisRowProvenance
{
    std::uint64_t resultRowId = 0;
    std::vector<std::uint64_t> sourceRowIds;
    std::string groupIdentity;
    auto operator<=>(const ResolvedAnalysisRowProvenance&) const = default;
};

struct ResolvedAnalysisData
{
    ResolvedAnalysisDataStatus status =
        ResolvedAnalysisDataStatus::InvalidDataset;
    DatasetChartSource source = DatasetChartSource::Original;
    TypedDataset dataset;
    std::vector<ResolvedAnalysisRowProvenance> provenance;
    std::string diagnostic;

    [[nodiscard]] bool IsReady() const noexcept
    { return status == ResolvedAnalysisDataStatus::Ready; }
};

// The materialized Dataset may contain PR #101 derived columns.  Resolution
// reconstructs the original source columns, replays ordered operations, then
// applies filtering and optional explicit grouping deterministically.
[[nodiscard]] ResolvedAnalysisData ResolveAnalysisData(
    const TypedDataset& materializedDataset,
    const std::optional<DatasetFilterSpecification>& filter,
    const std::optional<DatasetGroupingSpecification>& grouping,
    const std::vector<DatasetOperationSpecification>& operations,
    DatasetChartSource source);
}
