#include "Application/DatasetRegistry.h"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <iomanip>
#include <set>
#include <sstream>

namespace Application
{
DatasetTableDraft::DatasetTableDraft(const DatasetRecord& record)
    :id_(record.id),baseRevision_(record.revision),dataset_(record.dataset){}

DatasetTableEditResult DatasetTableDraft::SetCell(std::size_t row,
    std::size_t column,std::string_view text,bool missing)
{
    if(row>=dataset_.rows.size()||column>=dataset_.columns.size())
        return {DatasetTableEditStatus::InvalidIndex,"cell index is out of range"};
    DataModel::DatasetCell candidate=DataModel::DatasetCell::Missing();
    const auto& definition=dataset_.columns[column];
    if(!missing)switch(definition.valueType)
    {
    case DataModel::DatasetValueType::Numeric:
    {double value=0.0;const auto parsed=std::from_chars(text.data(),
        text.data()+text.size(),value);if(parsed.ec!=std::errc{}||
        parsed.ptr!=text.data()+text.size()||!std::isfinite(value))
        return {DatasetTableEditStatus::InvalidValue,"numeric value is invalid"};
     candidate=DataModel::DatasetCell::Finite(value);break;}
    case DataModel::DatasetValueType::Temporal:
    {std::int64_t value=0;const auto parsed=std::from_chars(text.data(),
        text.data()+text.size(),value);if(parsed.ec!=std::errc{}||
        parsed.ptr!=text.data()+text.size())return {
            DatasetTableEditStatus::InvalidValue,"temporal value is invalid"};
     candidate=DataModel::DatasetCell::Temporal(value);break;}
    case DataModel::DatasetValueType::Categorical:
    case DataModel::DatasetValueType::Ordinal:
        if(std::none_of(definition.categories.begin(),definition.categories.end(),
            [&](const auto& value){return value.id==text;}))return {
                DatasetTableEditStatus::InvalidValue,"category id is not declared"};
        candidate=DataModel::DatasetCell::Category(std::string(text));break;
    case DataModel::DatasetValueType::Textual:
        candidate=DataModel::DatasetCell::Text(std::string(text));break;
    }
    dataset_.rows[row].cells[column]=std::move(candidate);
    return {DatasetTableEditStatus::Success,{}};
}

DatasetTableEditResult DatasetTableDraft::AddRow()
{
    std::uint64_t next=1;for(const auto& row:dataset_.rows)
        next=(std::max)(next,row.stableId+1);
    dataset_.rows.push_back({next,std::vector<DataModel::DatasetCell>(
        dataset_.columns.size(),DataModel::DatasetCell::Missing()),{}});
    return {DatasetTableEditStatus::Success,{}};
}

DatasetTableEditResult DatasetTableDraft::RemoveRow(std::size_t row)
{
    if(row>=dataset_.rows.size())return {DatasetTableEditStatus::InvalidIndex,
        "row index is out of range"};
    dataset_.rows.erase(dataset_.rows.begin()+static_cast<std::ptrdiff_t>(row));
    return {DatasetTableEditStatus::Success,{}};
}

DatasetTableEditResult DatasetTableDraft::RenameColumn(std::size_t column,
    std::string displayName)
{
    if(column>=dataset_.columns.size())return {DatasetTableEditStatus::InvalidIndex,
        "column index is out of range"};
    if(displayName.empty())return {DatasetTableEditStatus::InvalidValue,
        "column name is empty"};
    dataset_.columns[column].displayName=std::move(displayName);
    return {DatasetTableEditStatus::Success,{}};
}

DatasetRegistryResult DatasetTableDraft::Apply(DatasetRegistry& registry) const
{return registry.Replace(id_,baseRevision_,dataset_);}

void SynchronizeDatasetDependencies(DatasetRegistry& registry,
    const DatasetConsumerBindings& bindings)
{
    for(const auto& id:registry.OrderedIds())
        (void)registry.SetDependencies(id,{});
    const auto append=[&](const DatasetId& id,DatasetDependency dependency)
    {
        const auto* record=registry.Resolve(id);if(!record)return;
        auto dependencies=record->dependencies;
        if(std::find(dependencies.begin(),dependencies.end(),dependency)==
            dependencies.end())dependencies.push_back(std::move(dependency));
        (void)registry.SetDependencies(id,std::move(dependencies));
    };
    if(bindings.mainChart)append(*bindings.mainChart,
        {DatasetDependencyKind::MainChart,"main.chart"});
    if(bindings.mainAnalysis)append(*bindings.mainAnalysis,
        {DatasetDependencyKind::MainAnalysis,"main.analysis"});
    if(bindings.statisticalInference)append(*bindings.statisticalInference,
        {DatasetDependencyKind::StatisticalInference,"inference"});
    for(const auto& [card,id]:bindings.dashboardCards)append(id,
        {DatasetDependencyKind::DashboardCard,card});
    for(const auto& [resource,id]:bindings.workflowResources)append(id,
        {DatasetDependencyKind::WorkflowResource,resource.Value()});
}

const DatasetRecord* DatasetRegistry::Resolve(const DatasetId& id) const noexcept
{
    const auto found = records_.find(id);
    return found == records_.end() ? nullptr : &found->second;
}

DatasetRecord* DatasetRegistry::ResolveMutable(const DatasetId& id) noexcept
{
    const auto found = records_.find(id);
    return found == records_.end() ? nullptr : &found->second;
}

std::vector<DatasetId> DatasetRegistry::OrderedIds() const { return order_; }

DatasetRegistryResult DatasetRegistry::Create(DatasetRecord record)
{
    if (!record.id.IsValid()) return {DatasetRegistryStatus::InvalidId,
        "DatasetId is empty."};
    if (!record.dataset.IsValid()) return {DatasetRegistryStatus::InvalidDataset,
        "TypedDataset is invalid."};
    if (records_.contains(record.id)) return {DatasetRegistryStatus::DuplicateId,
        "DatasetId already exists."};
    if (record.revision == 0) record.revision = 1;
    const auto id = record.id;
    records_.emplace(id, std::move(record));
    order_.push_back(id);
    if (!activeId_) activeId_ = id;
    return {DatasetRegistryStatus::Success, {}};
}

DatasetRegistryResult DatasetRegistry::Rename(const DatasetId& id,
    std::wstring displayName)
{
    auto* record = ResolveMutable(id);
    if (!record) return {DatasetRegistryStatus::Missing, "Dataset is missing."};
    if (record->displayName == displayName) return {DatasetRegistryStatus::NoChange,{}};
    record->displayName = std::move(displayName);
    ++record->revision;
    return {DatasetRegistryStatus::Success,{}};
}

DatasetRegistryResult DatasetRegistry::Replace(const DatasetId& id,
    std::uint64_t expectedRevision, DataModel::TypedDataset dataset)
{
    DatasetRegistry candidate=*this;
    auto* record = candidate.ResolveMutable(id);
    if (!record) return {DatasetRegistryStatus::Missing,"Dataset is missing."};
    if(std::any_of(candidate.pipelines_.begin(),candidate.pipelines_.end(),
        [&](const auto& item){return item.second.outputDatasetId==id;}))
        return {DatasetRegistryStatus::Referenced,
            "A materialized transformation output cannot be edited directly."};
    if (record->revision != expectedRevision)
        return {DatasetRegistryStatus::RevisionConflict,"Dataset draft is stale."};
    if (!dataset.IsValid()) return {DatasetRegistryStatus::InvalidDataset,
        "Replacement TypedDataset is invalid."};
    if (record->dataset == dataset) return {DatasetRegistryStatus::NoChange,{}};
    record->dataset = std::move(dataset);
    ++record->revision;
    const auto refreshed=candidate.RefreshTransformationOutputs();
    if(!refreshed.Succeeded()&&refreshed.status!=DatasetRegistryStatus::NoChange)
        return refreshed;
    *this=std::move(candidate);
    return {DatasetRegistryStatus::Success,{}};
}

DatasetRegistryResult DatasetRegistry::Duplicate(const DatasetId& source,
    DatasetId destination, std::wstring displayName)
{
    const auto* record = Resolve(source);
    if (!record) return {DatasetRegistryStatus::Missing,"Source Dataset is missing."};
    DatasetRecord copy{std::move(destination),std::move(displayName),1,
        record->dataset,{}};
    return Create(std::move(copy));
}

DatasetRegistryResult DatasetRegistry::Remove(const DatasetId& id)
{
    const auto found = records_.find(id);
    if (found == records_.end()) return {DatasetRegistryStatus::Missing,
        "Dataset is missing."};
    if (!found->second.dependencies.empty()) return {DatasetRegistryStatus::Referenced,
        "Dataset has dependent consumers."};
    if(std::any_of(pipelines_.begin(),pipelines_.end(),[&](const auto& item)
        {return item.second.sourceDatasetId==id||item.second.outputDatasetId==id;}))
        return {DatasetRegistryStatus::Referenced,
            "Dataset is referenced by a transformation pipeline."};
    records_.erase(found);
    std::erase(order_, id);
    if (activeId_ == id) activeId_ = order_.empty()
        ? std::optional<DatasetId>{} : std::optional<DatasetId>{order_.front()};
    return {DatasetRegistryStatus::Success,{}};
}

DatasetRegistryResult DatasetRegistry::SetActive(std::optional<DatasetId> id)
{
    if (id && !records_.contains(*id)) return {DatasetRegistryStatus::Missing,
        "Active Dataset is missing."};
    if (activeId_ == id) return {DatasetRegistryStatus::NoChange,{}};
    activeId_ = std::move(id);
    return {DatasetRegistryStatus::Success,{}};
}

DatasetRegistryResult DatasetRegistry::SetDependencies(const DatasetId& id,
    std::vector<DatasetDependency> dependencies)
{
    auto* record = ResolveMutable(id);
    if (!record) return {DatasetRegistryStatus::Missing,"Dataset is missing."};
    std::sort(dependencies.begin(),dependencies.end());
    dependencies.erase(std::unique(dependencies.begin(),dependencies.end()),
        dependencies.end());
    if (record->dependencies == dependencies)
        return {DatasetRegistryStatus::NoChange,{}};
    record->dependencies = std::move(dependencies);
    return {DatasetRegistryStatus::Success,{}};
}

const DataModel::TransformationPipeline* DatasetRegistry::ResolvePipeline(
    std::string_view stableId) const noexcept
{
    const auto found=pipelines_.find(std::string(stableId));
    return found==pipelines_.end()?nullptr:&found->second;
}

DatasetRegistryResult DatasetRegistry::RefreshTransformationOutputs()
{
    if(pipelines_.empty())return {DatasetRegistryStatus::NoChange,{}};
    std::vector<DataModel::TransformationPipeline> definitions;
    definitions.reserve(pipelines_.size());
    for(const auto& [_,pipeline]:pipelines_)definitions.push_back(pipeline);
    std::string diagnostic;
    if(DataModel::HasTransformationDependencyCycle(definitions,&diagnostic))
        return {DatasetRegistryStatus::DependencyCycle,std::move(diagnostic)};
    std::set<std::string> complete;
    while(complete.size()<pipelines_.size())
    {
        bool progressed=false;
        for(const auto& [id,pipeline]:pipelines_)
        {
            if(complete.contains(id))continue;
            const auto producer=std::find_if(pipelines_.begin(),pipelines_.end(),
                [&](const auto& item)
                {return item.second.outputDatasetId==pipeline.sourceDatasetId;});
            if(producer!=pipelines_.end()&&!complete.contains(producer->first))continue;
            const auto* source=Resolve(pipeline.sourceDatasetId);
            if(!source)return {DatasetRegistryStatus::InvalidPipeline,
                "Transformation source Dataset is missing."};
            const auto evaluated=DataModel::EvaluateTransformationPipeline(
                source->dataset,pipeline);
            if(!evaluated.IsReady())return {DatasetRegistryStatus::InvalidPipeline,
                evaluated.diagnostics.empty()?"Transformation evaluation failed.":
                    evaluated.diagnostics.front()};
            auto* output=ResolveMutable(pipeline.outputDatasetId);
            if(output)
            {
                if(output->dataset!=evaluated.dataset)
                {output->dataset=evaluated.dataset;++output->revision;}
                output->displayName=pipeline.outputDisplayName;
            }
            else
            {
                DatasetRecord record{pipeline.outputDatasetId,
                    pipeline.outputDisplayName,1,evaluated.dataset,{}};
                records_.emplace(record.id,record);order_.push_back(record.id);
            }
            complete.insert(id);progressed=true;
        }
        if(!progressed)return {DatasetRegistryStatus::DependencyCycle,
            "Transformation dependencies could not be ordered."};
    }
    return {DatasetRegistryStatus::Success,{}};
}

DatasetRegistryResult DatasetRegistry::UpsertPipeline(
    DataModel::TransformationPipeline pipeline)
{
    std::string diagnostic;
    if(!DataModel::ValidateTransformationPipeline(pipeline,diagnostic))
        return {DatasetRegistryStatus::InvalidPipeline,std::move(diagnostic)};
    DatasetRegistry candidate=*this;
    if(const auto current=candidate.pipelines_.find(pipeline.stableId);
        current!=candidate.pipelines_.end()&&
        current->second.outputDatasetId!=pipeline.outputDatasetId)
        return {DatasetRegistryStatus::InvalidPipeline,
            "An existing pipeline cannot change its output Dataset identity."};
    const auto existingOutput=std::find_if(candidate.pipelines_.begin(),
        candidate.pipelines_.end(),[&](const auto& item)
        {return item.second.outputDatasetId==pipeline.outputDatasetId&&
            item.first!=pipeline.stableId;});
    if(existingOutput!=candidate.pipelines_.end())return {
        DatasetRegistryStatus::DuplicateId,
        "Another transformation pipeline owns the output Dataset identity."};
    if(candidate.records_.contains(pipeline.outputDatasetId)&&
        !candidate.pipelines_.contains(pipeline.stableId)&&
        candidate.records_.at(pipeline.outputDatasetId).dataset.origin!=
            DataModel::DatasetOrigin::Derived)return {
        DatasetRegistryStatus::DuplicateId,
        "The output Dataset identity already belongs to a source Dataset."};
    candidate.pipelines_[pipeline.stableId]=std::move(pipeline);
    const auto refreshed=candidate.RefreshTransformationOutputs();
    if(!refreshed.Succeeded()&&refreshed.status!=DatasetRegistryStatus::NoChange)
        return refreshed;
    *this=std::move(candidate);
    return {DatasetRegistryStatus::Success,{}};
}

DatasetRegistryResult DatasetRegistry::RemovePipeline(std::string_view stableId)
{
    const auto found=pipelines_.find(std::string(stableId));
    if(found==pipelines_.end())return {DatasetRegistryStatus::Missing,
        "Transformation pipeline is missing."};
    const auto output=records_.find(found->second.outputDatasetId);
    if(output!=records_.end()&&!output->second.dependencies.empty())return {
        DatasetRegistryStatus::Referenced,
        "Transformation output is still referenced by a consumer."};
    DatasetRegistry candidate=*this;
    const auto outputId=found->second.outputDatasetId;
    candidate.pipelines_.erase(std::string(stableId));
    candidate.records_.erase(outputId);std::erase(candidate.order_,outputId);
    if(candidate.activeId_==outputId)candidate.activeId_=candidate.order_.empty()?
        std::optional<DatasetId>{}:std::optional<DatasetId>{candidate.order_.front()};
    *this=std::move(candidate);return {DatasetRegistryStatus::Success,{}};
}

bool DatasetRegistry::IsValid(std::string* diagnostic) const
{
    if (order_.size() != records_.size())
    { if (diagnostic) *diagnostic="Dataset order is inconsistent."; return false; }
    std::vector<DatasetId> seen;
    for (const auto& id : order_)
    {
        const auto* record=Resolve(id);
        if (!record || !record->dataset.IsValid() || record->revision==0 ||
            std::find(seen.begin(),seen.end(),id)!=seen.end())
        { if(diagnostic)*diagnostic="Dataset record/order is invalid.";return false; }
        seen.push_back(id);
    }
    if (activeId_ && !records_.contains(*activeId_))
    { if(diagnostic)*diagnostic="Active DatasetId is invalid.";return false; }
    std::vector<DataModel::TransformationPipeline> definitions;
    for(const auto& [id,pipeline]:pipelines_)
    {
        std::string pipelineDiagnostic;
        if(id!=pipeline.stableId||
            !DataModel::ValidateTransformationPipeline(pipeline,pipelineDiagnostic)||
            !records_.contains(pipeline.sourceDatasetId)||
            !records_.contains(pipeline.outputDatasetId))
        {if(diagnostic)*diagnostic=pipelineDiagnostic.empty()?
            "Transformation pipeline references are invalid.":pipelineDiagnostic;
         return false;}
        definitions.push_back(pipeline);
    }
    std::string cycleDiagnostic;
    if(DataModel::HasTransformationDependencyCycle(definitions,&cycleDiagnostic))
    {if(diagnostic)*diagnostic=std::move(cycleDiagnostic);return false;}
    return true;
}

DatasetId DeterministicDatasetId(std::string_view location)
{
    // Stable FNV-1a over the legacy document location. This is identity
    // migration, not content deduplication.
    std::uint64_t hash=1469598103934665603ull;
    for (const unsigned char value : location)
    { hash^=value;hash*=1099511628211ull; }
    std::ostringstream text;text<<"dataset."<<std::hex<<std::setw(16)
        <<std::setfill('0')<<hash;
    return {text.str()};
}
}
