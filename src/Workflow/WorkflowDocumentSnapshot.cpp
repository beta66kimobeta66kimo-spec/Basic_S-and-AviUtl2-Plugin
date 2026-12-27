#include "Workflow/WorkflowDocumentSnapshot.h"

#include <algorithm>
#include <charconv>
#include <map>

namespace Workflow
{
namespace
{
std::optional<WorkflowNodeFactoryKind> FactoryKind(std::string_view type)
{
    if (type == "data") return WorkflowNodeFactoryKind::Data;
    if (type == "chart") return WorkflowNodeFactoryKind::Chart;
    if (type == "function") return WorkflowNodeFactoryKind::Function;
    if (type == "style") return WorkflowNodeFactoryKind::Style;
    if (type == "animation") return WorkflowNodeFactoryKind::Animation;
    if (type == "statistics") return WorkflowNodeFactoryKind::StatisticalAnalysis;
    if (type == "matrix-source") return WorkflowNodeFactoryKind::MatrixSource;
    if (type == "matrix-operation" || type == "matrix")
        return WorkflowNodeFactoryKind::MatrixOperation;
    if (type == "heatmap") return WorkflowNodeFactoryKind::Heatmap;
    if (type == "composite") return WorkflowNodeFactoryKind::Composite;
    if (type == "transition") return WorkflowNodeFactoryKind::Transition;
    if (type == "relation-sampling")
        return WorkflowNodeFactoryKind::RelationSampling;
    if (type == "dataset-transform")
        return WorkflowNodeFactoryKind::DatasetTransformation;
    if (type == "dataset-statistics")
        return WorkflowNodeFactoryKind::DatasetStatistics;
    if (type == "output") return WorkflowNodeFactoryKind::Output;
    return std::nullopt;
}

std::optional<std::uint64_t> Ordinal(const std::string& id)
{
    const auto separator = id.find_last_of('.');
    if (separator == std::string::npos || separator + 1 == id.size())
        return std::nullopt;
    std::uint64_t result = 0;
    const char* first = id.data() + separator + 1;
    const char* last = id.data() + id.size();
    const auto parsed = std::from_chars(first, last, result);
    if (parsed.ec != std::errc{} || parsed.ptr != last || result == 0)
        return std::nullopt;
    return result;
}

}

WorkflowDocumentSnapshot CaptureWorkflowDocumentSnapshot(
    const WorkflowCanvasModel& model)
{
    WorkflowDocumentSnapshot result;
    result.workflowId = model.session_.Current().workflowId;
    for (const auto& [id, node] : model.runtime_.Graph().Nodes())
        if (const auto kind = FactoryKind(node.TypeIdentity()))
            result.nodes.push_back({*kind, id, node.Label(), node.Name()});
    for (const auto& [id, connection] : model.runtime_.Graph().Connections())
        result.connections.push_back({connection, model.ConnectionStyle(id),
            model.ConnectionRoute(id)});
    result.instances = model.instanceStore_;
    result.presentation = CaptureWorkflowPresentation(model);
    return result;
}

WorkflowDocumentRestoreResult BuildWorkflowDocumentReplacement(
    const WorkflowDocumentSnapshot& snapshot,
    std::unique_ptr<WorkflowCanvasModel>& replacement)
{
    if (snapshot.schemaVersion != kWorkflowDocumentSnapshotVersion)
        return {WorkflowDocumentRestoreStatus::UnsupportedVersion};
    if (!snapshot.workflowId.IsValid())
        return {WorkflowDocumentRestoreStatus::InvalidIdentity};

    auto candidate = std::make_unique<WorkflowCanvasModel>(snapshot.workflowId);
    const auto populated = candidate->PopulateDocumentSnapshot(snapshot);
    if (!populated.IsSuccess()) return populated;
    replacement = std::move(candidate);
    return {WorkflowDocumentRestoreStatus::Success};
}

WorkflowDocumentRestoreResult WorkflowCanvasModel::PopulateDocumentSnapshot(
    const WorkflowDocumentSnapshot& snapshot)
{
    const auto counter = [&](WorkflowNodeFactoryKind kind) -> std::uint64_t*
    {
        switch (kind)
        {
        case WorkflowNodeFactoryKind::Data: return &nextDataId_;
        case WorkflowNodeFactoryKind::Chart: return &nextChartId_;
        case WorkflowNodeFactoryKind::Function: return &nextFunctionId_;
        case WorkflowNodeFactoryKind::Style: return &nextStyleId_;
        case WorkflowNodeFactoryKind::Animation: return &nextAnimationId_;
        case WorkflowNodeFactoryKind::StatisticalAnalysis:
            return &nextStatisticalAnalysisId_;
        case WorkflowNodeFactoryKind::MatrixSource:
            return &nextMatrixSourceId_;
        case WorkflowNodeFactoryKind::MatrixOperation:
            return &nextMatrixOperationId_;
        case WorkflowNodeFactoryKind::Heatmap: return &nextHeatmapId_;
        case WorkflowNodeFactoryKind::Composite:
            return &nextCompositeId_;
        case WorkflowNodeFactoryKind::Transition:
            return &nextTransitionId_;
        case WorkflowNodeFactoryKind::RelationSampling:
            return &nextRelationSamplingId_;
        case WorkflowNodeFactoryKind::Output: return &nextOutputId_;
        case WorkflowNodeFactoryKind::DatasetTransformation:
            return &nextDatasetTransformationId_;
        case WorkflowNodeFactoryKind::DatasetStatistics:
            return &nextDatasetStatisticsId_;
        }
        return nullptr;
    };
    std::vector<const WorkflowDocumentNodeRecord*> orderedNodes;
    orderedNodes.reserve(snapshot.nodes.size());
    for (const auto& record : snapshot.nodes) orderedNodes.push_back(&record);
    std::sort(orderedNodes.begin(), orderedNodes.end(),
        [](const auto* left, const auto* right)
        {
            if (left->kind != right->kind) return left->kind < right->kind;
            return Ordinal(left->id.Value()).value_or(0) <
                Ordinal(right->id.Value()).value_or(0);
        });
    for (const auto* recordPointer : orderedNodes)
    {
        const auto& record = *recordPointer;
        const auto ordinal = Ordinal(record.id.Value());
        std::uint64_t* next = counter(record.kind);
        const auto presentation = std::find_if(snapshot.presentation.nodes.begin(),
            snapshot.presentation.nodes.end(), [&](const NodePresentation& value)
            { return value.nodeId == record.id; });
        if (!record.id.IsValid() || !ordinal || !next ||
            presentation == snapshot.presentation.nodes.end())
            return {WorkflowDocumentRestoreStatus::InvalidNode};
        *next = *ordinal;
        const DataResourceState* savedData =
            record.kind == WorkflowNodeFactoryKind::Data
            ? snapshot.instances.FindDataForNode(record.id) : nullptr;
        const auto* savedDataset=savedData?
            snapshot.instances.ResolveDataset(*savedData):nullptr;
        const auto created = savedDataset
            ? CreateDatasetNode(*savedDataset, presentation->position)
            : CreateNode(record.kind, presentation->position);
        if (!created || *created != record.id ||
            !runtime_.SetNodeName(*created, record.name) ||
            !runtime_.SetNodeLabel(*created, record.label))
            return {WorkflowDocumentRestoreStatus::InvalidNode};
    }

    std::vector<const WorkflowDocumentConnectionRecord*> orderedConnections;
    orderedConnections.reserve(snapshot.connections.size());
    for (const auto& record : snapshot.connections)
        orderedConnections.push_back(&record);
    std::sort(orderedConnections.begin(), orderedConnections.end(),
        [](const auto* left, const auto* right)
        {
            return Ordinal(left->connection.id.Value()).value_or(0) <
                Ordinal(right->connection.id.Value()).value_or(0);
        });
    for (const auto* recordPointer : orderedConnections)
    {
        const auto& record = *recordPointer;
        const auto ordinal = Ordinal(record.connection.id.Value());
        if (!ordinal || !BeginConnectionDrag(
                record.connection.sourceNodeId, record.connection.sourcePortId))
            return {WorkflowDocumentRestoreStatus::InvalidConnection};
        nextConnectionId_ = *ordinal;
        const auto connected = CompleteConnectionDrag(
            record.connection.targetNodeId, record.connection.targetPortId);
        if (!connected.IsValid() ||
            !runtime_.Graph().FindConnection(record.connection.id) ||
            !SetConnectionStyle(record.connection.id, record.style) ||
            !SetConnectionRoutePresentation(
                record.connection.id, record.route))
            return {WorkflowDocumentRestoreStatus::InvalidConnection};
    }

    if (!instanceStore_.RestorePersistentStateFrom(snapshot.instances))
        return {WorkflowDocumentRestoreStatus::InvalidInstanceState};
    const auto presentation = RestoreWorkflowPresentation(
        *this, snapshot.presentation);
    if (!presentation.IsSuccess())
        return {WorkflowDocumentRestoreStatus::InvalidPresentation};
    std::uint64_t maximumSectionOrdinal = 0;
    for (const auto& [sectionId, section] : sections_)
    {
        (void)section;
        maximumSectionOrdinal = std::max(maximumSectionOrdinal,
            Ordinal(sectionId.value).value_or(0));
    }
    nextSectionId_ = maximumSectionOrdinal + 1;
    return {WorkflowDocumentRestoreStatus::Success};
}

void WorkflowCanvasModel::ResetForDocumentRestore(WorkflowId workflowId)
{
    // Keep the model, runtime and instance-store objects at their existing
    // addresses. Node evaluators own non-owning pointers to these authorities.
    runtime_ = WorkflowRuntime{};
    // Resolver lifetime belongs to the open editor, not a serialized snapshot.
    WorkflowInstanceStore empty;
    empty.SetDatasetResolver(std::move(instanceStore_.datasetResolver_),
        std::move(instanceStore_.revisionResolver_));
    instanceStore_=std::move(empty);
    session_ = WorkflowEditorSession(std::move(workflowId), runtime_.Graph());
    viewport_ = WorkflowViewport{};
    presentations_.clear();
    sections_.clear();
    connectionStyles_.clear();
    connectionRoutes_.clear();
    connectionOrigin_.reset();
    nextDataId_ = nextChartId_ = nextFunctionId_ = nextStyleId_ = 1;
    nextAnimationId_ = nextStatisticalAnalysisId_ = nextMatrixSourceId_ = 1;
    nextMatrixOperationId_ = nextHeatmapId_ = nextCompositeId_ = 1;
    nextTransitionId_ = nextRelationSamplingId_ = nextOutputId_ = 1;
    nextDatasetTransformationId_ = nextDatasetStatisticsId_ = 1;
    nextConnectionId_ = nextSectionId_ = 1;
}

WorkflowDocumentRestoreResult RestoreWorkflowDocumentSnapshot(
    WorkflowCanvasModel& model, const WorkflowDocumentSnapshot& snapshot)
{
    std::unique_ptr<WorkflowCanvasModel> replacement;
    const auto result = BuildWorkflowDocumentReplacement(snapshot, replacement);
    if (!result.IsSuccess() || !replacement) return result;

    const WorkflowEditorContext previousContext = model.session_.Current();
    // The replacement above is validation-only. Moving its runtime would also
    // move evaluators whose non-owning store/runtime pointers still target the
    // replacement model. Rebuild on the stable live authorities instead.
    model.ResetForDocumentRestore(snapshot.workflowId);
    const auto committed = model.PopulateDocumentSnapshot(snapshot);
    if (!committed.IsSuccess()) return committed;

    model.session_ = WorkflowEditorSession(snapshot.workflowId,
        model.runtime_.Graph());
    if (previousContext.activeNodeId &&
        model.runtime_.Graph().FindNode(*previousContext.activeNodeId))
    {
        const auto activated = model.session_.SetActiveNode(
            *previousContext.activeNodeId);
        if (activated.IsSuccess() && previousContext.editorTarget !=
                model.session_.Current().editorTarget)
            (void)model.session_.SetEditorTarget(previousContext.editorTarget);
    }
    return result;
}
}
