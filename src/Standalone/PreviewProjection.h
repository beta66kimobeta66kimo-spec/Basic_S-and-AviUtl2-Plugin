#pragma once
#include "Application/DataTaskExecutor.h"
#include "Application/EditorApplicationServices.h"
#include "DataViewPresentation.h"
#include <atomic>
#include <chrono>
#include <memory>

namespace Standalone {
inline DataModel::ResolvedChartPresentation ResolveBoardProjection(
    const Application::EditorStateSession::DatasetChartState& input,
    const std::optional<DataModel::DatasetFilterSpecification>& global)
{
    const auto& data=input.dataset;
    if(!global)return DataModel::ResolveDatasetChartView(data,input.filter,
        input.grouping,input.operations,input.mapping,data.sourceId);
    auto subset=DataModel::ResolveAnalysisData(data,global,{},{},DataModel::DatasetChartSource::Filtered);
    if(!subset.IsReady()){
        DataModel::ResolvedChartPresentation error;
        error.status=DataModel::ResolvedChartPresentationStatus::InvalidMapping;
        error.diagnostic=subset.diagnostic;return error;
    }
    return DataModel::ResolveDatasetChartView(subset.dataset,input.filter,
        input.grouping,input.operations,input.mapping,data.sourceId);
}
// UI owns the slot. A worker holds no HWND or pointer into LiveDocument.
// One in-flight request per window; a superseded request drains before
// admitting the newest visible candidate, even during repeated resizes.
class PreviewProjection {
    using State=Application::EditorStateSession::DatasetChartState;
    using View=DataModel::ResolvedChartPresentation;
    struct Job {
        std::optional<DataModel::DatasetFilterSpecification> global;
        State input;
        std::uint64_t revision, datasetRevision;
        std::optional<Application::DatasetId> binding;
        std::atomic<bool> cancelled{},done{};
        View view;
        double milliseconds{};
        bool failed{},consumed{};
        Job(const State& s,std::uint64_t rev,std::optional<Application::DatasetId> id,std::uint64_t version)
            :input(s),revision(rev),datasetRevision(version),binding(std::move(id)){}
        bool matches(const State& s,std::uint64_t rev,const std::optional<Application::DatasetId>& id,
                     std::uint64_t version) const {
            // The session revision owns observations. Uncommitted dialog
            // candidates can also change mapping/pipeline within that version.
            return !cancelled && revision==rev && binding==id && datasetRevision==version &&
                input.dataset.sourceId==s.dataset.sourceId &&
                input.dataset.rows.size()==s.dataset.rows.size() &&
                input.mapping==s.mapping && input.filter==s.filter &&
                input.grouping==s.grouping && input.operations==s.operations;
        }
    };
    std::shared_ptr<Job> job;
public:
    enum class Status { Waiting, Ready, Failed };
    struct Result { Status status; const View* view{}; bool hit{}; double elapsed{}; };
    bool pending() const {return job && !job->done.load(std::memory_order_acquire);}
    void reset(){
        if(job)job->cancelled=true;
        job.reset();
    }
    Result get(const State& s,std::uint64_t revision,
        const std::optional<Application::DatasetId>& binding,std::uint64_t version,
        const std::optional<DataModel::DatasetFilterSpecification>& global={}) try {
        if(job && (job->global!=global || !job->matches(s,revision,binding,version))){
            job->cancelled=true;
            if(pending())return {Status::Waiting};
            job.reset();
        }
        if(job){
            if(pending())return {Status::Waiting};
            const bool hit=job->consumed;
            job->consumed=true;
            return {!job->failed && job->view.IsReady()?Status::Ready:Status::Failed,
                &job->view,hit,job->milliseconds};
        }
        auto next=std::make_shared<Job>(s,revision,binding,version);
        next->global=global;
        const auto rows=s.dataset.rows.size();
        // Account for the aligned projection cap and a pipeline working set.
        const auto estimate=128ULL*1024*1024+
            rows*(sizeof(DataModel::DatasetRow)+s.dataset.columns.size()*sizeof(DataModel::DatasetCell));
        const bool admitted=Application::SharedDataTaskExecutor().Submit(
            [next](std::stop_token stop){
                const auto begin=std::chrono::steady_clock::now();
                try {
                    if(!stop.stop_requested()&&!next->cancelled){
                        const auto& in=next->input;
                        next->view=ResolveBoardProjection(in,next->global);
                    }
                }catch(...){next->failed=true;}
                next->milliseconds=std::chrono::duration<double,std::milli>(
                    std::chrono::steady_clock::now()-begin).count();
                next->done.store(true,std::memory_order_release);
            },estimate,Application::DataTaskExecutor::Priority::Interactive);
        if(!admitted)return {Status::Failed};
        job=std::move(next);
        return {Status::Waiting};
    } catch(const std::bad_alloc&) {
        return {Status::Failed};
    }
};
}
