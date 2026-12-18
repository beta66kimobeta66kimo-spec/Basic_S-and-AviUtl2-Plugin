#include "../OrderedFilterPolicy.h"
#include "Application/DatasetRegistry.h"
#include "Application/FormulaTransaction.h"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <iomanip>
#include <set>
#include <sstream>

namespace Application
{
DatasetTableEditResult ParseDatasetCellText(const DataModel::DatasetColumn& definition,
    std::string_view text,bool missing,DataModel::DatasetCell& candidate)
{
    candidate=DataModel::DatasetCell::Missing();
    if(!missing)switch(definition.valueType)
    {
    case DataModel::DatasetValueType::Int64:
    {
        std::int64_t value=0;
        const auto parsed=std::from_chars(text.data(),text.data()+text.size(),value);
        if(parsed.ec!=std::errc{} || parsed.ptr!=text.data()+text.size())
            return {DatasetTableEditStatus::InvalidValue,"Int64 value is invalid or out of range"};
        candidate=DataModel::DatasetCell::Integer(value);break;
    }
    case DataModel::DatasetValueType::Boolean:
        if(text=="true" || text=="1") candidate=DataModel::DatasetCell::Boolean(true);
        else if(text=="false" || text=="0") candidate=DataModel::DatasetCell::Boolean(false);
        else return {DatasetTableEditStatus::InvalidValue,"Boolean requires true, false, 1 or 0"};
        break;
    case DataModel::DatasetValueType::Numeric:
    {std::int64_t exact=0;
     const auto integer=std::from_chars(text.data(),text.data()+text.size(),exact);
     if(integer.ptr==text.data()+text.size() &&
        (integer.ec==std::errc::result_out_of_range || exact>9007199254740992LL || exact<-9007199254740992LL))
        return {DatasetTableEditStatus::InvalidValue,"Integer text exceeds exact Float64 range; use an Int64 column"};
     double value=0.0;const auto parsed=std::from_chars(text.data(),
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
    return {DatasetTableEditStatus::Success,{}};
}

DatasetTableDraft::DatasetTableDraft(const DatasetRecord& record)
    :id_(record.id),baseRevision_(record.revision),dataset_(record.dataset){}

DatasetTableEditResult DatasetTableDraft::SetCell(std::size_t row,
    std::size_t column,std::string_view text,bool missing)
{
    if(row>=dataset_.rows.size()||column>=dataset_.columns.size())
        return {DatasetTableEditStatus::InvalidIndex,"cell index is out of range"};
    DataModel::DatasetCell candidate;
    const auto parsed=ParseDatasetCellText(dataset_.columns[column],text,missing,candidate);
    if(!parsed.Succeeded())return parsed;
    auto edited=std::as_const(dataset_.rows)[row];
    edited.cells[column]=std::move(candidate);
    dataset_.rows.ReplaceRow(row,std::move(edited));
    return {DatasetTableEditStatus::Success,{}};
}

DatasetTableEditResult DatasetTableDraft::AddRow()
{
    std::uint64_t next=1;for(const auto& row:std::as_const(dataset_.rows))
    {
        if(row.stableId==(std::numeric_limits<std::uint64_t>::max)())
            return {DatasetTableEditStatus::InvalidValue,"row identity space exhausted"};
        next=(std::max)(next,row.stableId+1);
    }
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

DatasetTableEditResult DatasetTableDraft::AddColumn(DataModel::DatasetColumn column)
{
    auto candidate=dataset_;
    candidate.schemaVersion=DataModel::kTypedDatasetSchemaVersion;
    candidate.columns.push_back(std::move(column));
    // Validate metadata before copying any row payload.
    auto schema=candidate;schema.rows.clear();
    if(!schema.IsValid())return {DatasetTableEditStatus::InvalidValue,"Column identity or metadata is invalid"};
    for(std::size_t row=0;row<candidate.rows.size();++row)
    {
        auto changed=std::as_const(candidate.rows)[row];
        changed.cells.push_back(DataModel::DatasetCell::Missing());
        candidate.rows.ReplaceRow(row,std::move(changed));
    }
    dataset_=std::move(candidate);return {DatasetTableEditStatus::Success,{}};
}
DatasetTableEditResult DatasetTableDraft::RemoveColumn(std::size_t column)
{
    if(column>=dataset_.columns.size())return {DatasetTableEditStatus::InvalidIndex,"Column index is out of range"};
    if(dataset_.columns.size()==1)return {DatasetTableEditStatus::InvalidValue,"A Dataset must retain at least one column"};
    auto candidate=dataset_;candidate.columns.erase(candidate.columns.begin()+static_cast<std::ptrdiff_t>(column));
    for(std::size_t row=0;row<candidate.rows.size();++row)
    {
        auto changed=std::as_const(candidate.rows)[row];
        changed.cells.erase(changed.cells.begin()+static_cast<std::ptrdiff_t>(column));
        candidate.rows.ReplaceRow(row,std::move(changed));
    }
    dataset_=std::move(candidate);return {DatasetTableEditStatus::Success,{}};
}
DatasetTableEditResult DatasetTableDraft::SetColumnUnit(std::size_t column,std::optional<std::string> unit)
{
    if(column>=dataset_.columns.size())return {DatasetTableEditStatus::InvalidIndex,"Column index is out of range"};
    if(unit && unit->empty())unit.reset();
    dataset_.schemaVersion=DataModel::kTypedDatasetSchemaVersion;
    dataset_.columns[column].unit=std::move(unit);
    return {DatasetTableEditStatus::Success,{}};
}

DatasetRegistryResult DatasetTableDraft::Apply(DatasetRegistry& registry) const
{return registry.Replace(id_,baseRevision_,dataset_);}

DatasetTableEditResult DatasetTableDraft::PasteCells(std::size_t firstRow,std::size_t firstColumn,
    const std::vector<std::vector<std::string>>& cells,bool interpretMissingTokens,std::stop_token stop)
{
    const DatasetTableEditResult cancelled{DatasetTableEditStatus::Cancelled,"Paste cancelled"};
    if(stop.stop_requested())return cancelled;
    if(cells.empty() || cells.front().empty() || firstRow>dataset_.rows.size() ||
       firstColumn>=dataset_.columns.size() || cells.front().size()>dataset_.columns.size()-firstColumn)
        return {DatasetTableEditStatus::InvalidIndex,"Paste does not fit the selected columns"};
    for(const auto& row:cells){
        if(stop.stop_requested())return cancelled;
        if(row.size()!=cells.front().size())
            return {DatasetTableEditStatus::InvalidValue,"Paste must be rectangular"};
    }
    if(cells.size()>(std::numeric_limits<std::size_t>::max)()-firstRow)
        return {DatasetTableEditStatus::InvalidValue,"Paste row count overflow"};
    const auto end=firstRow+cells.size();
    if(end>dataset_.rows.size() && (end>1'000'000 || end>4'000'000/dataset_.columns.size()))
        return {DatasetTableEditStatus::InvalidValue,"Paste expansion exceeds the table budget"};
    auto candidate=*this;
    std::uint64_t next=0;
    if(end>candidate.dataset_.rows.size())
    {
        for(const auto& row:std::as_const(candidate.dataset_.rows)){
            if(stop.stop_requested())return cancelled;
            next=(std::max)(next,row.stableId);
        }
        if(end-candidate.dataset_.rows.size()>(std::numeric_limits<std::uint64_t>::max)()-next)
            return {DatasetTableEditStatus::InvalidValue,"Row identity space exhausted"};
        candidate.dataset_.rows.reserve(end);
    }
    // Keep the original shared until every value validates. Never borrow a mutable COW row.
    auto& rows=candidate.dataset_.rows;
    for(std::size_t row=0;row<cells.size();++row){
        const auto index=firstRow+row;
        const bool append=index==rows.size();
        std::optional<DataModel::DatasetRow> changed;
        if(append)changed.emplace(DataModel::DatasetRow{++next,std::vector<DataModel::DatasetCell>(
            dataset_.columns.size(),DataModel::DatasetCell::Missing()),{}});
        for(std::size_t column=0;column<cells[row].size();++column){
            if(column%256==0&&stop.stop_requested())return cancelled;
            const auto& text=cells[row][column];
            const auto j=firstColumn+column;
            DataModel::DatasetCell cell;
            const auto edited=ParseDatasetCellText(dataset_.columns[j],text,
                interpretMissingTokens&&(text.empty()||text=="<missing>"),cell);
            if(!edited.Succeeded())return {edited.status,"Paste rejected atomically at row "+std::to_string(row+1)+
                ", column "+std::to_string(column+1)+": "+edited.diagnostic};
            if(!changed){
                const auto& original=std::as_const(rows)[index];
                const auto& old=original.cells[j];
                if(old==cell&&std::signbit(old.value)==std::signbit(cell.value))continue;
                changed=original;
            }
            changed->cells[j]=std::move(cell);
        }
        if(append)rows.push_back(std::move(*changed));
        else if(changed)rows.ReplaceRow(index,std::move(*changed));
    }
    if(stop.stop_requested())return cancelled;
    dataset_=std::move(candidate.dataset_);return {DatasetTableEditStatus::Success,{}};
}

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

std::optional<DatasetReadSnapshot> DatasetRegistry::Capture(const DatasetId& id) const
{
    const auto* record=Resolve(id);
    if(!record) return std::nullopt;
    return DatasetReadSnapshot(*record);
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

DatasetRegistryResult DatasetRegistry::RefreshAnalysis(DatasetRecord result)
{
    const auto* old=Resolve(result.id);
    if(!old || old->analysis.empty() || result.analysis.empty() || old->dataset.lineage.empty() ||
        result.dataset.lineage.empty() || old->dataset.lineage.front().sourceDatasetId!=result.dataset.lineage.front().sourceDatasetId ||
        old->revision==std::numeric_limits<std::uint64_t>::max() || !result.dataset.IsValid())
        return {DatasetRegistryStatus::RevisionConflict,"Invalid analysis replacement"};
    auto candidate=*this;
    auto& target=*candidate.ResolveMutable(result.id);
    target.dataset=std::move(result.dataset);
    target.analysis=std::move(result.analysis);
    ++target.revision;
    auto status=candidate.RefreshTransformationOutputs(*this);
    if(!status.Succeeded() && status.status!=DatasetRegistryStatus::NoChange)return status;
    *this=std::move(candidate);
    return {DatasetRegistryStatus::Success,{}};
}

DatasetRegistryResult DatasetRegistry::Rename(const DatasetId& id,
    std::wstring displayName)
{
    auto* record = ResolveMutable(id);
    if (!record) return {DatasetRegistryStatus::Missing, "Dataset is missing."};
    if (record->displayName == displayName) return {DatasetRegistryStatus::NoChange,{}};
    if(record->revision==(std::numeric_limits<std::uint64_t>::max)())
        return {DatasetRegistryStatus::RevisionConflict,"Dataset revision space exhausted."};
    record->displayName = std::move(displayName);
    ++record->revision;
    return {DatasetRegistryStatus::Success,{}};
}

DatasetRegistryResult DatasetRegistry::Replace(const DatasetId& id,
    std::uint64_t expectedRevision, DataModel::TypedDataset dataset)
{
    auto* record = ResolveMutable(id);
    if (!record) return {DatasetRegistryStatus::Missing,"Dataset is missing."};
    if(std::any_of(pipelines_.begin(),pipelines_.end(),
        [&](const auto& item){return item.second.outputDatasetId==id;}))
        return {DatasetRegistryStatus::Referenced,
            "A materialized transformation output cannot be edited directly."};
    if (record->revision != expectedRevision)
        return {DatasetRegistryStatus::RevisionConflict,"Dataset draft is stale."};
    if (!dataset.IsValid()) return {DatasetRegistryStatus::InvalidDataset,
        "Replacement TypedDataset is invalid."};
    if(!record->analysis.empty())return {DatasetRegistryStatus::Referenced,"Duplicate the analysis before editing its values."};
    if (record->dataset == dataset) return {DatasetRegistryStatus::NoChange,{}};
    if(record->revision==(std::numeric_limits<std::uint64_t>::max)())
        return {DatasetRegistryStatus::RevisionConflict,"Dataset revision space exhausted."};
    // With no dependent pipeline evaluation, publication is a non-allocating
    // move. Do not copy every unrelated Dataset merely to replace one record.
    const bool formulas=Research::HasFormula(dataset)||std::any_of(records_.begin(),records_.end(),
        [](auto& pair){return Research::HasFormula(pair.second.dataset);});
    if(pipelines_.empty()&&!formulas)
    {
        record->dataset=std::move(dataset);
        ++record->revision;
        return {DatasetRegistryStatus::Success,{}};
    }
    DatasetRegistry candidate=*this;
    record=candidate.ResolveMutable(id);
    record->dataset = std::move(dataset);
    ++record->revision;
    if(formulas){
        auto result=Research::Refresh(candidate.records_,records_,id);
        if(!result.Succeeded())return result;
    }
    const auto refreshed=candidate.RefreshTransformationOutputs(*this);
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

DatasetRegistryResult DatasetRegistry::Replace(const DatasetReadSnapshot& input,
    DataModel::TypedDataset dataset)
{
    const auto* current=Resolve(input.Id());
    if(!current) return {DatasetRegistryStatus::Missing,"Dataset is missing."};
    if(current->revision!=input.Revision() || current->dataset!=input.Dataset())
        return {DatasetRegistryStatus::RevisionConflict,"Snapshot input is stale."};
    return Replace(input.Id(),input.Revision(),std::move(dataset));
}

DatasetRegistryResult DatasetRegistry::Remove(const DatasetId& id)
{
    const auto found = records_.find(id);
    if (found == records_.end()) return {DatasetRegistryStatus::Missing,
        "Dataset is missing."};
    for(const auto& [key,r]:records_)
        if(!r.analysis.empty() && !r.dataset.lineage.empty() && r.dataset.lineage.front().sourceDatasetId==id.value)
            return {DatasetRegistryStatus::Referenced,"Remove dependent saved analyses first."};
    if (!found->second.dependencies.empty()) return {DatasetRegistryStatus::Referenced,
        "Dataset has dependent consumers."};
    if(std::any_of(pipelines_.begin(),pipelines_.end(),[&](const auto& item)
        {return item.second.sourceDatasetId==id||item.second.outputDatasetId==id;}))
        return {DatasetRegistryStatus::Referenced,
            "Dataset is referenced by a transformation pipeline."};
    for(const auto& [key,r]:records_)if(key!=id&&Research::HasFormula(r.dataset)){
        try{
            for(const auto& def:Research::Definitions(r.dataset))
                if(def.formula.dataset==id&&def.update==Statistics::Update::Live)
                    return {DatasetRegistryStatus::Referenced,"A Live formula requires this dataset."};
        }catch(const std::exception& e){return {DatasetRegistryStatus::InvalidPipeline,e.what()};}
    }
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

DatasetRegistryResult DatasetRegistry::RestorePipeline(DataModel::TransformationPipeline pipeline)
{
    std::string diagnostic;
    if(!DataModel::ValidateTransformationPipeline(pipeline,diagnostic))
        return {DatasetRegistryStatus::InvalidPipeline,diagnostic};
    const auto* output=Resolve(pipeline.outputDatasetId);
    if(!output || output->dataset.origin!=DataModel::DatasetOrigin::Derived ||
       !Resolve(pipeline.sourceDatasetId) ||
       (pipeline.secondarySourceDatasetId && !Resolve(*pipeline.secondarySourceDatasetId)) ||
       pipelines_.contains(pipeline.stableId) ||
       std::any_of(pipelines_.begin(),pipelines_.end(),[&](const auto& item){
           return item.second.outputDatasetId==pipeline.outputDatasetId;}))
        return {DatasetRegistryStatus::InvalidPipeline,"Missing or conflicting saved pipeline records."};
    auto key=pipeline.stableId;
    pipelines_.emplace(key,std::move(pipeline));
    if(!IsValid(&diagnostic)){
        pipelines_.erase(key);
        return {DatasetRegistryStatus::InvalidPipeline,diagnostic};
    }
    return {DatasetRegistryStatus::Success,{}};
}

DatasetRegistryResult DatasetRegistry::RefreshTransformationOutputs(
    const DatasetRegistry& prior,std::string_view explicitlyApplied)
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
             const auto secondaryProducer=pipeline.secondarySourceDatasetId?
                 std::find_if(pipelines_.begin(),pipelines_.end(),
                     [&](const auto& item){return item.second.outputDatasetId==
                         *pipeline.secondarySourceDatasetId;}):pipelines_.end();
             if(secondaryProducer!=pipelines_.end()&&
                 !complete.contains(secondaryProducer->first))continue;
            const auto* source=Resolve(pipeline.sourceDatasetId);
            if(!source)return {DatasetRegistryStatus::InvalidPipeline,
                "Transformation source Dataset is missing."};
             const auto* secondary=pipeline.secondarySourceDatasetId?
                 Resolve(*pipeline.secondarySourceDatasetId):nullptr;
             if(pipeline.secondarySourceDatasetId&&!secondary)return {
                 DatasetRegistryStatus::InvalidPipeline,
                 "Transformation secondary Dataset is missing."};
            auto* output=ResolveMutable(pipeline.outputDatasetId);
            if(output && id!=explicitlyApplied && DataModel::NeedsOrderingReview(pipeline,output->dataset)){
                const auto changed=[&](const auto* record){
                    const auto* old=prior.Resolve(record->id);
                    return !old || old->revision!=record->revision;
                };
                if(changed(source)||(secondary&&changed(secondary)))
                    return {DatasetRegistryStatus::InvalidPipeline,
                        "Review and reapply saved category ordering before editing the source: "+id};
                complete.insert(id);progressed=true;continue;
            }
             auto evaluated=DataModel::EvaluateTransformationPipeline(
                 source->dataset,secondary?&secondary->dataset:nullptr,pipeline);
            if(!evaluated.IsReady())return {DatasetRegistryStatus::InvalidPipeline,
                evaluated.diagnostics.empty()?"Transformation evaluation failed.":
                    evaluated.diagnostics.front()};
            if(DataModel::NeedsOrderingReview(pipeline,evaluated.dataset))
                evaluated.dataset.lineage.push_back(DataModel::OrderPolicy(pipeline));
            if(output)
            {
                if(output->dataset!=evaluated.dataset)
                {
                    if(output->revision==std::numeric_limits<std::uint64_t>::max())
                        return {DatasetRegistryStatus::RevisionConflict,"Transformation revision exhausted."};
                    output->dataset=std::move(evaluated.dataset);++output->revision;
                }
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
    const auto applied=pipeline.stableId;
    candidate.pipelines_[applied]=std::move(pipeline);
    const auto refreshed=candidate.RefreshTransformationOutputs(*this,applied);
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
    if(!Research::ValidateGraph(records_,diagnostic))return false;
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
             (pipeline.secondarySourceDatasetId&&
                 !records_.contains(*pipeline.secondarySourceDatasetId))||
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
