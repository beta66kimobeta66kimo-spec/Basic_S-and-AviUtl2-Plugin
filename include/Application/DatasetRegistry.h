#pragma once

#include "TypedDataset.h"
#include "DatasetIdentity.h"
#include "DataTransformationPipeline.h"

#include <compare>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "Workflow/WorkflowIdentity.h"

namespace Application
{
using DatasetId = DataModel::DatasetId;

enum class DatasetDependencyKind : std::uint8_t
{
    MainChart,
    MainAnalysis,
    DashboardCard,
    WorkflowResource,
    StatisticalInference
};

struct DatasetDependency
{
    DatasetDependencyKind kind = DatasetDependencyKind::MainChart;
    std::string ownerId;
    auto operator<=>(const DatasetDependency&) const = default;
};

struct DatasetRecord
{
    DatasetId id;
    std::wstring displayName;
    std::uint64_t revision = 1;
    DataModel::TypedDataset dataset;
    std::vector<DatasetDependency> dependencies;
    auto operator<=>(const DatasetRecord&) const = default;
};

enum class DatasetRegistryStatus : std::uint8_t
{
    Success,
    NoChange,
    InvalidId,
    InvalidDataset,
    DuplicateId,
    Missing,
    Referenced,
    RevisionConflict,
    InvalidPipeline,
    DependencyCycle
};

struct DatasetRegistryResult
{
    DatasetRegistryStatus status = DatasetRegistryStatus::InvalidDataset;
    std::string diagnostic;
    [[nodiscard]] bool Succeeded() const noexcept
    { return status == DatasetRegistryStatus::Success; }
};

class DatasetRegistry;

enum class DatasetTableEditStatus : std::uint8_t
{
    Success, InvalidIndex, InvalidValue, RevisionConflict
};

struct DatasetTableEditResult
{
    DatasetTableEditStatus status=DatasetTableEditStatus::InvalidValue;
    std::string diagnostic;
    [[nodiscard]] bool Succeeded() const noexcept
    {return status==DatasetTableEditStatus::Success;}
};

// Editor-local draft. It never mutates the registry until Apply() performs
// the optimistic revision check and atomic replacement.
class DatasetTableDraft
{
public:
    explicit DatasetTableDraft(const DatasetRecord& record);
    [[nodiscard]] const DatasetId& Id() const noexcept{return id_;}
    [[nodiscard]] std::uint64_t BaseRevision() const noexcept{return baseRevision_;}
    [[nodiscard]] const DataModel::TypedDataset& Dataset() const noexcept{return dataset_;}
    [[nodiscard]] DatasetTableEditResult SetCell(std::size_t row,
        std::size_t column,std::string_view text,bool missing=false);
    [[nodiscard]] DatasetTableEditResult AddRow();
    [[nodiscard]] DatasetTableEditResult RemoveRow(std::size_t row);
    [[nodiscard]] DatasetTableEditResult RenameColumn(std::size_t column,
        std::string displayName);
    [[nodiscard]] DatasetRegistryResult Apply(DatasetRegistry& registry) const;
private:
    DatasetId id_;
    std::uint64_t baseRevision_=0;
    DataModel::TypedDataset dataset_;
};

class DatasetRegistry
{
public:
    [[nodiscard]] const DatasetRecord* Resolve(const DatasetId& id) const noexcept;
    [[nodiscard]] std::vector<DatasetId> OrderedIds() const;
    [[nodiscard]] std::size_t Size() const noexcept { return records_.size(); }
    [[nodiscard]] const std::optional<DatasetId>& ActiveId() const noexcept
    { return activeId_; }

    [[nodiscard]] DatasetRegistryResult Create(DatasetRecord record);
    [[nodiscard]] DatasetRegistryResult Rename(const DatasetId& id,
        std::wstring displayName);
    [[nodiscard]] DatasetRegistryResult Replace(const DatasetId& id,
        std::uint64_t expectedRevision, DataModel::TypedDataset dataset);
    [[nodiscard]] DatasetRegistryResult Duplicate(const DatasetId& source,
        DatasetId destination, std::wstring displayName);
    [[nodiscard]] DatasetRegistryResult Remove(const DatasetId& id);
    [[nodiscard]] DatasetRegistryResult SetActive(std::optional<DatasetId> id);
    [[nodiscard]] DatasetRegistryResult SetDependencies(const DatasetId& id,
        std::vector<DatasetDependency> dependencies);
    [[nodiscard]] const DataModel::TransformationPipeline* ResolvePipeline(
        std::string_view stableId) const noexcept;
    [[nodiscard]] DatasetRegistryResult UpsertPipeline(
        DataModel::TransformationPipeline pipeline);
    [[nodiscard]] DatasetRegistryResult RemovePipeline(std::string_view stableId);
    [[nodiscard]] const std::map<std::string,
        DataModel::TransformationPipeline>& Pipelines() const noexcept
    { return pipelines_; }
    [[nodiscard]] bool IsValid(std::string* diagnostic = nullptr) const;

    [[nodiscard]] const std::map<DatasetId, DatasetRecord>& Records() const noexcept
    { return records_; }
    auto operator<=>(const DatasetRegistry&) const = default;

private:
    [[nodiscard]] DatasetRecord* ResolveMutable(const DatasetId& id) noexcept;
    [[nodiscard]] DatasetRegistryResult RefreshTransformationOutputs();
    std::map<DatasetId, DatasetRecord> records_;
    std::vector<DatasetId> order_;
    std::optional<DatasetId> activeId_;
    std::map<std::string, DataModel::TransformationPipeline> pipelines_;
};

struct DatasetConsumerBindings
{
    std::optional<DatasetId> mainChart;
    std::optional<DatasetId> mainAnalysis;
    std::optional<DatasetId> statisticalInference;
    std::map<std::string, DatasetId> dashboardCards;
    std::map<Workflow::ResourceId, DatasetId> workflowResources;
    auto operator<=>(const DatasetConsumerBindings&) const = default;
};

// Rebuilds the dependency index from canonical consumer bindings. This is
// derived bookkeeping used for safe deletion, never a second binding authority.
void SynchronizeDatasetDependencies(DatasetRegistry& registry,
    const DatasetConsumerBindings& bindings);

[[nodiscard]] DatasetId DeterministicDatasetId(std::string_view location);
}
