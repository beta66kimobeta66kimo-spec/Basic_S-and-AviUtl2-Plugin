#pragma once

#include "TypedDataset.h"
#include "XYDataModel.h"

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace DataModel
{
enum class DatasetChartMappingMode { Auto, Explicit };
enum class DatasetSemanticPresentationMode { Auto, Custom, Hidden };
enum class DatasetParallelPresentationMode { Combined, Tabbed, Comparison };
enum class DatasetTabType { Series, DataView };
enum class DatasetViewOrdering { SourceOrder, KeyAscending };
enum class DatasetMissingKeyPolicy { Exclude, SeparateTab };
enum class DatasetViewTransitionEffect { None, Crossfade, Slide, Reveal };
enum class DatasetBarLayoutMode { Grouped, Stacked };
enum class DatasetHistogramMode { None, Frequency, RelativeFrequency, Density };
// Consumer-owned selection of the reproducible Dataset view supplied to chart
// mapping.  The selected result is derived transiently from the canonical
// Dataset and its analysis specifications; it is never another data authority.
enum class DatasetChartSource
{
    Original,
    Filtered,
    Derived,
    GroupedAggregated
};

struct DatasetSeriesLabelOverride
{
    std::string valueColumnId;
    std::string displayName;
    auto operator<=>(const DatasetSeriesLabelOverride&) const = default;
};

enum class DatasetChartMappingRole
{
    X,
    Y,
    Value,
    Category,
    Group,
    Series,
    Time,
    Label,
    Facet
};

struct DatasetChartMapping
{
    DatasetChartMappingMode mode = DatasetChartMappingMode::Auto;
    std::string xColumnId;
    std::string yColumnId;
    std::string groupColumnId;
    // yColumnId remains the primary Y/value selection for source and project
    // compatibility. Additional values are distinct selections, not aliases
    // of the primary value.
    std::vector<std::string> additionalValueColumnIds;
    std::string categoryColumnId;
    std::string seriesColumnId;
    std::string timeColumnId;
    std::string labelColumnId;
    std::string facetColumnId;
    // Legend policy belongs to the consumer-owned mapping. Derived labels are
    // never serialized; Custom stores only stable value-column overrides.
    DatasetSemanticPresentationMode legendMode =
        DatasetSemanticPresentationMode::Auto;
    std::vector<DatasetSeriesLabelOverride> seriesLabelOverrides;
    DatasetParallelPresentationMode parallelPresentationMode =
        DatasetParallelPresentationMode::Combined;
    std::string activeSeriesIdentity;
    DatasetTabType tabType = DatasetTabType::Series;
    std::string dataViewDimensionColumnId;
    std::string activeDataViewIdentity;
    DatasetViewOrdering dataViewOrdering = DatasetViewOrdering::SourceOrder;
    DatasetMissingKeyPolicy dataViewMissingKeyPolicy =
        DatasetMissingKeyPolicy::Exclude;
    DatasetViewTransitionEffect dataViewTransitionEffect =
        DatasetViewTransitionEffect::Crossfade;
    std::uint32_t dataViewTransitionDurationMilliseconds = 300;
    int dataViewTransitionEasing = 3;
    DatasetBarLayoutMode barLayoutMode = DatasetBarLayoutMode::Grouped;
    DatasetHistogramMode histogramMode = DatasetHistogramMode::None;
    std::size_t histogramBinCount = 10;
    std::vector<double> histogramEdges;
    // Appended to preserve existing aggregate initialization of the mature
    // mapping contract.  This selects a transient analysis result and never
    // owns Dataset observations.
    DatasetChartSource source = DatasetChartSource::Original;

    auto operator<=>(const DatasetChartMapping&) const = default;
};

struct DatasetChartMappingBinding
{
    DatasetChartMappingRole role = DatasetChartMappingRole::Value;
    std::string columnId;

    auto operator<=>(const DatasetChartMappingBinding&) const = default;
};

enum class DatasetChartMappingValidationStatus
{
    Valid,
    InvalidDataset,
    MissingRequiredSelection,
    MissingColumn,
    IncompatibleColumn,
    DuplicateColumnSelection,
    ConflictingRoleSelection,
    InvalidPresentationSettings
};

struct DatasetChartMappingValidation
{
    DatasetChartMappingValidationStatus status =
        DatasetChartMappingValidationStatus::InvalidDataset;
    std::vector<DatasetChartMappingBinding> resolvedBindings;
    std::string diagnostic;
    // Structured context keeps invalid persisted selections discoverable in
    // editors without making presentation code parse the diagnostic string.
    std::string conflictingColumnId;
    std::string conflictingColumnDisplayName;
    std::vector<DatasetChartMappingRole> conflictingRoles;
    std::string resolutionHint;

    [[nodiscard]] bool IsValid() const noexcept
    { return status == DatasetChartMappingValidationStatus::Valid; }
};

// Validates role/type compatibility without converting physical values.
// Multiple value selections preserve caller order and stable column IDs.
[[nodiscard]] DatasetChartMappingValidation ValidateDatasetChartMapping(
    const TypedDataset& dataset, const DatasetChartMapping& mapping);

enum class DatasetChartAdaptationStatus
{
    Ready,
    InvalidDataset,
    MissingXColumn,
    MissingYColumn,
    MissingGroupColumn,
    IncompatibleColumn,
    UnsupportedMultipleValueColumns,
    UnsupportedSemanticMapping,
    NoFinitePoints
};

struct DatasetChartSegment
{
    std::string seriesId;
    DataSeries data;
    std::vector<std::uint64_t> sourceRowIds;
};

struct DatasetChartData
{
    DatasetChartMapping resolvedMapping;
    std::vector<DatasetChartSegment> segments;
    std::size_t finitePointCount = 0;
};

struct DatasetChartAdaptation
{
    DatasetChartAdaptationStatus status =
        DatasetChartAdaptationStatus::InvalidDataset;
    std::optional<DatasetChartData> data;
    std::string diagnostic;

    [[nodiscard]] bool IsReady() const noexcept
    {
        return status == DatasetChartAdaptationStatus::Ready && data.has_value();
    }
};

// Auto mapping is schema-semantic: parametric t,x,y prefers x/y; otherwise
// IndependentVariable/DependentVariable are selected. Column order is only a
// deterministic tie-breaker and is never used to repair an invalid Explicit
// mapping.
[[nodiscard]] std::optional<DatasetChartMapping> ResolveAutomaticChartMapping(
    const TypedDataset& dataset) noexcept;

// Consumer-side conversion. Each output segment contains only finite points.
// Invalid rows and provenance changes terminate a segment, so Line consumers
// cannot bridge gaps or relation branches. Row order is never sorted.
[[nodiscard]] DatasetChartAdaptation AdaptDatasetForChart(
    const TypedDataset& dataset, const DatasetChartMapping& mapping);
}
