#pragma once

#include "DatasetChartAdapter.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace DataModel
{
enum class ResolvedChartPresentationStatus
{
    Ready, InvalidDataset, InvalidMapping, NoValueColumns,
    DuplicateCategoryObservation, UnsupportedGrouping,
    UnsupportedTemporalMapping
};

enum class ResolvedChartValueStatus
{
    Finite, MissingValue, NonFiniteValue, MissingObservation
};

struct ResolvedChartCategory
{
    // Dataset/column-scoped: identical labels in independent Datasets do not
    // imply identical category identity.
    std::string stableIdentity;
    std::string sourceCategoryId;
    std::string displayLabel;
    std::optional<std::size_t> ordinalIndex;
    // Present when the category axis is backed by a numeric X mapping.
    // Renderers consume this value directly instead of reparsing labels.
    std::optional<double> numericX;
    auto operator<=>(const ResolvedChartCategory&) const = default;
};

struct ResolvedChartValue
{
    ResolvedChartValueStatus status =
        ResolvedChartValueStatus::MissingObservation;
    double value = 0.0;
    std::optional<std::uint64_t> sourceRowId;
    std::vector<std::uint64_t> sourceRowIds;
    auto operator<=>(const ResolvedChartValue&) const = default;
};

struct ChartSeriesPresentation
{
    std::string stableSeriesIdentity;
    std::optional<std::string> sourceResourceId;
    std::string sourceColumnId;
    std::string displayName;
    std::optional<std::string> unit;
    std::optional<std::string> partitionColumnId;
    std::optional<std::string> partitionValueId;
    std::optional<std::string> partitionDisplayName;
    std::vector<ResolvedChartValue> alignedValues;
    // Unalignable rows remain explicit instead of receiving an invented key.
    std::vector<std::uint64_t> missingCategoryRowIds;
    auto operator<=>(const ChartSeriesPresentation&) const = default;
};

struct ResolvedChartPresentation
{
    ResolvedChartPresentationStatus status =
        ResolvedChartPresentationStatus::InvalidDataset;
    DatasetChartMapping resolvedMapping;
    std::string xAxisDisplayName;
    std::optional<std::string> xAxisUnit;
    std::string yAxisDisplayName;
    std::optional<std::string> yAxisUnit;
    bool yUnitsCompatible = true;
    std::vector<ResolvedChartCategory> categories;
    std::vector<ChartSeriesPresentation> series;
    // Rows without a usable Group/Series key remain explicit and are never
    // assigned to an invented default partition.
    std::vector<std::uint64_t> missingPartitionRowIds;
    std::string diagnostic;
    [[nodiscard]] bool IsReady() const noexcept
    { return status == ResolvedChartPresentationStatus::Ready; }
    auto operator<=>(const ResolvedChartPresentation&) const = default;
};

// Presentation-only selection layered over a resolved Dataset projection.
// It never owns Dataset values or changes the consumer-owned mapping.
struct DatasetParallelPresentationSelection
{
    DatasetParallelPresentationMode mode =
        DatasetParallelPresentationMode::Combined;
    std::string activeSeriesIdentity;
    auto operator<=>(const DatasetParallelPresentationSelection&) const = default;
};

// Pure derived projection; never a second Dataset or Chart authority.
[[nodiscard]] ResolvedChartPresentation ResolveChartPresentation(
    const TypedDataset& dataset, const DatasetChartMapping& mapping,
    std::optional<std::string> sourceResourceId = std::nullopt);

// Derives a view from an already resolved presentation. Combined and
// Comparison retain deterministic series ordering; Tabbed retains exactly one
// stable series. Invalid/stale identities fail closed rather than selecting a
// different statistical population silently.
[[nodiscard]] ResolvedChartPresentation ResolveParallelChartPresentation(
    const ResolvedChartPresentation& source,
    const DatasetParallelPresentationSelection& selection);

[[nodiscard]] ResolvedChartPresentation ResolveHistogramPresentation(
    const ResolvedChartPresentation& source);
}
