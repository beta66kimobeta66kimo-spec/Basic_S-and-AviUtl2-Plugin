#include "Application/PersistentValueRecords.h"
#include "DataViewPresentation.h"

#include <algorithm>
#include <cmath>
#include <set>
#include <typeinfo>

namespace Application
{
namespace
{
PersistentRecordResult Failure(PersistentRecordStatus status,
    std::string diagnostic)
{
    return {status, std::move(diagnostic)};
}

PersistentRecordResult CaptureEditor(const std::any& source,
    std::string_view owner, PersistentEditorStateRecord& destination)
{
    destination = {};
    if (!source.has_value()) return {PersistentRecordStatus::Success, {}};
    const auto* state = std::any_cast<EditorState>(&source);
    if (!state)
        return Failure(PersistentRecordStatus::UnsupportedEditorState,
            "unsupported editor snapshot at " + std::string(owner));
    std::wstring error;
    if (!ValidateEditorState(*state, error))
        return Failure(PersistentRecordStatus::InvalidValue,
            "invalid editor snapshot at " + std::string(owner));
    destination.kind = PersistentEditorStateKind::EditorState;
    destination.value = *state;
    return {PersistentRecordStatus::Success, {}};
}

PersistentRecordResult RestoreEditor(const PersistentEditorStateRecord& source,
    std::string_view owner, std::any& destination)
{
    if (source.version != kPersistentValueRecordVersion)
        return Failure(PersistentRecordStatus::UnsupportedVersion,
            "unsupported editor record at " + std::string(owner));
    if (source.kind == PersistentEditorStateKind::None)
    {
        destination.reset();
        return {PersistentRecordStatus::Success, {}};
    }
    if (source.kind != PersistentEditorStateKind::EditorState)
        return Failure(PersistentRecordStatus::UnsupportedEditorState,
            "unknown editor record tag at " + std::string(owner));
    std::wstring error;
    if (!ValidateEditorState(source.value, error))
        return Failure(PersistentRecordStatus::InvalidValue,
            "invalid editor record at " + std::string(owner));
    destination = source.value;
    return {PersistentRecordStatus::Success, {}};
}
}

void MigrateLegacyDatasetRegistry(BasicSProjectRecord& candidate)
{
    if(!candidate.datasets.empty())return;
    if(candidate.singleChartDataset)
    {
        DatasetRecord dataset{DeterministicDatasetId("main.dataset"),
            L"Main Dataset",1,candidate.singleChartDataset->dataset,{}};
        dataset.dependencies.push_back({DatasetDependencyKind::MainChart,
            "main.chart"});
        dataset.dependencies.push_back({DatasetDependencyKind::MainAnalysis,
            "main.analysis"});
        candidate.datasetBindings.mainChart=dataset.id;
        candidate.datasetBindings.mainAnalysis=dataset.id;
        candidate.datasetBindings.statisticalInference=dataset.id;
        if(candidate.dashboard)
            for(const auto& card:candidate.dashboard->cards)
            {
                candidate.datasetBindings.dashboardCards[card.stableId]=dataset.id;
                dataset.dependencies.push_back({DatasetDependencyKind::DashboardCard,
                    card.stableId});
            }
        candidate.activeDatasetId=dataset.id;
        candidate.datasets.push_back(std::move(dataset));
    }
    for(const auto& resource:candidate.workflow.instances.dataResources)
    {
        if(resource.kind!=PersistentDataResourceKind::TypedDataset)continue;
        const auto id=DeterministicDatasetId("workflow.resource."+
            resource.resourceId.Value());
        candidate.datasets.push_back({id,L"Workflow Dataset",1,
            resource.dataset,{{DatasetDependencyKind::WorkflowResource,
                resource.resourceId.Value()}}});
        candidate.datasetBindings.workflowResources[resource.resourceId]=id;
        if(!candidate.activeDatasetId)candidate.activeDatasetId=id;
    }
}

PersistentRecordResult CapturePersistentProjectRecord(
    const BasicSDocumentSnapshot& snapshot, BasicSProjectRecord& record)
{
    if (snapshot.schemaVersion != kBasicSDocumentSchemaVersion ||
        snapshot.workflow.schemaVersion !=
            Workflow::kWorkflowDocumentSnapshotVersion)
        return Failure(PersistentRecordStatus::UnsupportedVersion,
            "unsupported document snapshot version");
    std::wstring editorError;
    if (!ValidateEditorState(snapshot.singleChart, editorError))
        return Failure(PersistentRecordStatus::InvalidValue,
            "invalid Single Chart state");
    if(snapshot.mindMap)
    {
        std::wstring diagnostic;
        if(!snapshot.mindMap->IsValid(&diagnostic))
            return Failure(PersistentRecordStatus::InvalidValue,
                "invalid Mind Map state");
    }

    BasicSProjectRecord candidate;
    candidate.singleChart = snapshot.singleChart;
    candidate.singleChartDataset = snapshot.singleChartDataset;
    candidate.dashboard = snapshot.dashboard;
    for (const auto& id : snapshot.datasets.OrderedIds())
        candidate.datasets.push_back(*snapshot.datasets.Resolve(id));
    for(const auto& [_,pipeline]:snapshot.datasets.Pipelines())
        candidate.transformationPipelines.push_back(pipeline);
    candidate.activeDatasetId = snapshot.datasets.ActiveId();
    candidate.datasetBindings = snapshot.datasetBindings;
    candidate.mindMap = snapshot.mindMap;
    candidate.workflow.workflowId = snapshot.workflow.workflowId;
    candidate.workflow.nodes = snapshot.workflow.nodes;
    candidate.workflow.connections = snapshot.workflow.connections;
    candidate.workflow.presentation = snapshot.workflow.presentation;
    const auto& store = snapshot.workflow.instances;
    auto& instances = candidate.workflow.instances;

    for (const auto& [id, state] : store.DataResources())
    {
        PersistentDataResourceRecord value;
        value.resourceId = id;
        const auto binding=snapshot.datasetBindings.workflowResources.find(id);
        const DatasetId* boundId=binding==snapshot.datasetBindings.workflowResources.end()
            ? (state.datasetId?&*state.datasetId:nullptr):&binding->second;
        if(state.datasetId&&boundId&&*state.datasetId!=*boundId)
            return Failure(PersistentRecordStatus::InvalidValue,
                "Workflow Dataset binding is inconsistent " + id.Value());
        const auto* registered=boundId?snapshot.datasets.Resolve(*boundId):nullptr;
        if(boundId)candidate.datasetBindings.workflowResources[id]=*boundId;
        if (state.dataset || state.datasetId)
        {
            const auto* dataset=state.dataset?&*state.dataset:
                (registered?&registered->dataset:nullptr);
            if (!dataset || !dataset->IsValid())
                return Failure(PersistentRecordStatus::InvalidValue,
                    "invalid Dataset resource " + id.Value());
            value.kind = PersistentDataResourceKind::TypedDataset;
            value.dataset = *dataset;
            value.filter = state.filter;
            value.grouping = state.grouping;
            value.operations = state.operations;
        }
        else
        {
            value.kind = PersistentDataResourceKind::DataSeries;
            value.series = state.series;
        }
        const auto captured = CaptureEditor(state.editorSnapshot,
            "data resource " + id.Value(), value.editor);
        if (!captured.IsSuccess()) return captured;
        instances.dataResources.push_back(std::move(value));
    }
    for (const auto& [node, resource] : store.DataNodeResources())
        instances.dataNodes.push_back({node, resource});
    for (const auto& [id, state] : store.VisualInstances())
    {
        PersistentVisualNodeRecord value{id, state.chart, state.style,
            state.animation, state.dataBinding, state.matrixBinding,
            state.datasetChartMapping, {}, state.mathematicalRelation};
        const auto captured = CaptureEditor(state.editorSnapshot,
            "visual node " + id.Value(), value.editor);
        if (!captured.IsSuccess()) return captured;
        instances.visuals.push_back(std::move(value));
    }
    for (const auto& [id, state] : store.MatrixInstances())
        instances.matrices.push_back({id, state.outputResourceId,
            state.history.CapturePersistentRecord(), state.upstreamA,
            state.upstreamB, state.upstreamASource, state.upstreamBSource,
            state.localB});
    for (const auto& [id, state] : store.MatrixSourceInstances())
        instances.matrixSources.push_back({id, state.outputResourceId,
            state.matrix, state.mode, state.importedOneDimensional,
            state.reshape});
    for (const auto& [id, state] : store.CompositeInstances())
    {
        PersistentCompositeRecord value;
        value.nodeId = id;
        value.canvasWidth = state.canvasWidth;
        value.canvasHeight = state.canvasHeight;
        value.elements.reserve(state.elements.size());
        for (const auto& element : state.elements)
            value.elements.push_back({element.connectionId,
                element.sourceVisualNodeId, element.x, element.y,
                element.width, element.height, element.zOrder,
                element.visible, element.backgroundOpacity});
        instances.composites.push_back(std::move(value));
    }
    for (const auto& [id, state] : store.TransitionInstances())
    {
        instances.transitions.push_back({kPersistentValueRecordVersion, id,
            state.mode, state.previewProgress, state.easing, state.pointStart,
            state.pointEnd, state.integralUpperStart, state.integralUpperEnd,
            state.previewDurationSeconds, state.strategySelection,
            state.appearance, state.motion, state.mathematicalAnimation});
    }
    for (const auto& [id, state] : store.RelationSamplingInstances())
    {
        if (!state)
            return Failure(PersistentRecordStatus::InvalidValue,
                "null relation sampling state at " + id.Value());
        instances.relationSampling.push_back({kPersistentValueRecordVersion,
            id, state->specification});
    }
    for (const auto& [id, state] : store.DatasetTransformationInstances())
    {
        if (!state) return Failure(PersistentRecordStatus::InvalidValue,
            "null Dataset transformation state at " + id.Value());
        instances.datasetTransformations.push_back({
            state->research.method==Workflow::ResearchOperation::None ? kPersistentValueRecordVersion : 2u,
            id, state->pipeline, state->revision,state->research});
    }
    for (const auto& [id, state] : store.DatasetStatisticsInstances())
    {
        if (!state) return Failure(PersistentRecordStatus::InvalidValue,
            "null Dataset statistics state at " + id.Value());
        instances.datasetStatistics.push_back({kPersistentValueRecordVersion,
            id, state->columnId, state->percentiles, state->missingPolicy,
            state->revision});
    }
    // A pre-v14 live document is migrated by stable legacy location. Never
    // deduplicate by label or payload: two old resources remain two datasets.
    MigrateLegacyDatasetRegistry(candidate);
    record = std::move(candidate);
    return {PersistentRecordStatus::Success, {}};
}

PersistentRecordResult BuildDocumentSnapshot(
    const BasicSProjectRecord& record, BasicSDocumentSnapshot& snapshot)
{
    if (record.schemaVersion != 1 ||
        record.workflow.version != kPersistentValueRecordVersion ||
        record.workflow.instances.version != kPersistentValueRecordVersion)
        return Failure(PersistentRecordStatus::UnsupportedVersion,
            "unsupported persistent record version");
    if (!record.workflow.workflowId.IsValid())
        return Failure(PersistentRecordStatus::InvalidIdentity,
            "invalid workflow identity");
    std::wstring editorError;
    if (!ValidateEditorState(record.singleChart, editorError))
        return Failure(PersistentRecordStatus::InvalidValue,
            "invalid Single Chart record");
    if (record.singleChartDataset)
    {
        if (!record.singleChartDataset->dataset.IsValid() ||
            !DataModel::ResolveDatasetChartView(
                record.singleChartDataset->dataset,
                record.singleChartDataset->filter,
                record.singleChartDataset->grouping,
                record.singleChartDataset->operations,
                record.singleChartDataset->mapping).IsReady())
            return Failure(PersistentRecordStatus::InvalidValue,
                "invalid Standalone Dataset Chart record");
    }
    Workflow::WorkflowInstanceStore store;
    std::set<Workflow::ResourceId> consumedDataResources;
    for (const auto& mapping : record.workflow.instances.dataNodes)
    {
        const auto found = std::find_if(
            record.workflow.instances.dataResources.begin(),
            record.workflow.instances.dataResources.end(),
            [&](const auto& value)
            { return value.resourceId == mapping.resourceId; });
        if (found == record.workflow.instances.dataResources.end())
            return Failure(PersistentRecordStatus::InvalidValue,
                "invalid Data record " + mapping.nodeId.Value());
        const bool legacySeriesRecord =
            found->version == kPersistentValueRecordVersion &&
            found->kind == PersistentDataResourceKind::DataSeries;
        const bool currentRecord = found->version == 2 ||
            found->version == kPersistentDataResourceRecordVersion;
        if ((!legacySeriesRecord && !currentRecord) ||
            (found->kind != PersistentDataResourceKind::DataSeries &&
             found->kind != PersistentDataResourceKind::TypedDataset))
            return Failure(PersistentRecordStatus::UnsupportedVersion,
                "unsupported Data resource record " + mapping.resourceId.Value());
        const auto registered = found->kind ==
                PersistentDataResourceKind::TypedDataset
            ? ((found->dataset.schemaVersion !=
                    DataModel::kTypedDatasetSchemaVersionV1 &&
                found->dataset.schemaVersion != DataModel::kTypedDatasetSchemaVersionV2 &&
                found->dataset.schemaVersion !=
                    DataModel::kTypedDatasetSchemaVersion)
                ? Workflow::InstanceStateError::UnsupportedResourceType
                : store.RegisterDatasetNode(mapping.nodeId, mapping.resourceId,
                    found->dataset))
            : store.RegisterDataNode(mapping.nodeId, mapping.resourceId,
                found->series);
        if (registered == Workflow::InstanceStateError::UnsupportedResourceType)
            return Failure(PersistentRecordStatus::UnsupportedVersion,
                "unsupported Dataset schema at " + mapping.resourceId.Value());
        if (registered != Workflow::InstanceStateError::None)
            return Failure(PersistentRecordStatus::InvalidValue,
                "invalid Data record " + mapping.nodeId.Value());
        if (found->kind == PersistentDataResourceKind::TypedDataset &&
            (!found->operations.empty() || found->filter || found->grouping) &&
            store.SetDatasetAnalysis(mapping.resourceId, found->dataset,
                found->filter, found->grouping, found->operations) !=
                Workflow::InstanceStateError::None)
            return Failure(PersistentRecordStatus::InvalidValue,
                "invalid Dataset operation provenance " + mapping.resourceId.Value());
        consumedDataResources.insert(mapping.resourceId);
        std::any editor;
        const auto restored = RestoreEditor(found->editor,
            "data resource " + mapping.resourceId.Value(), editor);
        if (!restored.IsSuccess()) return restored;
        if (store.SetDataEditorSnapshot(mapping.resourceId, std::move(editor)) !=
            Workflow::InstanceStateError::None) return Failure(
                PersistentRecordStatus::InvalidValue,
                "failed to restore Data editor record");
    }
    if (consumedDataResources.size() !=
        record.workflow.instances.dataResources.size())
        return Failure(PersistentRecordStatus::InvalidValue,
            "orphan or duplicate Data resource record");

    for (const auto& value : record.workflow.instances.visuals)
    {
        Workflow::VisualNodeState state;
        state.nodeId = value.nodeId;
        state.chart = value.chart;
        state.style = value.style;
        state.animation = value.animation;
        state.datasetChartMapping = value.datasetChartMapping;
        state.mathematicalRelation = value.mathematicalRelation;
        if (store.RegisterVisualNode(value.nodeId, state) !=
            Workflow::InstanceStateError::None)
            return Failure(PersistentRecordStatus::InvalidValue,
                "invalid Visual record " + value.nodeId.Value());
        auto* destination = store.FindVisual(value.nodeId);
        destination->dataBinding = value.dataBinding;
        destination->matrixBinding = value.matrixBinding;
        const auto restored = RestoreEditor(value.editor,
            "visual node " + value.nodeId.Value(), destination->editorSnapshot);
        if (!restored.IsSuccess()) return restored;
    }
    for (const auto& value : record.workflow.instances.matrices)
    {
        if (store.RegisterMatrixNode(value.nodeId, value.outputResourceId) !=
            Workflow::InstanceStateError::None)
            return Failure(PersistentRecordStatus::InvalidValue,
                "invalid Matrix record " + value.nodeId.Value());
        auto history = MatrixOperations::MatrixOperationHistory::
            FromPersistentRecord(value.history);
        if (!history)
            return Failure(PersistentRecordStatus::InvalidValue,
                "invalid Matrix history " + value.nodeId.Value());
        auto* destination = store.FindMatrix(value.nodeId);
        destination->history = std::move(*history);
        destination->upstreamA = value.upstreamA;
        destination->upstreamB = value.upstreamB;
        destination->upstreamASource = value.upstreamASource;
        destination->upstreamBSource = value.upstreamBSource;
        destination->localB = value.localB;
    }
    for (const auto& value : record.workflow.instances.matrixSources)
    {
        if (store.RegisterMatrixSourceNode(value.nodeId, value.outputResourceId,
                value.matrix) != Workflow::InstanceStateError::None)
            return Failure(PersistentRecordStatus::InvalidValue,
                "invalid Matrix Source record " + value.nodeId.Value());
        auto* destination = store.FindMatrixSource(value.nodeId);
        destination->mode = value.mode;
        destination->importedOneDimensional = value.importedOneDimensional;
        destination->reshape = value.reshape;
    }
    for (const auto& value : record.workflow.instances.composites)
    {
        if (value.version != kPersistentValueRecordVersion ||
            value.canvasWidth <= 0 || value.canvasHeight <= 0 ||
            value.elements.size() > Workflow::kMaximumCompositeElements ||
            store.RegisterCompositeNode(value.nodeId) !=
            Workflow::InstanceStateError::None)
            return Failure(PersistentRecordStatus::InvalidValue,
                "invalid Composite record " + value.nodeId.Value());
        auto* destination = store.FindComposite(value.nodeId);
        destination->canvasWidth = value.canvasWidth;
        destination->canvasHeight = value.canvasHeight;
        for (const auto& element : value.elements)
        {
            if (!element.connectionId.IsValid() ||
                !element.sourceVisualNodeId.IsValid() ||
                !std::isfinite(element.x) || !std::isfinite(element.y) ||
                !std::isfinite(element.width) ||
                !std::isfinite(element.height) || element.width <= 0.0 ||
                element.height <= 0.0 ||
                !std::isfinite(element.backgroundOpacity) ||
                element.backgroundOpacity < 0.0 ||
                element.backgroundOpacity > 100.0)
                return Failure(PersistentRecordStatus::InvalidValue,
                    "invalid Composite element " + value.nodeId.Value());
            destination->elements.push_back({element.connectionId,
                element.sourceVisualNodeId, element.x, element.y,
                element.width, element.height, element.zOrder,
                element.visible, element.backgroundOpacity});
        }
    }
    for (const auto& value : record.workflow.instances.transitions)
    {
        if (value.version != kPersistentValueRecordVersion ||
            store.RegisterTransitionNode(value.nodeId) !=
            Workflow::InstanceStateError::None)
            return Failure(PersistentRecordStatus::InvalidValue,
                "invalid Transition record " + value.nodeId.Value());
        Workflow::TransitionNodeState state;
        state.nodeId = value.nodeId;
        state.mode = value.mode;
        state.previewProgress = value.previewProgress;
        state.easing = value.easing;
        state.pointStart = value.pointStart;
        state.pointEnd = value.pointEnd;
        state.integralUpperStart = value.integralUpperStart;
        state.integralUpperEnd = value.integralUpperEnd;
        state.previewDurationSeconds = value.previewDurationSeconds;
        state.strategySelection = value.strategySelection;
        state.appearance = value.appearance;
        state.motion = value.motion;
        state.mathematicalAnimation = value.mathematicalAnimation;
        if (!store.SetTransitionState(value.nodeId, std::move(state)))
            return Failure(PersistentRecordStatus::InvalidValue,
                "invalid Transition semantics " + value.nodeId.Value());
    }
    for (const auto& value : record.workflow.instances.relationSampling)
    {
        if (value.version != kPersistentValueRecordVersion)
            return Failure(PersistentRecordStatus::UnsupportedVersion,
                "unsupported Relation Sampling record");
        auto state = std::make_shared<Workflow::RelationSamplingNodeState>();
        state->specification = value.specification;
        if (store.RegisterRelationSamplingNode(value.nodeId, std::move(state)) !=
            Workflow::InstanceStateError::None)
            return Failure(PersistentRecordStatus::InvalidValue,
                "invalid Relation Sampling record " + value.nodeId.Value());
    }
    for (const auto& value : record.workflow.instances.datasetTransformations)
    {
        std::string diagnostic;
        if ((value.version==2 ? (!value.research.valid()||!value.revision||!value.pipeline.steps.empty()) :
             (value.version!=kPersistentValueRecordVersion||value.research!=Workflow::ResearchBinding{})) ||
            !DataModel::ValidateTransformationPipeline(value.pipeline, diagnostic))
            return Failure(PersistentRecordStatus::InvalidValue,
                "invalid Dataset transformation record " + value.nodeId.Value());
        auto state = std::make_shared<Workflow::DatasetTransformationNodeState>();
        state->pipeline = value.pipeline;
        state->research = value.research;
        state->revision = value.revision;
        if (store.RegisterDatasetTransformationNode(value.nodeId, std::move(state)) !=
                Workflow::InstanceStateError::None)
            return Failure(PersistentRecordStatus::InvalidValue,
                "invalid Dataset transformation identity " + value.nodeId.Value());
    }
    for (const auto& value : record.workflow.instances.datasetStatistics)
    {
        if (value.version != kPersistentValueRecordVersion ||
            value.percentiles.empty() ||
            std::any_of(value.percentiles.begin(), value.percentiles.end(),
                [](double percentile)
                { return !std::isfinite(percentile) || percentile < 0.0 ||
                    percentile > 1.0; }))
            return Failure(PersistentRecordStatus::InvalidValue,
                "invalid Dataset statistics record " + value.nodeId.Value());
        auto state = std::make_shared<Workflow::DatasetStatisticsNodeState>();
        state->columnId = value.columnId;
        state->percentiles = value.percentiles;
        state->missingPolicy = value.missingPolicy;
        state->revision = value.revision;
        if (store.RegisterDatasetStatisticsNode(value.nodeId, std::move(state)) !=
                Workflow::InstanceStateError::None)
            return Failure(PersistentRecordStatus::InvalidValue,
                "invalid Dataset statistics identity " + value.nodeId.Value());
    }

    BasicSDocumentSnapshot candidate;
    candidate.singleChart = record.singleChart;
    candidate.singleChartDataset = record.singleChartDataset;
    candidate.dashboard = record.dashboard;
    for (auto dataset : record.datasets)
    {
        const auto dependencies=dataset.dependencies;
        dataset.dependencies.clear();
        const auto id=dataset.id;
        if(!candidate.datasets.Create(std::move(dataset)).Succeeded())
            return Failure(PersistentRecordStatus::InvalidValue,
                "invalid Dataset Registry record " + id.value);
        (void)candidate.datasets.SetDependencies(id,dependencies);
    }
    const auto activeResult=candidate.datasets.SetActive(record.activeDatasetId);
    if (activeResult.status!=DatasetRegistryStatus::Success &&
        activeResult.status!=DatasetRegistryStatus::NoChange)
        return Failure(PersistentRecordStatus::InvalidIdentity,
            "invalid active DatasetId");
    for(const auto& pipeline:record.transformationPipelines)
    {
        const auto restored=candidate.datasets.RestorePipeline(pipeline);
        if(!restored.Succeeded())return Failure(PersistentRecordStatus::InvalidValue,
            "invalid transformation pipeline " + pipeline.stableId + ": " +
                restored.diagnostic +
                (pipeline.secondarySourceDatasetId ?
                    " (secondary=" + pipeline.secondarySourceDatasetId->value + ")" :
                    " (secondary=none)"));
    }
    candidate.datasetBindings=record.datasetBindings;
    candidate.mindMap=record.mindMap;
    if(candidate.mindMap)
    {
        std::wstring diagnostic;
        if(!candidate.mindMap->IsValid(&diagnostic))
            return Failure(PersistentRecordStatus::InvalidValue,
                "invalid Mind Map record");
    }
    if (candidate.dashboard)
    {
        std::wstring dashboardError;
        if (!ValidateDashboardState(*candidate.dashboard, candidate.datasets,
                candidate.datasetBindings, dashboardError))
        {
            std::string detail;detail.reserve(dashboardError.size());
            for(const wchar_t character:dashboardError)
                detail.push_back(character>=0&&character<=0x7f?
                    static_cast<char>(character):'?');
            return Failure(PersistentRecordStatus::InvalidValue,
                "invalid Dashboard record: " + detail);
        }
    }
    candidate.workflow.workflowId = record.workflow.workflowId;
    candidate.workflow.nodes = record.workflow.nodes;
    candidate.workflow.connections = record.workflow.connections;
    candidate.workflow.instances = std::move(store);
    candidate.workflow.presentation = record.workflow.presentation;
    snapshot = std::move(candidate);
    return {PersistentRecordStatus::Success, {}};
}
}
