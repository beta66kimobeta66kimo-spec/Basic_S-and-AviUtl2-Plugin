#include "Application/EditorApplicationServices.h"
#include "Application/DocumentSession.h"
#include "Application/WorkflowEditorAdapter.h"
#include "Workflow/GeneratedVisualResolver.h"
#include "Workflow/OutputWorkflowNode.h"
#include "Workflow/VisualProjectionContextResolver.h"
#include "DataViewPresentation.h"

#include <any>
#include <set>

#include <algorithm>
#include <cmath>
#include <utility>

namespace Application
{
bool ApplyWorkflowPreviewTime(EditorState& frame,
    Workflow::TemporalEvaluationContext temporal) noexcept
{
    if (!std::isfinite(temporal.normalizedProgress) ||
        temporal.normalizedProgress < 0.0 ||
        temporal.normalizedProgress > 1.0)
        return false;
    frame.animationProgress = static_cast<int>(std::lround(
        temporal.normalizedProgress * 100.0));
    return true;
}

EditorStateSession::EditorStateSession()
{
    EnsureHistory();
}

EditorStateSession::EditorStateSession(EditorState initial)
    : state_(std::move(initial))
{
    EnsureHistory();
}

const EditorState& EditorStateSession::State() const noexcept
{
    return state_;
}

std::uint64_t EditorStateSession::Revision() const noexcept
{
    return revision_;
}

CommitResult EditorStateSession::Commit(EditorState candidate)
{
    return CommitDocument(std::move(candidate), datasetChart_);
}

CommitResult EditorStateSession::CommitDocument(EditorState candidate,
    std::optional<DatasetChartState> datasetCandidate)
{
    return CommitDocument(std::move(candidate), std::move(datasetCandidate),
        dashboard_);
}

CommitResult EditorStateSession::CommitDocument(EditorState candidate,
    std::optional<DatasetChartState> datasetCandidate,
    std::optional<DashboardState> dashboardCandidate)
{
    auto registry=datasets_;auto bindings=datasetBindings_;
    if(datasetCandidate)
    {
        if(bindings.mainChart)
        {
            const auto* current=registry.Resolve(*bindings.mainChart);
            if(!current)return {CommitStatus::InvalidCandidate,
                L"Main chart Dataset binding is unresolved."};
            const auto changed=registry.Replace(current->id,current->revision,
                datasetCandidate->dataset);
            if(changed.status!=DatasetRegistryStatus::Success&&
                changed.status!=DatasetRegistryStatus::NoChange)
                return {CommitStatus::InvalidCandidate,L"Dataset replacement failed."};
        }
        else
        {
            DatasetId id;
            for(std::uint64_t suffix=nextHistoryState_;;++suffix)
            {id={"dataset.main."+std::to_string(suffix)};if(!registry.Resolve(id))break;}
            if(!registry.Create({id,L"Main Dataset",1,datasetCandidate->dataset,
                {{DatasetDependencyKind::MainChart,"main.chart"},
                 {DatasetDependencyKind::MainAnalysis,"main.analysis"},
                 {DatasetDependencyKind::StatisticalInference,"inference"}}}).Succeeded())
                return {CommitStatus::InvalidCandidate,L"Dataset creation failed."};
            bindings.mainChart=id;bindings.mainAnalysis=id;
            bindings.statisticalInference=id;(void)registry.SetActive(id);
        }
    }
    if(dashboardCandidate&&bindings.mainChart)
        for(const auto& card:dashboardCandidate->cards)
            if(!bindings.dashboardCards.contains(card.stableId))
                bindings.dashboardCards[card.stableId]=*bindings.mainChart;
    return CommitDocument(std::move(candidate),std::move(datasetCandidate),
        std::move(dashboardCandidate),std::move(registry),std::move(bindings));
}

CommitResult EditorStateSession::CommitDocument(EditorState candidate,
    std::optional<DatasetChartState> datasetCandidate,
    std::optional<DashboardState> dashboardCandidate,
    DatasetRegistry datasetsCandidate, DatasetConsumerBindings bindingsCandidate)
{
    return CommitDocument(std::move(candidate),std::move(datasetCandidate),
        std::move(dashboardCandidate),std::move(datasetsCandidate),
        std::move(bindingsCandidate),mindMap_);
}

CommitResult EditorStateSession::CommitDocument(EditorState candidate,
    std::optional<DatasetChartState> datasetCandidate,
    std::optional<DashboardState> dashboardCandidate,
    DatasetRegistry datasetsCandidate, DatasetConsumerBindings bindingsCandidate,
    std::optional<MindMap::Document> mindMapCandidate)
{
    SynchronizeDatasetDependencies(datasetsCandidate,bindingsCandidate);
    // The Registry is authoritative; chart state is a versioned presentation snapshot.
    if(datasetCandidate && bindingsCandidate.mainChart)
    {
        const auto* record=datasetsCandidate.Resolve(*bindingsCandidate.mainChart);
        if(!record)return {CommitStatus::InvalidCandidate,L"Main chart Dataset binding is unresolved."};
        datasetCandidate->dataset=record->dataset;
    }

    std::wstring error;
    if (!ValidateEditorState(candidate, error))
        return {CommitStatus::InvalidCandidate, std::move(error)};
    if (datasetCandidate)
    {
        if (!datasetCandidate->dataset.IsValid())
            return {CommitStatus::InvalidCandidate, L"Invalid Dataset."};
        const auto presentation = DataModel::ResolveDatasetChartView(
            datasetCandidate->dataset, datasetCandidate->filter,
            datasetCandidate->grouping, datasetCandidate->operations,
            datasetCandidate->mapping);
        if (!presentation.IsReady())
            return {CommitStatus::InvalidCandidate,
                std::wstring(presentation.diagnostic.begin(),
                    presentation.diagnostic.end())};
        std::set<std::string> operationIds;
        std::set<std::string> columnIds;
        for (const auto& column : datasetCandidate->dataset.columns)
            columnIds.insert(column.id);
        if (datasetCandidate->filter &&
            !columnIds.contains(datasetCandidate->filter->columnId))
            return {CommitStatus::InvalidCandidate,
                L"Invalid Dataset filter provenance."};
        if (datasetCandidate->grouping &&
            (!columnIds.contains(datasetCandidate->grouping->dimensionColumnId) ||
             !columnIds.contains(datasetCandidate->grouping->valueColumnId)))
            return {CommitStatus::InvalidCandidate,
                L"Invalid Dataset grouping provenance."};
        for (const auto& operation : datasetCandidate->operations)
        {
            if (operation.operationId.empty() ||
                !operationIds.insert(operation.operationId).second ||
                operation.outputColumnId.empty() ||
                !columnIds.contains(operation.outputColumnId) ||
                operation.inputColumnIds.empty() ||
                std::any_of(operation.inputColumnIds.begin(),
                    operation.inputColumnIds.end(), [&](const auto& id)
                    { return !columnIds.contains(id); }))
                return {CommitStatus::InvalidCandidate,
                    L"Invalid Dataset operation provenance."};
        }
    }
    std::string registryDiagnostic;
    if(!datasetsCandidate.IsValid(&registryDiagnostic))
        return {CommitStatus::InvalidCandidate,
            std::wstring(registryDiagnostic.begin(),registryDiagnostic.end())};
    const auto exists=[&](const std::optional<DatasetId>& id)
        {return !id||datasetsCandidate.Resolve(*id);};
    if(!bindingsCandidate.scientific.valid()||!bindingsCandidate.simulation.valid())
        return {CommitStatus::InvalidCandidate,L"Invalid scientific view or simulation."};
    if(!bindingsCandidate.probes.valid()||!bindingsCandidate.halfLife.valid()||!exists(bindingsCandidate.mainChart)||
        !exists(bindingsCandidate.mainAnalysis)||
        !exists(bindingsCandidate.statisticalInference)||
        std::any_of(bindingsCandidate.dashboardCards.begin(),
            bindingsCandidate.dashboardCards.end(),[&](const auto& item)
            {return !datasetsCandidate.Resolve(item.second);})||
        std::any_of(bindingsCandidate.workflowResources.begin(),
            bindingsCandidate.workflowResources.end(),[&](const auto& item)
            {return !datasetsCandidate.Resolve(item.second);}))
        return {CommitStatus::InvalidCandidate,L"Dataset binding is unresolved."};
    if (dashboardCandidate)
    {
        std::wstring dashboardError;
        if (!ValidateDashboardState(*dashboardCandidate, datasetsCandidate,
                bindingsCandidate, dashboardError))
            return {CommitStatus::InvalidCandidate, std::move(dashboardError)};
    }
    if (mindMapCandidate)
    {
        std::wstring mindMapError;
        if (!mindMapCandidate->IsValid(&mindMapError))
            return {CommitStatus::InvalidCandidate, std::move(mindMapError)};
    }
    return PublishValidated({std::move(candidate),std::move(datasetCandidate),
        std::move(dashboardCandidate),std::move(datasetsCandidate),
        std::move(bindingsCandidate),std::move(mindMapCandidate)});
}

CommitResult EditorStateSession::PublishValidated(DocumentState&& validated)
{
    EnsureHistory();
    if (historyCursor_ + 1 < history_.size())
        history_.erase(history_.begin() + historyCursor_ + 1, history_.end());
    state_ = std::move(validated.editor);
    datasetChart_ = std::move(validated.datasetChart);
    dashboard_ = std::move(validated.dashboard);
    datasets_ = std::move(validated.datasets);
    datasetBindings_ = std::move(validated.datasetBindings);
    mindMap_ = std::move(validated.mindMap);
    const std::uint64_t beforeState = history_[historyCursor_].historyState;
    const std::uint64_t afterState = nextHistoryState_++;
    history_.push_back({state_, datasetChart_, dashboard_, datasets_,
        datasetBindings_, mindMap_, afterState});
    historyCursor_ = history_.size() - 1;
    ++revision_;
    if (revision_ == 0) revision_ = 1;
    if (historyObserver_)
        historyObserver_({HistoryOperation::Commit, beforeState, afterState});
    return {CommitStatus::Applied, {}};
}

void EditorStateSession::EnsureHistory()
{
    if (history_.empty())
    {
        history_.push_back({state_, datasetChart_, dashboard_, datasets_,
            datasetBindings_, mindMap_,
            nextHistoryState_++});
        historyCursor_ = 0;
    }
}

void EditorStateSession::ReplaceDocument(EditorState editor,
    std::optional<DatasetChartState> datasetChart)
{
    ReplaceDocument(std::move(editor), std::move(datasetChart), dashboard_);
}

void EditorStateSession::ReplaceDocument(EditorState editor,
    std::optional<DatasetChartState> datasetChart,
    std::optional<DashboardState> dashboard)
{
    ReplaceDocument(std::move(editor),std::move(datasetChart),
        std::move(dashboard),mindMap_);
}

void EditorStateSession::ReplaceDocument(EditorState editor,
    std::optional<DatasetChartState> datasetChart,
    std::optional<DashboardState> dashboard,
    std::optional<MindMap::Document> mindMap)
{
    state_ = std::move(editor);
    datasetChart_ = std::move(datasetChart);
    dashboard_ = std::move(dashboard);
    mindMap_ = std::move(mindMap);
    history_.clear();
    EnsureHistory();
    ++revision_;
    if (revision_ == 0) revision_ = 1;
    if (historyObserver_)
        historyObserver_({HistoryOperation::Reset, 0, HistoryState()});
}

bool EditorStateSession::CanUndo() const noexcept
{ return !history_.empty() && historyCursor_ > 0; }
bool EditorStateSession::CanRedo() const noexcept
{ return !history_.empty() && historyCursor_ + 1 < history_.size(); }
bool EditorStateSession::Undo()
{
    if (!CanUndo()) return false;
    const std::uint64_t beforeState = HistoryState();
    --historyCursor_;
    state_ = history_[historyCursor_].editor;
    datasetChart_ = history_[historyCursor_].datasetChart;
    dashboard_ = history_[historyCursor_].dashboard;
    datasets_ = history_[historyCursor_].datasets;
    datasetBindings_ = history_[historyCursor_].datasetBindings;
    mindMap_ = history_[historyCursor_].mindMap;
    ++revision_; if (revision_ == 0) revision_ = 1;
    if (historyObserver_)
        historyObserver_({HistoryOperation::Undo, beforeState, HistoryState()});
    return true;
}
bool EditorStateSession::Redo()
{
    if (!CanRedo()) return false;
    const std::uint64_t beforeState = HistoryState();
    ++historyCursor_;
    state_ = history_[historyCursor_].editor;
    datasetChart_ = history_[historyCursor_].datasetChart;
    dashboard_ = history_[historyCursor_].dashboard;
    datasets_ = history_[historyCursor_].datasets;
    datasetBindings_ = history_[historyCursor_].datasetBindings;
    mindMap_ = history_[historyCursor_].mindMap;
    ++revision_; if (revision_ == 0) revision_ = 1;
    if (historyObserver_)
        historyObserver_({HistoryOperation::Redo, beforeState, HistoryState()});
    return true;
}

std::uint64_t EditorStateSession::HistoryState() const noexcept
{
    return history_.empty() ? 0 : history_[historyCursor_].historyState;
}

void EditorStateSession::SetHistoryObserver(HistoryObserver observer)
{
    historyObserver_ = std::move(observer);
}

CommitResult EditorStateSession::CommitDatasetChart(
    std::optional<DatasetChartState> candidate)
{
    if(candidate)return CommitDocument(state_,std::move(candidate),dashboard_);
    auto bindings=datasetBindings_;bindings.mainChart.reset();
    return CommitDocument(state_,std::nullopt,dashboard_,datasets_,
        std::move(bindings));
}

CommitResult EditorStateSession::CommitResearchPage(const std::string& cardId)
{
    if (!dashboard_ || dashboard_->layout != DashboardLayout::Research)
        return {CommitStatus::InvalidCandidate, L"No research dashboard."};
    const auto& cards = dashboard_->cards;
    const auto target = std::find_if(cards.begin(), cards.end(),
        [&](const auto& card){ return card.stableId == cardId; });
    if (target == cards.end() || target->slot >= 50)
        return {CommitStatus::InvalidCandidate, L"Unknown research card."};
    const auto page = target->slot / 4;
    const auto bit = 1u << page;
    auto next = *dashboard_;
    for (auto& card : next.cards) card.visible = card.slot / 4 == page;

    // Only canonical page visibility changes may carry validation forward.
    // Any other transaction, undo or redo breaks this chain.
    const auto before = revision_;
    const auto checked = checkedPageRevision_ == before ? checkedPages_ : 0u;
    auto result = (checked & bit)
        ? PublishValidated({state_, datasetChart_, std::move(next), datasets_, datasetBindings_, mindMap_})
        : CommitDocument(state_, datasetChart_, std::move(next), datasets_, datasetBindings_, mindMap_);
    if (result.Applied() && revision_ > before && revision_ - before == 1) {
        checkedPages_ = checked | bit;
        checkedPageRevision_ = revision_;
    }
    return result;
}

CommitResult EditorStateSession::CommitDashboard(
    std::optional<DashboardState> candidate)
{
    return CommitDocument(state_, datasetChart_, std::move(candidate));
}

CommitResult EditorStateSession::CommitMindMap(
    std::optional<MindMap::Document> candidate)
{
    return CommitDocument(state_,datasetChart_,dashboard_,datasets_,
        datasetBindings_,std::move(candidate));
}
void EditorStateSession::UpdateMindMapView(MindMap::Document candidate)
{
    if(!candidate.IsValid())return;mindMap_=std::move(candidate);EnsureHistory();
    history_[historyCursor_].mindMap=mindMap_;++revision_;if(revision_==0)revision_=1;
}

CommitResult EditorStateSession::CommitDatasetRegistry(DatasetRegistry registry,
    DatasetConsumerBindings bindings)
{
    return CommitDocument(state_,datasetChart_,dashboard_,std::move(registry),
        std::move(bindings));
}

void EditorStateSession::ReplaceDatasetRegistry(DatasetRegistry registry,
    DatasetConsumerBindings bindings)
{
    datasets_=std::move(registry);datasetBindings_=std::move(bindings);
    history_.clear();EnsureHistory();
    ++revision_;if(revision_==0)revision_=1;
    if(historyObserver_)historyObserver_({HistoryOperation::Reset,0,HistoryState()});
}

void TemporalPlaybackController::SetDuration(double seconds) noexcept
{
    if (std::isfinite(seconds) && seconds > 0.0)
        durationSeconds_ = seconds;
}

double TemporalPlaybackController::Duration() const noexcept
{
    return durationSeconds_;
}

double TemporalPlaybackController::Progress() const noexcept
{
    return progress_;
}

PlaybackState TemporalPlaybackController::State() const noexcept
{
    return state_;
}

Workflow::TemporalEvaluationContext
TemporalPlaybackController::Context() const noexcept
{
    return Workflow::TemporalEvaluationContext{progress_};
}

void TemporalPlaybackController::SetProgress(double normalized) noexcept
{
    if (!std::isfinite(normalized)) return;
    progress_ = (std::clamp)(normalized, 0.0, 1.0);
    if (progress_ >= 1.0)
        state_ = PlaybackState::Completed;
    else if (state_ == PlaybackState::Completed)
        state_ = PlaybackState::Paused;
}

void TemporalPlaybackController::Play() noexcept
{
    Play(Motion::Forward);
}

void TemporalPlaybackController::Play(Motion motion) noexcept
{
    motion_=motion;
    if(motion==Motion::Reverse){
        if(progress_<=0)progress_=1;
    }else if(progress_>=1&&motion!=Motion::PingPong)progress_=0;
    playStartProgress_ = progress_;
    state_ = PlaybackState::Playing;
}

void TemporalPlaybackController::Pause() noexcept
{
    if (state_ == PlaybackState::Playing)
        state_ = PlaybackState::Paused;
}

void TemporalPlaybackController::Stop() noexcept
{
    progress_ = 0.0;
    playStartProgress_ = 0.0;
    state_ = PlaybackState::Stopped;
}

bool TemporalPlaybackController::AdvanceFromPlayStart(
    std::chrono::duration<double> elapsedSincePlay) noexcept
{
    if (state_ != PlaybackState::Playing ||
        !std::isfinite(elapsedSincePlay.count()) ||
        elapsedSincePlay.count() < 0.0 || !std::isfinite(durationSeconds_) ||
        durationSeconds_ <= 0.0)
        return false;
    const double previous = progress_;
    const double elapsed=elapsedSincePlay.count()/durationSeconds_;
    if(!std::isfinite(elapsed))return false;
    if(motion_==Motion::Reverse){
        progress_=(std::max)(0.,playStartProgress_-elapsed);
        if(progress_<=0)state_=PlaybackState::Completed;
    }else if(motion_==Motion::Loop)progress_=std::fmod(playStartProgress_+elapsed,1.);
    else if(motion_==Motion::PingPong)progress_=1.-std::abs(1.-std::fmod(playStartProgress_+elapsed,2.));
    else{
        progress_=(std::min)(1.,playStartProgress_+elapsed);
        if(progress_>=1)state_=PlaybackState::Completed;
    }
    return progress_ != previous;
}

bool TemporalPlaybackController::NeedsPresentationWakeups() const noexcept
{
    return state_ == PlaybackState::Playing;
}

bool PreviewVisualOutputSink::Present(const EditorState& state)
{
    std::wstring error;
    if (!ValidateEditorState(state, error)) return false;
    current_ = state;
    return true;
}

void PreviewVisualOutputSink::Clear() noexcept
{
    current_.reset();
}

const EditorState* PreviewVisualOutputSink::Current() const noexcept
{
    return current_ ? &*current_ : nullptr;
}

bool PresentationRequestGate::Request() noexcept
{
    if (pending_) return false;
    pending_ = true;
    return true;
}

bool PresentationRequestGate::Consume() noexcept
{
    const bool wasPending = pending_;
    pending_ = false;
    return wasPending;
}

bool PresentationRequestGate::Pending() const noexcept
{
    return pending_;
}

void FramePerformanceProfiler::Record(FramePhase phase,
    std::chrono::duration<double> duration) noexcept
{
    const auto index = static_cast<std::size_t>(phase);
    if (index >= samples_.size()) return;
    auto& sample = samples_[index];
    sample.values[sample.next] = duration.count() * 1000.0;
    sample.next = (sample.next + 1) % kSampleCapacity;
    sample.count = (std::min)(sample.count + 1, kSampleCapacity);
}

void FramePerformanceProfiler::RecordPresentationRequest(bool coalesced) noexcept
{
    ++requests_;
    if (coalesced) ++coalesced_;
}

void FramePerformanceProfiler::RecordPaint() noexcept { ++paints_; }

FramePhaseStatistics FramePerformanceProfiler::Statistics(FramePhase phase) const
{
    FramePhaseStatistics result;
    const auto index = static_cast<std::size_t>(phase);
    if (index >= samples_.size()) return result;
    const auto& sample = samples_[index];
    result.sampleCount = sample.count;
    if (sample.count == 0) return result;
    std::array<double, kSampleCapacity> sorted{};
    double total = 0.0;
    for (std::size_t i = 0; i < sample.count; ++i)
    {
        sorted[i] = sample.values[i];
        total += sorted[i];
    }
    std::sort(sorted.begin(), sorted.begin() + sample.count);
    result.averageMilliseconds = total / static_cast<double>(sample.count);
    const auto p95 = (sample.count * 95 + 99) / 100;
    result.p95Milliseconds = sorted[(std::max)(std::size_t{1}, p95) - 1];
    result.worstMilliseconds = sorted[sample.count - 1];
    return result;
}

WorkflowDocumentController::WorkflowDocumentController(Workflow::WorkflowId id)
    : model_(std::make_unique<Workflow::WorkflowCanvasModel>(std::move(id))),
      history_(std::make_unique<Workflow::WorkflowPresentationHistory>(*model_))
{
}

Workflow::WorkflowCanvasModel& WorkflowDocumentController::Model() noexcept
{
    return *model_;
}

const Workflow::WorkflowCanvasModel&
WorkflowDocumentController::Model() const noexcept
{
    return *model_;
}

Workflow::ExecutionResult WorkflowDocumentController::Evaluate(
    std::optional<Workflow::NodeId> target)
{
    return model_->Runtime().Execute(std::move(target));
}

Workflow::WorkflowDocumentSnapshot
WorkflowDocumentController::CaptureSnapshot() const
{
    return Workflow::CaptureWorkflowDocumentSnapshot(*model_);
}

Workflow::WorkflowDocumentRestoreResult
WorkflowDocumentController::BuildReplacement(
    const Workflow::WorkflowDocumentSnapshot& snapshot,
    std::unique_ptr<Workflow::WorkflowCanvasModel>& replacement) const
{
    return Workflow::BuildWorkflowDocumentReplacement(snapshot, replacement);
}

void WorkflowDocumentController::Replace(
    std::unique_ptr<Workflow::WorkflowCanvasModel> replacement)
{
    if (replacement)
    {
        model_ = std::move(replacement);
        history_ = std::make_unique<Workflow::WorkflowPresentationHistory>(
            *model_);
    }
}

Workflow::WorkflowPresentationHistory& WorkflowDocumentController::History() noexcept
{ return *history_; }

const Workflow::WorkflowPresentationHistory&
WorkflowDocumentController::History() const noexcept
{ return *history_; }

BasicSDocumentSnapshot CaptureBasicSDocument(
    const EditorStateSession& editor,
    const WorkflowDocumentController& workflow)
{
    BasicSDocumentSnapshot result;
    result.schemaVersion=kBasicSDocumentSchemaVersion;
    result.singleChart=editor.State();
    result.singleChartDataset=editor.DatasetChart();
    result.workflow=workflow.CaptureSnapshot();
    result.dashboard=editor.Dashboard();
    result.datasets=editor.Datasets();
    result.datasetBindings=editor.DatasetBindings();
    result.mindMap=editor.MindMap();
    return result;
}

BasicSDocumentRestoreResult RestoreBasicSDocumentTransactional(
    const BasicSDocumentSnapshot& snapshot, EditorStateSession& editor,
    WorkflowDocumentController& workflow)
{
    if (snapshot.schemaVersion != kBasicSDocumentSchemaVersion)
        return {BasicSDocumentRestoreStatus::UnsupportedVersion,
            L"Unsupported project schema version."};
    std::string registryDiagnostic;
    if (!snapshot.datasets.IsValid(&registryDiagnostic))
        return {BasicSDocumentRestoreStatus::InvalidEditorState,
            std::wstring(registryDiagnostic.begin(),registryDiagnostic.end())};
    std::wstring error;
    if (!ValidateEditorState(snapshot.singleChart, error))
        return {BasicSDocumentRestoreStatus::InvalidEditorState,
            std::move(error)};
    if (snapshot.singleChartDataset)
    {
        if (!snapshot.singleChartDataset->dataset.IsValid())
            return {BasicSDocumentRestoreStatus::InvalidEditorState,
                L"The Standalone Dataset is invalid."};
        const auto presentation = DataModel::ResolveDatasetChartView(
            snapshot.singleChartDataset->dataset,
            snapshot.singleChartDataset->filter,
            snapshot.singleChartDataset->grouping,
            snapshot.singleChartDataset->operations,
            snapshot.singleChartDataset->mapping);
        if (!presentation.IsReady())
            return {BasicSDocumentRestoreStatus::InvalidEditorState,
                L"The Standalone Dataset mapping is invalid."};
    }
    if (snapshot.dashboard)
    {
        std::wstring dashboardError;
        if (!ValidateDashboardState(*snapshot.dashboard, snapshot.datasets,
                snapshot.datasetBindings, dashboardError))
            return {BasicSDocumentRestoreStatus::InvalidEditorState,
                std::move(dashboardError)};
    }
    if (snapshot.mindMap)
    {
        std::wstring mindMapError;
        if (!snapshot.mindMap->IsValid(&mindMapError))
            return {BasicSDocumentRestoreStatus::InvalidEditorState,
                std::move(mindMapError)};
    }
    std::unique_ptr<Workflow::WorkflowCanvasModel> replacement;
    if (!workflow.BuildReplacement(snapshot.workflow, replacement).IsSuccess())
        return {BasicSDocumentRestoreStatus::InvalidWorkflow,
            L"The Workflow document is invalid."};
    for(const auto& [resource,id]:snapshot.datasetBindings.workflowResources)
        if(!snapshot.datasets.Resolve(id) ||
            !snapshot.workflow.instances.FindData(resource))
            return {BasicSDocumentRestoreStatus::InvalidWorkflow,
                L"A Workflow Dataset binding is invalid."};
    // Both authorities are already validated. Restore the Workflow in place:
    // editor bindings, histories and evaluators retain the address of the live
    // WorkflowCanvasModel (the PR #99 lifetime invariant). The restore helper
    // itself builds and validates a replacement before touching that model.
    if (!Workflow::RestoreWorkflowDocumentSnapshot(
            workflow.Model(), snapshot.workflow).IsSuccess())
        return {BasicSDocumentRestoreStatus::InvalidWorkflow,
            L"The Workflow document could not be restored."};
    // No fallible operation remains after Workflow commit.
    editor.ReplaceDocument(snapshot.singleChart, snapshot.singleChartDataset,
        snapshot.dashboard,snapshot.mindMap);
    editor.ReplaceDatasetRegistry(snapshot.datasets,snapshot.datasetBindings);
    for(const auto& [resource,id]:snapshot.datasetBindings.workflowResources)
        (void)workflow.Model().InstanceStore().BindRegisteredDataset(resource,id);
    return {BasicSDocumentRestoreStatus::Success, {}};
}

LiveDocumentController::LiveDocumentController(EditorStateSession& editor,
    WorkflowDocumentController& workflow, DocumentSession* lifecycle) noexcept
    : editor_(&editor), workflow_(&workflow), lifecycle_(lifecycle)
{
    workflow_->Model().InstanceStore().SetDatasetResolver(
        [&editor](const DataModel::DatasetId& id)->const DataModel::TypedDataset*
        {
            const auto* record=editor.Datasets().Resolve(id);
            return record?&record->dataset:nullptr;
        },[&editor](const DataModel::DatasetId& id)->std::uint64_t{
            const auto* record=editor.Datasets().Resolve(id);
            return record?record->revision:0;
        });
    editor_->SetHistoryObserver([this](const EditorStateSession::HistoryEvent& event)
        { ObserveMainHistory(event); });
    workflow_->History().SetHistoryObserver([this](
        const Workflow::WorkflowPresentationHistory::HistoryEvent& event)
        { ObserveWorkflowHistory(event); });
}

LiveDocumentController::~LiveDocumentController()
{
    if (editor_) editor_->SetHistoryObserver({});
    if (workflow_) workflow_->History().SetHistoryObserver({});
}

BasicSDocumentSnapshot LiveDocumentController::Capture() const
{
    return CaptureBasicSDocument(*editor_, *workflow_);
}
bool LiveDocumentController::UpdateMindMapView(MindMap::Document candidate)
{
    if(!candidate.IsValid())return false;
    editor_->UpdateMindMapView(std::move(candidate));RecordCommittedMutation(true);return true;
}

void LiveDocumentController::RecordCommittedMutation(bool markDirty) noexcept
{
    ++revision_;
    if (revision_ == 0) revision_ = 1;
    ++transientEpoch_;
    if (transientEpoch_ == 0) transientEpoch_ = 1;
    if (markDirty && lifecycle_) lifecycle_->MarkCanonicalMutation();
}

void LiveDocumentController::AppendHistoryEntry(HistoryEntry entry)
{
    if (historyCursor_ < history_.size())
        history_.erase(history_.begin() + historyCursor_, history_.end());
    entry.documentBefore = currentDocumentState_;
    entry.documentAfter = nextDocumentState_++;
    history_.push_back(std::move(entry));
    historyCursor_ = history_.size();
    currentDocumentState_ = history_.back().documentAfter;
    if (history_.size() > kMaximumHistoryEntries)
    {
        history_.erase(history_.begin());
        --historyCursor_;
    }
    lastMutationDomain_ = history_.back().domain;
    RecordCommittedMutation(false);
    UpdateDirtyFromSavepoint();
}

void LiveDocumentController::ObserveMainHistory(
    const EditorStateSession::HistoryEvent& event)
{
    for(const auto& [resource,binding]:workflow_->Model().InstanceStore().DataResources())
        if(binding.datasetId)(void)workflow_->Model().Runtime().MarkResourceDirty(resource);
    if (executingHistory_) return;
    if (event.operation == EditorStateSession::HistoryOperation::Commit)
    {
        AppendHistoryEntry({"Main edit", DocumentMutationDomain::Main,
            event.beforeState, event.afterState});
        return;
    }
    if (event.operation == EditorStateSession::HistoryOperation::Undo && CanUndo())
    {
        const auto& entry = history_[historyCursor_ - 1];
        if (entry.domain == DocumentMutationDomain::Main &&
            entry.mainAfter == event.beforeState &&
            entry.mainBefore == event.afterState)
        {
            --historyCursor_;
            currentDocumentState_ = entry.documentBefore;
            RecordCommittedMutation(false);
            UpdateDirtyFromSavepoint();
        }
    }
    else if (event.operation == EditorStateSession::HistoryOperation::Redo && CanRedo())
    {
        const auto& entry = history_[historyCursor_];
        if (entry.domain == DocumentMutationDomain::Main &&
            entry.mainBefore == event.beforeState &&
            entry.mainAfter == event.afterState)
        {
            ++historyCursor_;
            currentDocumentState_ = entry.documentAfter;
            RecordCommittedMutation(false);
            UpdateDirtyFromSavepoint();
        }
    }
}

void LiveDocumentController::ObserveWorkflowHistory(
    const Workflow::WorkflowPresentationHistory::HistoryEvent& event)
{
    if (executingHistory_) return;
    using Operation = Workflow::WorkflowPresentationHistory::HistoryOperation;
    if (event.operation == Operation::Commit)
    {
        HistoryEntry entry;
        entry.label = "Workflow edit";
        entry.domain = DocumentMutationDomain::Workflow;
        entry.workflowBefore = event.beforeState;
        entry.workflowAfter = event.afterState;
        AppendHistoryEntry(std::move(entry));
        return;
    }
    if (event.operation == Operation::Undo && CanUndo())
    {
        const auto& entry = history_[historyCursor_ - 1];
        if (entry.domain == DocumentMutationDomain::Workflow &&
            entry.workflowAfter == event.beforeState &&
            entry.workflowBefore == event.afterState)
        {
            --historyCursor_;
            currentDocumentState_ = entry.documentBefore;
            RecordCommittedMutation(false);
            UpdateDirtyFromSavepoint();
        }
    }
    else if (event.operation == Operation::Redo && CanRedo())
    {
        const auto& entry = history_[historyCursor_];
        if (entry.domain == DocumentMutationDomain::Workflow &&
            entry.workflowBefore == event.beforeState &&
            entry.workflowAfter == event.afterState)
        {
            ++historyCursor_;
            currentDocumentState_ = entry.documentAfter;
            RecordCommittedMutation(false);
            UpdateDirtyFromSavepoint();
        }
    }
}

bool LiveDocumentController::CanUndo() const noexcept
{ return !transaction_ && historyCursor_ > 0; }

bool LiveDocumentController::CanRedo() const noexcept
{ return !transaction_ && historyCursor_ < history_.size(); }

bool LiveDocumentController::Undo()
{
    if (!CanUndo()) return false;
    const auto& entry = history_[historyCursor_ - 1];
    const bool workflowExpected = entry.domain == DocumentMutationDomain::Workflow ||
        (entry.domain == DocumentMutationDomain::CrossDomain &&
            entry.workflowBefore != entry.workflowAfter);
    const bool mainExpected = entry.domain == DocumentMutationDomain::Main ||
        entry.domain == DocumentMutationDomain::Dashboard ||
        entry.domain == DocumentMutationDomain::CrossDomain;
    if ((workflowExpected && workflow_->History().CurrentState() !=
            entry.workflowAfter) ||
        (mainExpected && editor_->HistoryState() != entry.mainAfter))
        return false;
    executingHistory_ = true;
    bool workflowChanged = false;
    bool mainChanged = false;
    if (entry.domain == DocumentMutationDomain::Workflow ||
        (entry.domain == DocumentMutationDomain::CrossDomain &&
            entry.workflowBefore != entry.workflowAfter))
        workflowChanged = workflow_->History().Undo();
    if (entry.domain == DocumentMutationDomain::Main ||
        entry.domain == DocumentMutationDomain::Dashboard ||
        entry.domain == DocumentMutationDomain::CrossDomain)
        mainChanged = editor_->Undo();
    if ((workflowExpected && !workflowChanged) || (mainExpected && !mainChanged))
    {
        if (workflowChanged) (void)workflow_->History().Redo();
        if (mainChanged) (void)editor_->Redo();
        executingHistory_ = false;
        return false;
    }
    executingHistory_ = false;
    --historyCursor_;
    currentDocumentState_ = entry.documentBefore;
    RecordCommittedMutation(false);
    UpdateDirtyFromSavepoint();
    return true;
}

bool LiveDocumentController::Redo()
{
    if (!CanRedo()) return false;
    const auto& entry = history_[historyCursor_];
    const bool workflowExpected = entry.domain == DocumentMutationDomain::Workflow ||
        (entry.domain == DocumentMutationDomain::CrossDomain &&
            entry.workflowBefore != entry.workflowAfter);
    const bool mainExpected = entry.domain == DocumentMutationDomain::Main ||
        entry.domain == DocumentMutationDomain::Dashboard ||
        entry.domain == DocumentMutationDomain::CrossDomain;
    if ((workflowExpected && workflow_->History().CurrentState() !=
            entry.workflowBefore) ||
        (mainExpected && editor_->HistoryState() != entry.mainBefore))
        return false;
    executingHistory_ = true;
    bool mainChanged = false;
    bool workflowChanged = false;
    if (entry.domain == DocumentMutationDomain::Main ||
        entry.domain == DocumentMutationDomain::Dashboard ||
        entry.domain == DocumentMutationDomain::CrossDomain)
        mainChanged = editor_->Redo();
    if (entry.domain == DocumentMutationDomain::Workflow ||
        (entry.domain == DocumentMutationDomain::CrossDomain &&
            entry.workflowBefore != entry.workflowAfter))
        workflowChanged = workflow_->History().Redo();
    if ((workflowExpected && !workflowChanged) || (mainExpected && !mainChanged))
    {
        if (mainChanged) (void)editor_->Undo();
        if (workflowChanged) (void)workflow_->History().Undo();
        executingHistory_ = false;
        return false;
    }
    executingHistory_ = false;
    ++historyCursor_;
    currentDocumentState_ = entry.documentAfter;
    RecordCommittedMutation(false);
    UpdateDirtyFromSavepoint();
    return true;
}

void LiveDocumentController::UpdateDirtyFromSavepoint() noexcept
{
    if (lifecycle_)
        lifecycle_->SetHistoryDirty(currentDocumentState_ != savedDocumentState_);
}

void LiveDocumentController::MarkSavepoint() noexcept
{
    savedDocumentState_ = currentDocumentState_;
    UpdateDirtyFromSavepoint();
}

void LiveDocumentController::ResetHistoryBaseline(bool markDirty) noexcept
{
    history_.clear();
    historyCursor_ = 0;
    currentDocumentState_ = nextDocumentState_++;
    savedDocumentState_ = markDirty ? 0 : currentDocumentState_;
    UpdateDirtyFromSavepoint();
}

DocumentTransactionResult LiveDocumentController::BeginTransaction(
    std::string label)
{
    if (transaction_)
        return {DocumentTransactionStatus::AlreadyActive,
            L"A document transaction is already active."};
    auto baseline = Capture();
    transaction_ = PendingTransaction{std::move(label), baseline,
        std::move(baseline), false};
    return {DocumentTransactionStatus::Success, {}};
}

DocumentTransactionResult LiveDocumentController::PrepareTransaction(
    const Prepare& prepare)
{
    if (!transaction_)
        return {DocumentTransactionStatus::NotActive,
            L"No document transaction is active."};
    if (!prepare)
        return {DocumentTransactionStatus::PreparationFailed,
            L"The document transaction has no preparation operation."};
    // A failed preparation may have partially modified the private candidate.
    // Restore it from the immutable baseline so a later retry cannot observe
    // those changes.
    BasicSDocumentSnapshot candidate = transaction_->baseline;
    std::wstring error;
    if (!prepare(candidate, error))
    {
        transaction_->candidate = transaction_->baseline;
        transaction_->changed = false;
        return {DocumentTransactionStatus::PreparationFailed,
            std::move(error)};
    }
    // A deleted identity may later be reused by a new Dataset or analysis.
    // Keep the original reference for diagnosis, never reattach it implicitly.
    // Undo restores the complete pre-transaction binding.
    const auto& baseline=transaction_->baseline;
    auto checkProbeSource=[&](auto& key){
        if(key.chart=="normal"||key.chart=="decay"||key.semantics.starts_with("detached:"))return;
        auto before=baseline.datasets.Resolve({key.dataset});
        auto after=candidate.datasets.Resolve({key.dataset});
        auto sameColumn=[&](const std::string& id){
            if(!before||!after)return false;
            for(auto& a:before->dataset.columns)if(a.id==id)
                for(auto& b:after->dataset.columns)if(b.id==id)
                    return a.valueType==b.valueType&&a.unit==b.unit;
            return false;
        };
        bool valid=sameColumn(key.x)&&sameColumn(key.y);
        if(key.chart.starts_with("card:")){
            auto id=key.chart.substr(5);
            auto binding=candidate.datasetBindings.dashboardCards.find(id);
            valid=valid&&binding!=candidate.datasetBindings.dashboardCards.end()&&binding->second.value==key.dataset&&
                candidate.dashboard&&std::any_of(candidate.dashboard->cards.begin(),candidate.dashboard->cards.end(),
                    [&](const auto& c){return c.stableId==id&&c.mapping.xColumnId==key.x&&c.mapping.yColumnId==key.y;});
        }else if(key.chart=="main"){
            valid=valid&&candidate.datasetBindings.mainChart&&candidate.datasetBindings.mainChart->value==key.dataset&&
                candidate.singleChartDataset&&candidate.singleChartDataset->mapping.xColumnId==key.x&&
                candidate.singleChartDataset->mapping.yColumnId==key.y;
        }else if(key.chart.starts_with("life:"))valid=valid&&!after->analysis.empty();
        if(!valid)key.semantics="detached:"+key.semantics;
    };
    for(auto& marker:candidate.datasetBindings.probes.items)checkProbeSource(marker.source);
    std::erase_if(candidate.datasetBindings.probes.ranges,[&](const auto& range){
        auto key=range.source;checkProbeSource(key);return key!=range.source;
    });
    transaction_->candidate = std::move(candidate);
    transaction_->changed = true;
    return {DocumentTransactionStatus::Success, {}};
}

DocumentTransactionResult LiveDocumentController::CommitTransaction(
    const Validate& validate)
{
    if (!transaction_)
        return {DocumentTransactionStatus::NotActive,
            L"No document transaction is active."};
    if (!transaction_->changed)
    {
        transaction_.reset();
        return {DocumentTransactionStatus::NoChange, {}};
    }
    std::wstring error;
    if (validate && !validate(transaction_->candidate, error))
        return {DocumentTransactionStatus::ValidationFailed, std::move(error)};
    if (transaction_->candidate.schemaVersion != kBasicSDocumentSchemaVersion)
        return {DocumentTransactionStatus::RestoreFailed,
            L"Unsupported project schema version."};

    // Validate both participants before either live authority changes.
    EditorStateSession editorProbe;
    const auto editorValidation = editorProbe.CommitDocument(
        transaction_->candidate.singleChart,
        transaction_->candidate.singleChartDataset,
        transaction_->candidate.dashboard,transaction_->candidate.datasets,
        transaction_->candidate.datasetBindings,
        transaction_->candidate.mindMap);
    std::unique_ptr<Workflow::WorkflowCanvasModel> workflowProbe;
    const auto workflowValidation = workflow_->BuildReplacement(
        transaction_->candidate.workflow, workflowProbe);
    if (!editorValidation.Applied())
        return {DocumentTransactionStatus::RestoreFailed,
            editorValidation.error};
    if (!workflowValidation.IsSuccess())
        return {DocumentTransactionStatus::RestoreFailed,
            L"The Workflow document is invalid."};

    const auto mainBefore = editor_->HistoryState();
    const auto workflowBefore = workflow_->History().CurrentState();
    executingHistory_ = true;
    bool workflowRestored = false;
    const bool workflowRecorded = workflow_->History().Execute(
        transaction_->label, [&]
        {
            workflowRestored = Workflow::RestoreWorkflowDocumentSnapshot(
                workflow_->Model(), transaction_->candidate.workflow).
                    IsSuccess();
            return workflowRestored;
        });
    if (!workflowRestored)
    {
        executingHistory_ = false;
        return {DocumentTransactionStatus::RestoreFailed,
            L"The Workflow document could not be restored."};
    }
    // The probe has already validated both the mapping and Registry, including
    // the resolved view. Reuse its private history record, never the mutable
    // transaction draft. PublishValidated assigns a fresh live history ID.
    const auto applied = editor_->PublishValidated(
        std::move(editorProbe.history_.at(editorProbe.historyCursor_)));
    if (!applied.Applied())
    {
        if (workflowRecorded) (void)workflow_->History().Undo();
        executingHistory_ = false;
        return {DocumentTransactionStatus::RestoreFailed, applied.error};
    }
    executingHistory_ = false;
    HistoryEntry entry;
    entry.label = transaction_->label;
    entry.domain = DocumentMutationDomain::CrossDomain;
    entry.mainBefore = mainBefore;
    entry.mainAfter = editor_->HistoryState();
    entry.workflowBefore = workflowBefore;
    entry.workflowAfter = workflow_->History().CurrentState();
    transaction_.reset();
    AppendHistoryEntry(std::move(entry));
    return {DocumentTransactionStatus::Success, {}};
}

void LiveDocumentController::CancelTransaction() noexcept
{
    transaction_.reset();
}

DocumentTransactionResult LiveDocumentController::RestoreSnapshot(
    const BasicSDocumentSnapshot& snapshot, bool markDirty)
{
    if (transaction_)
        return {DocumentTransactionStatus::AlreadyActive,
            L"Cannot restore while a document transaction is active."};
    executingHistory_ = true;
    const auto restored = RestoreBasicSDocumentTransactional(
        snapshot, *editor_, *workflow_);
    if (!restored.IsSuccess())
    {
        executingHistory_ = false;
        return {DocumentTransactionStatus::RestoreFailed, restored.error};
    }
    workflow_->History().ResetAfterLoad();
    executingHistory_ = false;
    RecordCommittedMutation(false);
    ResetHistoryBaseline(markDirty);
    return {DocumentTransactionStatus::Success, {}};
}

ResolvedVisualOutput WorkflowProjectionController::Resolve(
    const Workflow::WorkflowRuntime& runtime,
    const Workflow::WorkflowInstanceStore& store,
    const Workflow::NodeId& requested,
    Workflow::TemporalEvaluationContext temporal,
    Workflow::ResolvedVisualPresentationTiming* timing) const
{
    ResolvedVisualOutput result;
    result.requestedNodeId = requested;
    const auto& graph = runtime.Graph();
    const Workflow::BaseVisualProjection projectBaseVisual =
        [&](const Workflow::NodeId& nodeId) -> std::optional<EditorState>
    {
        const auto projection = Workflow::ResolveVisualProjectionContext(
            graph, nodeId);
        if (!projection.IsResolved()) return std::nullopt;
        const auto* visual = store.FindVisual(*projection.ownerNodeId);
        if (!visual) return std::nullopt;
        EditorState projected;
        if (const auto* saved = std::any_cast<EditorState>(
                &visual->editorSnapshot))
            projected = *saved;
        else ProjectWorkflowVisual(projected, *visual);
        if (visual->dataBinding)
            if (const auto* data = store.FindData(
                    visual->dataBinding->resourceId))
                if (!data->dataset) ProjectWorkflowData(projected, *data);
        return projected;
    };
    std::set<Workflow::NodeId> active;
    std::function<ResolvedVisualOutput(const Workflow::NodeId&)> resolve;
    resolve = [&](const Workflow::NodeId& nodeId) -> ResolvedVisualOutput
    {
        ResolvedVisualOutput current;
        current.requestedNodeId = nodeId;
        if (!active.insert(nodeId).second)
        { current.status = ResolvedVisualOutputStatus::Invalid; return current; }
        struct Guard { std::set<Workflow::NodeId>& set; Workflow::NodeId id;
            ~Guard(){ set.erase(id); } } guard{active, nodeId};
        const auto* node = graph.FindNode(nodeId);
        if (!node) return current;
        const auto& type = node->TypeIdentity();
        if (type == "style" || type == "animation" || type == "statistics" ||
            type == "output")
        {
            const Workflow::WorkflowConnection* input = nullptr;
            for (const auto& [id, connection] : graph.Connections())
            {
                (void)id;
                if (connection.targetNodeId != nodeId ||
                    connection.targetPortId.Value() != "visual.in") continue;
                if (input)
                { current.status = ResolvedVisualOutputStatus::Ambiguous; return current; }
                input = &connection;
            }
            return input ? resolve(input->sourceNodeId) : current;
        }
        if (type == "composite")
        {
            const auto* composite = store.FindComposite(nodeId);
            if (!composite) return current;
            current.status = ResolvedVisualOutputStatus::Resolved;
            current.payload = ResolvedCompositeOutput{*composite};
            return current;
        }
        if (type == "transition")
        {
            auto presentation = Workflow::ResolveVisualPresentation(graph,
                store, nodeId, temporal, projectBaseVisual, nullptr, timing);
            if (!presentation.IsResolved())
            { current.status = ResolvedVisualOutputStatus::Invalid; return current; }
            current.status = ResolvedVisualOutputStatus::Resolved;
            current.payload = ResolvedPresentationOutput{
                std::move(presentation)};
            return current;
        }
        const auto projection = Workflow::ResolveVisualProjectionContext(
            graph, nodeId);
        if (!projection.IsResolved())
        { current.status = ResolvedVisualOutputStatus::Unsupported; return current; }
        const auto projected = projectBaseVisual(nodeId);
        if (!projected) return current;
        std::optional<DataModel::ResolvedChartPresentation> datasetPresentation;
        if (const auto* visual = store.FindVisual(*projection.ownerNodeId))
            for (const auto& [connectionId, connection] : graph.Connections())
            {
                (void)connectionId;
                if (connection.targetNodeId != *projection.ownerNodeId ||
                    connection.targetPortId != Workflow::kChartDatasetInputPortId)
                    continue;
                const auto* resource = store.FindDataForNode(
                    connection.sourceNodeId);
                const auto* dataset=resource?store.ResolveDataset(*resource):nullptr;
                if (!resource || !dataset)
                { current.status = ResolvedVisualOutputStatus::Invalid; return current; }
                auto candidate = DataModel::ResolveDatasetChartView(
                    *dataset, resource->filter, resource->grouping,
                    resource->operations, visual->datasetChartMapping,
                    resource->resourceId.Value());
                if (!candidate.IsReady())
                { current.status = ResolvedVisualOutputStatus::Invalid; return current; }
                datasetPresentation = std::move(candidate);
                break;
            }
        current.status = ResolvedVisualOutputStatus::Resolved;
        current.payload = ResolvedChartOutput{*projection.ownerNodeId,
            *projected, std::move(datasetPresentation)};
        return current;
    };
    return resolve(requested);
}
}
