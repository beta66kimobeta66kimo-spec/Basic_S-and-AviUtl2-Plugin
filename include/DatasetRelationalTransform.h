#pragma once

#include "DatasetStatistics.h"
#include "TypedDataset.h"

#include <compare>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace DataModel
{
enum class DatasetRelationalStatus : std::uint8_t
{
    Ready,
    InvalidDataset,
    MissingColumn,
    IncompatibleType,
    InvalidParameter,
    MissingSecondaryInput,
    EvaluationFailed
};

enum class DatasetJoinMode : std::uint8_t { Inner, Left };

struct DatasetJoinSpecification
{
    DatasetJoinMode mode = DatasetJoinMode::Inner;
    std::vector<std::string> leftKeyColumnIds;
    std::vector<std::string> rightKeyColumnIds;
    std::string rightColumnIdSuffix = ".right";
    std::string rightDisplayNameSuffix = " (right)";
    // Missing keys deliberately never compare equal in the v1 contract.
    bool matchMissingKeys = false;
    auto operator<=>(const DatasetJoinSpecification&) const = default;
};

struct DatasetJoinResult
{
    DatasetRelationalStatus status = DatasetRelationalStatus::InvalidDataset;
    std::string diagnostic;
    TypedDataset dataset;
    std::size_t matchedRows = 0;
    std::size_t unmatchedLeftRows = 0;
    [[nodiscard]] bool IsReady() const noexcept
    { return status == DatasetRelationalStatus::Ready && dataset.IsValid(); }
};

[[nodiscard]] DatasetJoinResult JoinDatasets(const TypedDataset& left,
    const TypedDataset& right, const DatasetJoinSpecification& specification,
    std::string outputDatasetId, std::string transformationId);

enum class GroupAggregationKind : std::uint8_t
{
    CountRows,
    CountValid,
    Sum,
    Mean,
    Minimum,
    Maximum,
    Median
};

struct GroupAggregationSpecification
{
    GroupAggregationKind kind = GroupAggregationKind::CountRows;
    std::string valueColumnId;
    std::string outputColumnId;
    std::string outputDisplayName;
    MissingValuePolicy missingPolicy = MissingValuePolicy::Exclude;
    auto operator<=>(const GroupAggregationSpecification&) const = default;
};

struct DatasetGroupedAggregationSpecification
{
    std::vector<std::string> groupColumnIds;
    std::vector<GroupAggregationSpecification> aggregations;
    bool includeMissingGroups = false;
    auto operator<=>(const DatasetGroupedAggregationSpecification&) const = default;
};

struct DatasetGroupedAggregationResult
{
    DatasetRelationalStatus status = DatasetRelationalStatus::InvalidDataset;
    std::string diagnostic;
    TypedDataset dataset;
    [[nodiscard]] bool IsReady() const noexcept
    { return status == DatasetRelationalStatus::Ready && dataset.IsValid(); }
};

[[nodiscard]] DatasetGroupedAggregationResult AggregateDatasetGroups(
    const TypedDataset& source,
    const DatasetGroupedAggregationSpecification& specification,
    std::string outputDatasetId, std::string transformationId);

enum class TemporalInputFormat : std::uint8_t
{
    IsoDate,
    IsoLocalDateTime,
    IsoUtcDateTime
};

struct DatasetTemporalParseSpecification
{
    std::string sourceColumnId;
    std::string outputColumnId;
    std::string outputDisplayName;
    TemporalInputFormat format = TemporalInputFormat::IsoDate;
    MissingValuePolicy missingPolicy = MissingValuePolicy::Exclude;
    auto operator<=>(const DatasetTemporalParseSpecification&) const = default;
};

struct DatasetTemporalParseResult
{
    DatasetRelationalStatus status = DatasetRelationalStatus::InvalidDataset;
    std::string diagnostic;
    TypedDataset dataset;
    [[nodiscard]] bool IsReady() const noexcept
    { return status == DatasetRelationalStatus::Ready && dataset.IsValid(); }
};

[[nodiscard]] DatasetTemporalParseResult ParseDatasetTemporalColumn(
    const TypedDataset& source,
    const DatasetTemporalParseSpecification& specification,
    std::string outputDatasetId, std::string transformationId);

struct DatasetTemporalAnalysis
{
    DatasetRelationalStatus status = DatasetRelationalStatus::InvalidDataset;
    std::string diagnostic;
    std::vector<std::uint64_t> orderedRowIds;
    std::vector<std::uint64_t> duplicateRowIds;
    std::vector<std::uint64_t> gapAfterRowIds;
    std::vector<std::int64_t> intervals;
    std::size_t missingCount = 0;
    [[nodiscard]] bool IsReady() const noexcept
    { return status == DatasetRelationalStatus::Ready; }
};

[[nodiscard]] DatasetTemporalAnalysis AnalyzeDatasetTemporalColumn(
    const TypedDataset& source, const std::string& columnId,
    std::optional<std::int64_t> expectedInterval = std::nullopt);
}
