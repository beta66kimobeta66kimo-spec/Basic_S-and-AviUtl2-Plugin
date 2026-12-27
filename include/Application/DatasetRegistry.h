#pragma once

#include "TypedDataset.h"
#include "DatasetIdentity.h"
#include "ScientificSettings.h"
#include "DataTransformationPipeline.h"

#include <compare>
#include <stop_token>
#include <array>
#include <cmath>
#include <cstdint>
#include <map>
#include <memory>
#include <span>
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

// Frozen H1 fields. History and workspace snapshots share bytes, never a mutable buffer.
class AnalysisPayload
{
public:
    using Storage = std::vector<std::string>;
    AnalysisPayload() = default;
    AnalysisPayload(Storage fields) {
        if(!fields.empty()) fields_ = std::make_shared<const Storage>(std::move(fields));
    }
    bool empty() const noexcept { return !fields_; }
    const Storage& Fields() const noexcept {
        static const Storage none;
        return fields_ ? *fields_ : none;
    }
    bool operator==(const AnalysisPayload& rhs) const {
        return fields_==rhs.fields_ || Fields()==rhs.Fields();
    }
    auto operator<=>(const AnalysisPayload& rhs) const {
        return Fields()<=>rhs.Fields();
    }
private:
    std::shared_ptr<const Storage> fields_;
};

struct DatasetRecord
{
    DatasetId id;
    std::wstring displayName;
    std::uint64_t revision = 1;
    DataModel::TypedDataset dataset;
    std::vector<DatasetDependency> dependencies;
    // Empty for ordinary datasets. The result table itself lives in dataset.
    AnalysisPayload analysis;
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

// A detached immutable version, captured on the Registry owner's thread.
// Copies share const snapshot data. Capture shares unborrowed row chunks and
// copies metadata/borrowed chunks. Registry access itself is NOT thread safe.
class DatasetReadSnapshot
{
public:
    explicit DatasetReadSnapshot(const DatasetRecord& record)
        : id_(record.id), revision_(record.revision),
          dataset_(std::make_shared<const DataModel::TypedDataset>(record.dataset)) {}
    [[nodiscard]] const DatasetId& Id() const noexcept { return id_; }
    [[nodiscard]] std::uint64_t Revision() const noexcept { return revision_; }
    [[nodiscard]] const DataModel::TypedDataset& Dataset() const noexcept
    { return *dataset_; }
    [[nodiscard]] const DataModel::DatasetCell* Cell(std::size_t row,
        std::size_t column) const noexcept
    {
        if(row>=dataset_->rows.size() || column>=dataset_->rows[row].cells.size())
            return nullptr;
        return &dataset_->rows[row].cells[column];
    }
    [[nodiscard]] std::span<const DataModel::DatasetRow> Rows(
        std::size_t first, std::size_t count) const noexcept
    {
        if(first>=dataset_->rows.size()) return {};
        const auto remaining=dataset_->rows.size()-first;
        // Advance by returned size: a batch never crosses a physical chunk.
        return dataset_->rows.ContiguousRows(first,count<remaining?count:remaining);
    }
    [[nodiscard]] std::optional<std::size_t> ColumnIndex(
        std::string_view stableId) const noexcept
    {
        for(std::size_t i=0;i<dataset_->columns.size();++i)
            if(dataset_->columns[i].id==stableId) return i;
        return std::nullopt;
    }
private:
    DatasetId id_;
    std::uint64_t revision_;
    std::shared_ptr<const DataModel::TypedDataset> dataset_;
};

enum class DatasetTableEditStatus : std::uint8_t
{
    Success, InvalidIndex, InvalidValue, RevisionConflict, Cancelled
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
[[nodiscard]] DatasetTableEditResult ParseDatasetCellText(const DataModel::DatasetColumn&,
    std::string_view text,bool missing,DataModel::DatasetCell& candidate);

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
    [[nodiscard]] DatasetTableEditResult AddColumn(DataModel::DatasetColumn column);
    [[nodiscard]] DatasetTableEditResult RemoveColumn(std::size_t column);
    [[nodiscard]] DatasetTableEditResult SetColumnUnit(std::size_t column,std::optional<std::string> unit);
    [[nodiscard]] DatasetTableEditResult PasteCells(std::size_t firstRow,std::size_t firstColumn,
        const std::vector<std::vector<std::string>>& cells,bool interpretMissingTokens,std::stop_token stop={});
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
    [[nodiscard]] std::optional<DatasetReadSnapshot> Capture(
        const DatasetId& id) const;
    [[nodiscard]] std::vector<DatasetId> OrderedIds() const;
    [[nodiscard]] std::size_t Size() const noexcept { return records_.size(); }
    [[nodiscard]] const std::optional<DatasetId>& ActiveId() const noexcept
    { return activeId_; }

    [[nodiscard]] DatasetRegistryResult Create(DatasetRecord record);
    [[nodiscard]] DatasetRegistryResult RefreshAnalysis(DatasetRecord result);
    [[nodiscard]] DatasetRegistryResult Rename(const DatasetId& id,
        std::wstring displayName);
    [[nodiscard]] DatasetRegistryResult Replace(const DatasetId& id,
        std::uint64_t expectedRevision, DataModel::TypedDataset dataset);
    // Background completion must publish on the owner thread. The content
    // check also rejects revision reuse after Undo or delete/recreate (ABA).
    [[nodiscard]] DatasetRegistryResult Replace(const DatasetReadSnapshot& input,
        DataModel::TypedDataset dataset);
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
    // Rehydrate a saved definition and its materialized output without applying it.
    [[nodiscard]] DatasetRegistryResult RestorePipeline(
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
    [[nodiscard]] DatasetRegistryResult RefreshTransformationOutputs(
        const DatasetRegistry& prior, std::string_view explicitlyApplied = {});
    std::map<DatasetId, DatasetRecord> records_;
    std::vector<DatasetId> order_;
    std::optional<DatasetId> activeId_;
    std::map<std::string, DataModel::TransformationPipeline> pipelines_;
};

// Project-local ICIA source. The three ratio anchors have stable ordinals 1..3.
struct ProbePin {
    double x{},y{};
    bool locked=false,visible=true;
    std::uint32_t id{};
    auto operator<=>(const ProbePin&) const = default;
};
struct HalfLifeBinding {
    double initial=100,period=1;
    std::wstring unit;
    std::vector<ProbePin> points;
    std::array<std::wstring,3> labels{L"t\u00bd",L"2t\u00bd",L"3t\u00bd"};
    std::uint32_t nextId=4;
    auto operator<=>(const HalfLifeBinding&) const = default;
    bool valid() const {
        if(!(initial>0 && std::isfinite(initial) && period>0 && std::isfinite(4*period))
            || unit.size()>64 || points.size()>128 || nextId<4)return false;
        for(auto& label:labels)if(label.empty()||label.size()>16)return false;
        std::uint32_t last=3;
        for(auto& p:points){
            if(p.id<=last||p.id>=nextId||p.x<0||p.y<0||!std::isfinite(p.x)||!std::isfinite(p.y))return false;
            last=p.id;
        }
        return true;
    }
};
// Identity is independent of the current viewport. Only explicit source matches
// may resolve an annotation. Fixed XY is retained, conditions use the current data.
struct ProbeSource {
    std::string chart,dataset,x,y,semantics;
    auto operator<=>(const ProbeSource&) const = default;
};
struct ChartProbe {
    ProbeSource source;
    std::uint64_t revision{};
    std::uint32_t id{};
    double x{},y{};
    std::wstring tick;
    bool locked=false,visible=true;
    // fixed, at-x, at-y, fraction of maximum
    std::string anchor="fixed";
    auto operator<=>(const ChartProbe&) const = default;
};
struct ProbeRange {
    ProbeSource source;
    double left{},right{},bottom{},top{};
    auto operator<=>(const ProbeRange&) const = default;
    bool valid()const{
        return !source.chart.empty()&&!source.dataset.empty()&&!source.x.empty()&&!source.y.empty()&&
            !source.semantics.empty()&&left<right&&bottom<top&&
            std::isfinite(right-left)&&std::isfinite(top-bottom);
    }
};
struct ProbeCollection {
    std::vector<ChartProbe> items;
    std::uint32_t next=1;
    std::vector<ProbeRange> ranges;
    auto operator<=>(const ProbeCollection&) const = default;
    bool valid()const{
        if(!next||items.size()>512||ranges.size()>128)return false;
        for(size_t i=0;i<ranges.size();++i){
            if(!ranges[i].valid())return false;
            for(size_t j=0;j<i;++j)if(ranges[i].source==ranges[j].source)return false;
        }
        std::uint32_t prev=0;
        for(const auto& m:items){
            const auto& s=m.source;
            if(m.id<=prev||m.id>=next||!m.revision||s.chart.empty()||s.dataset.empty()||
               s.x.empty()||s.y.empty()||s.semantics.empty()||!std::isfinite(m.x)||!std::isfinite(m.y)||
               m.tick.size()>48||m.tick.find(L'\0')!=std::wstring::npos)return false;
            if(m.anchor!="fixed"&&m.anchor!="x"&&m.anchor!="y"&&
                !(m.anchor=="ratio"&&m.y>0&&m.y<=1))return false;
            prev=m.id;
        }
        return true;
    }
};
struct DatasetConsumerBindings
{
    std::optional<DatasetId> mainChart;
    std::optional<DatasetId> mainAnalysis;
    std::optional<DatasetId> statisticalInference;
    std::map<std::string, DatasetId> dashboardCards;
    std::map<Workflow::ResourceId, DatasetId> workflowResources;
    HalfLifeBinding halfLife;
    ProbeCollection probes;
    Scientific3D::Settings scientific;
    Scientific3D::Simulation simulation;
    auto operator<=>(const DatasetConsumerBindings&) const = default;
};

// Rebuilds the dependency index from canonical consumer bindings. This is
// derived bookkeeping used for safe deletion, never a second binding authority.
void SynchronizeDatasetDependencies(DatasetRegistry& registry,
    const DatasetConsumerBindings& bindings);

[[nodiscard]] DatasetId DeterministicDatasetId(std::string_view location);
}
