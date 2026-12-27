#pragma once
#include "WorkflowCanvasModel.h"

namespace Workflow {
// Start and Publish are owner-thread only. The executor owns only frozen data.
struct FitPrecision {
    double varA{},covAR{},varRate{},condition{};
    struct Interval {double aLow,aHigh,rLow,rHigh;};
    std::optional<Interval> local95;
};
class StudyJob {
public:
    static std::shared_ptr<StudyJob> Start(WorkflowCanvasModel&,std::optional<NodeId> target={},bool downstream=false);
    std::optional<ExecutionResult> Publish(WorkflowCanvasModel&);
    std::optional<FitPrecision> Precision() const noexcept {
        return Ready()&&published_?precision_:std::nullopt;
    }
    void Cancel() noexcept { ticket_->request_stop(); }
    bool Ready() const noexcept { return done_.load(); }
    size_t Progress() const noexcept { return progress_.load(); }
    size_t Total() const noexcept { return plan_.order.size(); }
private:
    std::optional<FitPrecision> precision_;
    bool published_=false;
    WorkflowRuntime worker_;
    WorkflowExecutionPlan plan_;
    std::shared_ptr<std::stop_source> ticket_=std::make_shared<std::stop_source>();
    std::vector<std::pair<DataModel::DatasetId,std::uint64_t>> revisions_;
    std::atomic_size_t progress_{};
    std::atomic_bool done_{};
    std::optional<ExecutionResult> result_;
    std::optional<WorkflowExecutionPlan> ownerTail_;
};
}
