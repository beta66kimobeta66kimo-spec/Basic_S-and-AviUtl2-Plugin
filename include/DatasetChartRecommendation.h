#pragma once

#include "ChartType.h"
#include "DatasetChartAdapter.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace DataModel
{
enum class DatasetCompatibility
{
    Direct,
    Mappable,
    Transformable,
    Incompatible
};

enum class RecommendationChartKind
{
    Bar,
    Line,
    Scatter,
    Pie,
    Rose,
    BoxPlot,
    Heatmap,
    NormalDistribution,
    KernelDensity,
    Histogram,
    GroupedBar,
    StackedBar,
    ViolinPlot,
    DensityPlot,
    Ecdf,
    ScatterMatrix,
    ParallelCoordinates
};

enum class ChartAvailability { Available, PlannedUnsupported };

enum class RecommendationVariableRole
{
    X,
    Y,
    Value,
    Category,
    Group,
    Series,
    Time,
    Label,
    Facet,
    MatrixValue
};

enum class DatasetTransformation
{
    None,
    TemporalAxisProjection,
    NumericMatrixProjection,
    NormalParameterEstimation,
    KernelDensityEstimation,
    HistogramBinning
};

enum class RecommendationReasonCode
{
    ExistingMappingValid,
    ExistingMappingInvalid,
    DeterministicRoleMapping,
    ExplicitMappingRequired,
    MultipleNumericCandidates,
    MissingNumericColumn,
    MissingCategoryColumn,
    InsufficientFiniteValues,
    MissingValuesPresent,
    NonFiniteValuesPresent,
    OrdinalOrderPreserved,
    TemporalSemanticsPreserved,
    GroupingOpportunityAvailable,
    TransformationRequired,
    UnsupportedTransformation,
    InvalidDataset,
    EmptyDataset
};

struct DatasetRecognitionProfile
{
    bool valid = false;
    std::size_t rowCount = 0;
    std::size_t columnCount = 0;
    std::size_t numericColumnCount = 0;
    std::size_t categoricalColumnCount = 0;
    std::size_t ordinalColumnCount = 0;
    std::size_t temporalColumnCount = 0;
    std::size_t textualColumnCount = 0;
    std::size_t missingCellCount = 0;
    std::size_t nonFiniteCellCount = 0;
    std::size_t finiteNumericCellCount = 0;
    DatasetOrigin origin = DatasetOrigin::Raw;
    bool hasSourceProvenance = false;
    bool hasGroupingOpportunity = false;
    std::vector<std::string> numericColumnIds;
    std::vector<std::string> categoryColumnIds;
    std::vector<std::string> temporalColumnIds;
};

struct ChartVariableRequirement
{
    RecommendationVariableRole role = RecommendationVariableRole::Value;
    std::vector<DatasetValueType> acceptedTypes;
    std::vector<DatasetColumnRole> preferredSemanticRoles;
    std::size_t minimumVariables = 1;
    std::size_t maximumVariables = 1;
    bool optional = false;
};

struct ChartRequirement
{
    RecommendationChartKind chart = RecommendationChartKind::Bar;
    ChartAvailability availability = ChartAvailability::Available;
    std::optional<ChartType> runtimeChartType;
    std::int32_t runtimeSubtype = 0;
    std::size_t minimumRows = 1;
    bool supportsMultipleSeries = false;
    bool categoryGroupingAllowed = false;
    DatasetTransformation requiredTransformation = DatasetTransformation::None;
    std::vector<ChartVariableRequirement> variables;
};

struct SuggestedColumnBinding
{
    RecommendationVariableRole role = RecommendationVariableRole::Value;
    std::string columnId;

    auto operator<=>(const SuggestedColumnBinding&) const = default;
};

struct ChartRecommendation
{
    RecommendationChartKind chart = RecommendationChartKind::Bar;
    DatasetCompatibility compatibility = DatasetCompatibility::Incompatible;
    std::vector<SuggestedColumnBinding> suggestedMappings;
    std::vector<RecommendationReasonCode> missingRequirements;
    DatasetTransformation requiredTransformation = DatasetTransformation::None;
    std::string explanation;
    std::vector<RecommendationReasonCode> reasonCodes;
};

struct DatasetChartMappingCandidate
{
    DatasetChartMapping mapping;
    DatasetChartMappingValidation validation;

    [[nodiscard]] bool IsValid() const noexcept
    { return validation.IsValid(); }
};

[[nodiscard]] DatasetRecognitionProfile RecognizeDataset(
    const TypedDataset& dataset);

// The catalog includes future identities, but only Available entries are
// executable recommendation candidates.
[[nodiscard]] std::span<const ChartRequirement> ChartRequirementCatalog() noexcept;

// Pure query: neither the Dataset nor a supplied mapping is modified.
[[nodiscard]] std::vector<ChartRecommendation> RecommendCharts(
    const TypedDataset& dataset,
    const std::optional<DatasetChartMapping>& existingMapping = std::nullopt);

// Produces a detached candidate. The supplied mapping and Dataset remain
// unchanged until a consumer explicitly applies the returned value.
[[nodiscard]] DatasetChartMappingCandidate BuildDatasetChartMappingCandidate(
    const TypedDataset& dataset, const DatasetChartMapping& current,
    std::span<const SuggestedColumnBinding> suggestions);
}
