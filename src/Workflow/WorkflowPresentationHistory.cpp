#include "Workflow/WorkflowPresentationHistory.h"

#include <utility>

namespace Workflow
{
namespace
{
bool SameDataResources(const WorkflowInstanceStore& left,
    const WorkflowInstanceStore& right) noexcept
{
    if (left.DataNodeResources() != right.DataNodeResources() ||
        left.DataResources().size() != right.DataResources().size())
        return false;
    auto a = left.DataResources().begin();
    auto b = right.DataResources().begin();
    for (; a != left.DataResources().end(); ++a, ++b)
        if (a->first != b->first ||
            a->second.resourceId != b->second.resourceId ||
            a->second.series != b->second.series ||
            a->second.dataset != b->second.dataset ||
            a->second.datasetId != b->second.datasetId)
            return false;
    return true;
}

bool SameDatasetChartMappings(const WorkflowInstanceStore& left,
    const WorkflowInstanceStore& right) noexcept
{
    if (left.VisualInstances().size() != right.VisualInstances().size())
        return false;
    auto a = left.VisualInstances().begin();
    auto b = right.VisualInstances().begin();
    for (; a != left.VisualInstances().end(); ++a, ++b)
        if (a->first != b->first ||
            a->second.datasetChartMapping != b->second.datasetChartMapping)
            return false;
    return true;
}

template <typename Map, typename Revision>
bool SameKeyedRevisions(const Map& left, const Map& right,
    Revision revision) noexcept
{
    if (left.size() != right.size()) return false;
    auto a = left.begin();
    auto b = right.begin();
    for (; a != left.end(); ++a, ++b)
        if (a->first != b->first || revision(a->second) != revision(b->second))
            return false;
    return true;
}

bool SameInstanceRevisions(const WorkflowInstanceStore& left,
    const WorkflowInstanceStore& right) noexcept
{
    const auto revision = [](const auto& value) { return value.revision; };
    if (!SameKeyedRevisions(left.VisualInstances(), right.VisualInstances(), revision) ||
        !SameKeyedRevisions(left.MatrixInstances(), right.MatrixInstances(), revision) ||
        !SameKeyedRevisions(left.MatrixSourceInstances(),
            right.MatrixSourceInstances(), revision) ||
        !SameKeyedRevisions(left.CompositeInstances(),
            right.CompositeInstances(), revision) ||
        !SameKeyedRevisions(left.TransitionInstances(),
            right.TransitionInstances(), revision) ||
        !SameKeyedRevisions(left.DatasetTransformationInstances(),
            right.DatasetTransformationInstances(), [](const auto& value)
            { return value ? value->revision : 0; }) ||
        !SameKeyedRevisions(left.DatasetStatisticsInstances(),
            right.DatasetStatisticsInstances(), [](const auto& value)
            { return value ? value->revision : 0; }))
        return false;
    return SameKeyedRevisions(left.RelationSamplingInstances(),
        right.RelationSamplingInstances(), [](const auto& value)
        { return value ? value->revision : 0; });
}

bool SameHistoryState(const WorkflowDocumentSnapshot& left,
    const WorkflowDocumentSnapshot& right) noexcept
{
    if (left.schemaVersion != right.schemaVersion ||
        left.workflowId != right.workflowId ||
        left.nodes.size() != right.nodes.size() ||
        left.connections.size() != right.connections.size() ||
        left.presentation != right.presentation ||
        !SameDataResources(left.instances, right.instances) ||
        !SameDatasetChartMappings(left.instances, right.instances) ||
        !SameInstanceRevisions(left.instances, right.instances))
        return false;
    for (std::size_t index = 0; index < left.nodes.size(); ++index)
    {
        const auto& a = left.nodes[index];
        const auto& b = right.nodes[index];
        if (a.kind != b.kind || a.id != b.id || a.label != b.label ||
            a.name != b.name) return false;
    }
    for (std::size_t index = 0; index < left.connections.size(); ++index)
    {
        const auto& a = left.connections[index];
        const auto& b = right.connections[index];
        if (a.connection.id != b.connection.id ||
            a.connection.sourceNodeId != b.connection.sourceNodeId ||
            a.connection.sourcePortId != b.connection.sourcePortId ||
            a.connection.targetNodeId != b.connection.targetNodeId ||
            a.connection.targetPortId != b.connection.targetPortId ||
            a.style != b.style || a.route != b.route)
            return false;
    }
    return true;
}
}

WorkflowPresentationHistory::WorkflowPresentationHistory(
    WorkflowCanvasModel& model) noexcept
    : model_(&model), observed_(CaptureWorkflowDocumentSnapshot(model)) {}

bool WorkflowPresentationHistory::Begin(std::string label)
{
    if (!model_ || pending_) return false;
    pending_ = Pending{std::move(label), CaptureWorkflowDocumentSnapshot(*model_),
        currentRevision_};
    return true;
}

bool WorkflowPresentationHistory::Commit()
{
    if (!model_ || !pending_) return false;
    WorkflowDocumentSnapshot after = CaptureWorkflowDocumentSnapshot(*model_);
    if (SameHistoryState(after, pending_->before))
    {
        pending_.reset();
        return false;
    }
    Transaction transaction{std::move(pending_->label), std::move(pending_->before),
        std::move(after), pending_->beforeRevision, nextRevision_++};
    pending_.reset();
    undo_.push_back(std::move(transaction));
    if (undo_.size() > kMaximumTransactions) undo_.erase(undo_.begin());
    redo_.clear();
    currentRevision_ = undo_.back().afterRevision;
    observed_ = undo_.back().after;
    if (observer_)
        observer_({HistoryOperation::Commit, undo_.back().beforeRevision,
            undo_.back().afterRevision});
    return true;
}

bool WorkflowPresentationHistory::RecordObservedMutation(std::string label)
{
    if (!model_ || pending_) return false;
    auto after = CaptureWorkflowDocumentSnapshot(*model_);
    Transaction transaction{std::move(label), observed_, std::move(after),
        currentRevision_, nextRevision_++};
    undo_.push_back(std::move(transaction));
    if (undo_.size() > kMaximumTransactions) undo_.erase(undo_.begin());
    redo_.clear();
    currentRevision_ = undo_.back().afterRevision;
    observed_ = undo_.back().after;
    if (observer_)
        observer_({HistoryOperation::Commit, undo_.back().beforeRevision,
            undo_.back().afterRevision});
    return true;
}

void WorkflowPresentationHistory::Cancel() noexcept { pending_.reset(); }

bool WorkflowPresentationHistory::Execute(std::string label,
    const std::function<bool()>& mutation)
{
    if (!Begin(std::move(label))) return false;
    if (!mutation())
    {
        const auto before = pending_->before;
        pending_.reset();
        (void)RestoreWorkflowDocumentSnapshot(*model_, before);
        return false;
    }
    return Commit();
}

bool WorkflowPresentationHistory::Undo()
{
    if (!model_ || pending_ || undo_.empty()) return false;
    Transaction transaction = std::move(undo_.back());
    undo_.pop_back();
    if (!RestoreWorkflowDocumentSnapshot(*model_, transaction.before).IsSuccess())
    { undo_.push_back(std::move(transaction)); return false; }
    currentRevision_ = transaction.beforeRevision;
    observed_ = transaction.before;
    if (observer_)
        observer_({HistoryOperation::Undo, transaction.afterRevision,
            transaction.beforeRevision});
    redo_.push_back(std::move(transaction));
    return true;
}

bool WorkflowPresentationHistory::Redo()
{
    if (!model_ || pending_ || redo_.empty()) return false;
    Transaction transaction = std::move(redo_.back());
    redo_.pop_back();
    if (!RestoreWorkflowDocumentSnapshot(*model_, transaction.after).IsSuccess())
    { redo_.push_back(std::move(transaction)); return false; }
    currentRevision_ = transaction.afterRevision;
    observed_ = transaction.after;
    if (observer_)
        observer_({HistoryOperation::Redo, transaction.beforeRevision,
            transaction.afterRevision});
    undo_.push_back(std::move(transaction));
    return true;
}

bool WorkflowPresentationHistory::CanUndo() const noexcept
{ return !pending_ && !undo_.empty(); }
bool WorkflowPresentationHistory::CanRedo() const noexcept
{ return !pending_ && !redo_.empty(); }
std::size_t WorkflowPresentationHistory::UndoCount() const noexcept { return undo_.size(); }
std::size_t WorkflowPresentationHistory::RedoCount() const noexcept { return redo_.size(); }
bool WorkflowPresentationHistory::IsPersistenceDirty() const noexcept
{ return currentRevision_ != savedRevision_; }
void WorkflowPresentationHistory::MarkSaved() noexcept { savedRevision_ = currentRevision_; }
void WorkflowPresentationHistory::ResetAfterLoad() noexcept
{
    pending_.reset(); undo_.clear(); redo_.clear();
    currentRevision_ = nextRevision_++;
    savedRevision_ = currentRevision_;
    if (model_) observed_ = CaptureWorkflowDocumentSnapshot(*model_);
    if (observer_)
        observer_({HistoryOperation::Reset, 0, currentRevision_});
}
}
