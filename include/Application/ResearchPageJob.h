#pragma once
#include "Application/EditorApplicationServices.h"
#include <atomic>
#include <map>

namespace Application {
// A capability for a visibility-only edit. Worker sees only COW snapshots.
// The session identity and monotone revision are checked on the UI thread.
class ResearchPageJob final {
    const EditorStateSession* owner;
    uint64_t version;
    DashboardState page;
    DatasetRegistry data;
    DatasetConsumerBindings bindings;
    std::map<std::string,DataModel::ResolvedChartPresentation> views;
    std::atomic<bool> cancelled{},started{},finished{};
    bool valid=false;
    uint64_t published=0,chain=0;
    unsigned pageNumber;
    bool refreshOnly=false;
    std::shared_ptr<const int> identity=std::make_shared<const int>(0);
    std::wstring error;
public:
    ResearchPageJob(const EditorStateSession& session,unsigned target)
        :owner(&session),version(session.Revision()),page(session.Dashboard().value()),
         data(session.Datasets()),bindings(session.DatasetBindings()),pageNumber(target){
        for(auto& c:page.cards)c.visible=c.slot/4==target;
    }
    // The current visible set can be re-projected after a source edit without
    // changing page visibility or publishing an undoable document operation.
    explicit ResearchPageJob(const EditorStateSession& session)
        :owner(&session),version(session.Revision()),page(session.Dashboard().value()),
         data(session.Datasets()),bindings(session.DatasetBindings()),pageNumber(0),refreshOnly(true){}
    bool refresh()const noexcept{return refreshOnly;}
    bool acceptRefresh(const EditorStateSession& s){
        if(!refreshOnly || !done() || !valid || cancelled || !current(s) || published || !version)return false;
        published=version;
        return true;
    }
    bool eligible()const{
        if(page.layout!=DashboardLayout::Research)return false;
        size_t count=0;
        for(auto& c:page.cards)if(c.visible){
            auto it=bindings.dashboardCards.find(c.stableId);
            if(!c.stableId.starts_with("pairs.") || c.content!=BoardContent::Chart ||
                c.boardFilter || c.localFilter || !c.multiDatasetSources.empty() ||
                c.mapping.source!=DataModel::DatasetChartSource::Original ||
                c.mapping.mode!=DataModel::DatasetChartMappingMode::Explicit ||
                !c.mapping.additionalValueColumnIds.empty() || !c.mapping.groupColumnId.empty() || !c.mapping.seriesColumnId.empty() || !c.mapping.categoryColumnId.empty() ||
                it==bindings.dashboardCards.end())return false;
            auto r=data.Resolve(it->second);
            if(!r || r->dataset.rows.size()>100000)return false;
            ++count;
        }
        return count && count<=4;
    }
    // Carry only completed projections along an uninterrupted sequence of
    // visibility-only commits. Undo, edits and project replacement break it.
    bool reuse(ResearchPageJob& previous){
        if(refreshOnly || previous.refreshOnly || started.load() || !previous.published || previous.chain!=version ||
           previous.owner!=owner || previous.pageNumber!=pageNumber ||
           previous.views.empty() || !eligible() || started.exchange(true))return false;
        identity=previous.identity;
        views=std::move(previous.views);valid=true;finished.store(true,std::memory_order_release);
        return true;
    }
    void carry(ResearchPageJob& previous)const{
        if(published && previous.published && previous.chain==version && previous.owner==owner)
            previous.chain=published;
    }
    // No token survives a data or configuration transaction. Only a
    // successfully carried exact page can recover the previous raster key.
    std::shared_ptr<const int> rasterKey(const EditorStateSession& s)const{
        return published && published==s.Revision() && &s==owner ? identity : nullptr;
    }
    void run() noexcept;
    void cancel(){cancelled=true;}
    bool done()const{return finished.load(std::memory_order_acquire);}
    bool current(const EditorStateSession& s)const{return &s==owner && s.Revision()==version;}
    CommitResult publish(EditorStateSession& s){
        if(!done())return {CommitStatus::InvalidCandidate,L"Page preparation incomplete."};
        if(refreshOnly || !valid || cancelled || !current(s) || published)
            return {CommitStatus::InvalidCandidate,error.empty()?L"Page request expired.":error};
        auto result=s.PublishValidated({s.state_,s.datasetChart_,page,s.datasets_,s.datasetBindings_,s.mindMap_});
        if(result.Applied() && s.Revision()==version+1)published=chain=s.Revision();
        return result;
    }
    const DataModel::ResolvedChartPresentation* find(const EditorStateSession& s,
        const DashboardCard& card,const DatasetId& id)const{
        if(!published || published!=s.Revision() || &s!=owner || card.localFilter || card.boardFilter)return nullptr;
        auto v=views.find(card.stableId);
        if(v==views.end()||bindings.dashboardCards.at(card.stableId)!=id)return nullptr;
        for(auto& c:page.cards)if(c.stableId==card.stableId&&c.mapping==card.mapping)return &v->second;
        return nullptr;
    }
};
}
