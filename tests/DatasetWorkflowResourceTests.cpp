#include "DatasetChartAdapter.h"
#include "DataImportModel.h"
#include "DelimitedTextParser.h"
#include "Application/EditorApplicationServices.h"
#include "TypedDataset.h"
#include "Workflow/DataWorkflowNode.h"
#include "Workflow/OutputWorkflowNode.h"
#include "Workflow/WorkflowDocumentSnapshot.h"
#include "Workflow/WorkflowPresentationHistory.h"

#include <cstdlib>
#include <iostream>

namespace
{
using namespace DataModel;
using namespace Workflow;

void Require(bool condition, const char* message)
{
    if (condition) return;
    std::cerr << "FAILED: " << message << '\n';
    std::exit(1);
}

TypedDataset NumericDataset(double first = 10.0, double second = 20.0)
{
    TypedDataset result;
    result.sourceId = "dataset.numeric";
    result.origin = DatasetOrigin::Raw;
    result.originalObservationCount = 2;
    result.columns = {
        {"x", "X", DatasetColumnRole::IndependentVariable,
            DatasetValueType::Numeric, std::string{"seconds"}},
        {"y", "Y", DatasetColumnRole::DependentVariable,
            DatasetValueType::Numeric, std::string{"meters"}}};
    result.rows = {
        {1, {DatasetCell::Finite(0.0), DatasetCell::Finite(first)},
            {"source.raw", {}, {}}},
        {2, {DatasetCell::Finite(1.0), DatasetCell::Finite(second)},
            {"source.raw", {}, {}}}};
    return result;
}

TypedDataset CategoricalDataset()
{
    TypedDataset result;
    result.sourceId = "dataset.category";
    result.origin = DatasetOrigin::Derived;
    result.lineage = {{"dataset.raw", "classify"}};
    result.columns = {{"class", "Class", DatasetColumnRole::Value,
        DatasetValueType::Categorical, std::nullopt,
        {{"a", "Alpha"}, {"b", "Beta"}}}};
    result.rows = {
        {11, {DatasetCell::Category("a")}, {"dataset.raw", {}, {}}},
        {12, {DatasetCell::Category("b")}, {"dataset.raw", {}, {}}}};
    return result;
}

TypedDataset AnalysisDataset()
{
    TypedDataset result;
    result.sourceId = "dataset.analysis";
    result.origin = DatasetOrigin::Raw;
    result.originalObservationCount = 4;
    result.columns = {
        {"group", "Group", DatasetColumnRole::IndependentVariable,
            DatasetValueType::Ordinal, std::nullopt,
            {{"a", "Alpha"}, {"b", "Beta"}}},
        {"value", "Value", DatasetColumnRole::Value,
            DatasetValueType::Numeric, std::string{"meters"}}};
    result.rows = {
        {1, {DatasetCell::Category("a"), DatasetCell::Finite(10.0)}},
        {2, {DatasetCell::Category("a"), DatasetCell::Finite(20.0)}},
        {3, {DatasetCell::Category("b"), DatasetCell::Finite(30.0)}},
        {4, {DatasetCell::Category("b"), DatasetCell::Finite(50.0)}}};
    return result;
}

void TestCanonicalDatasetResourceAndRuntimeTransport()
{
    WorkflowRuntime runtime;
    WorkflowInstanceStore store;
    const NodeId node{"data.dataset"};
    const ResourceId resource{"resource.dataset"};
    TypedDataset input = CategoricalDataset();
    Require(RegisterDatasetWorkflowNode(runtime, store, node, resource, input),
        "Dataset Data node registers through the existing resource store");
    const DataResourceState* state = store.FindData(resource);
    Require(state && store.FindDataForNode(node) == state &&
        state->resourceId == resource && state->RuntimeType() == ValueType::Dataset &&
        state->dataset && state->dataset->sourceId == input.sourceId &&
        state->dataset->rows.size() == input.rows.size() &&
        state->dataset->columns == input.columns,
        "stable resource identity owns one canonical TypedDataset payload");

    input.rows[0].cells[0] = DatasetCell::Category("b");
    Require(state->dataset->rows[0].cells[0].textValue == "a",
        "registration takes an isolated canonical value copy");
    const auto execution = runtime.Execute(node);
    const RuntimeValue* output = runtime.Output(node, kDataDatasetOutputPortId);
    Require(execution.IsSuccess() && output && output->Type() == ValueType::Dataset &&
        output->AsDataset() && output->AsDataset()->origin == DatasetOrigin::Derived &&
        output->AsDataset()->lineage.size() == 1 &&
        output->AsDataset()->columns[0].categories.size() == 2,
        "Data evaluator transports non-numeric Dataset metadata without flattening");
    Require(!runtime.Output(node, kDataSeriesOutputPortId),
        "Dataset resource does not manufacture a legacy numeric Series output");

    DatasetChartMapping incompatible;
    incompatible.mode = DatasetChartMappingMode::Explicit;
    incompatible.xColumnId = "class";
    incompatible.yColumnId = "class";
    Require(AdaptDatasetForChart(*output->AsDataset(), incompatible).status ==
        DatasetChartAdaptationStatus::IncompatibleColumn,
        "non-numeric chart mapping reports explicit incompatibility");
}

void TestNumericDatasetAndLegacySeriesCompatibility()
{
    WorkflowRuntime runtime;
    WorkflowInstanceStore store;
    const NodeId datasetNode{"data.numeric"}, seriesNode{"data.legacy"};
    const NodeId chartNode{"chart.numeric"};
    const ResourceId datasetResource{"resource.numeric"};
    const ResourceId seriesResource{"resource.legacy"};
    Require(RegisterDatasetWorkflowNode(runtime, store, datasetNode,
            datasetResource, NumericDataset()) &&
        RegisterDataWorkflowNode(runtime, store, seriesNode, seriesResource),
        "numeric Dataset and legacy Series nodes coexist");
    Require(RegisterChartWorkflowNode(runtime, store, chartNode,
            ResourceId{"visual.numeric"}) &&
        runtime.AddConnection({ConnectionId{"numeric.dataset.chart"},
            datasetNode, kDataDatasetOutputPortId, chartNode,
            kChartDatasetInputPortId}).IsValid(),
        "canonical Dataset output connects through the existing typed Chart input");
    Require(store.SetData(seriesResource, {{{0.0, 3.0}, {1.0, 4.0}}}) ==
        InstanceStateError::None,
        "legacy DataSeries mutation remains supported");
    Require(runtime.Execute().IsSuccess(), "mixed Data resources evaluate");
    const auto* dataset = runtime.Output(datasetNode, kDataDatasetOutputPortId);
    const auto* series = runtime.Output(seriesNode, kDataSeriesOutputPortId);
    Require(dataset && dataset->AsDataset() && series && series->AsSeries() &&
        series->AsSeries()->points[1].y == 4.0,
        "runtime preserves the existing Series contract beside Dataset");
    const auto adapted = AdaptDatasetForChart(*dataset->AsDataset(), {});
    Require(adapted.IsReady() && adapted.data->finitePointCount == 2 &&
        adapted.data->segments[0].data.points[1].y == 20.0,
        "numeric Dataset reuses DatasetChartAdapter without changing mapping");
    Require(runtime.Output(chartNode, kVisualOutputPortId) != nullptr,
        "Chart evaluator consumes the Dataset through DatasetChartAdapter");
    Require(store.SetData(datasetResource, {{{0.0, 1.0}}}) ==
            InstanceStateError::UnsupportedResourceType &&
        store.SetDataset(seriesResource, NumericDataset()) ==
            InstanceStateError::UnsupportedResourceType,
        "resource mutation cannot silently switch canonical payload type");
}

void TestValidationMissingResourceAndStableRestore()
{
    WorkflowRuntime runtime;
    WorkflowInstanceStore store;
    const NodeId node{"data.restore"};
    const ResourceId resource{"resource.restore"};
    Require(RegisterDatasetWorkflowNode(runtime, store, node, resource,
            NumericDataset(5.0, 6.0)), "restore fixture registers");
    Require(runtime.Execute(node).IsSuccess(), "initial Dataset evaluates");
    WorkflowInstanceStore before = store;
    WorkflowInstanceStore* stableAddress = &store;

    Require(store.SetDataset(resource, NumericDataset(50.0, 60.0)) ==
            InstanceStateError::None && runtime.MarkResourceDirty(resource) == 1 &&
        runtime.Execute(node).IsSuccess() &&
        runtime.Output(node, kDataDatasetOutputPortId)->AsDataset()
            ->rows[0].cells[1].value == 50.0,
        "resource revision is re-evaluated through the canonical store");
    Require(store.RestorePersistentStateFrom(before) && &store == stableAddress &&
        runtime.MarkResourceDirty(resource) == 1 && runtime.Execute(node).IsSuccess() &&
        runtime.Output(node, kDataDatasetOutputPortId)->AsDataset()
            ->rows[0].cells[1].value == 5.0,
        "in-place restore preserves evaluator store address and restored Dataset state");

    TypedDataset invalid = NumericDataset();
    invalid.rows[1].stableId = invalid.rows[0].stableId;
    Require(store.SetDataset(resource, invalid) == InstanceStateError::InvalidData &&
        store.FindData(resource)->dataset->rows[0].cells[1].value == 5.0,
        "invalid Dataset mutation is transactional");
    Require(store.SetDataset(ResourceId{"missing"}, NumericDataset()) ==
        InstanceStateError::ResourceMissing,
        "missing Dataset resource reports an explicit error");
    Require(store.RemoveNode(node) && runtime.MarkResourceDirty(resource) == 1 &&
        !runtime.Execute(node).IsSuccess() &&
        !runtime.Output(node, kDataDatasetOutputPortId),
        "removed canonical resource fails closed without stale evaluator data");
}

void TestWorkflowSnapshotRestoresDatasetNodeContract()
{
    WorkflowCanvasModel model(WorkflowId{"workflow.dataset.restore"});
    const auto node = model.CreateDatasetNode(
        NumericDataset(7.0, 8.0), {40.0, 60.0});
    Require(node && model.Runtime().Execute(*node).IsSuccess(),
        "Dataset-backed Canvas Data node evaluates before snapshot");
    const auto snapshot = CaptureWorkflowDocumentSnapshot(model);
    const DataResourceState* live = model.InstanceStore().FindDataForNode(*node);
    Require(live && live->dataset, "snapshot fixture resolves canonical Dataset");
    const ResourceId resource = live->resourceId;
    Require(model.InstanceStore().SetDataset(resource,
            NumericDataset(70.0, 80.0)) == InstanceStateError::None,
        "live Dataset changes after snapshot");

    WorkflowInstanceStore* stableStore = &model.InstanceStore();
    Require(RestoreWorkflowDocumentSnapshot(model, snapshot).IsSuccess() &&
        &model.InstanceStore() == stableStore &&
        model.Runtime().MarkResourceDirty(resource) == 1 &&
        model.Runtime().Execute(*node).IsSuccess(),
        "transactional Workflow restore retains live store identity");
    const WorkflowNode* restoredNode = model.Runtime().Graph().FindNode(*node);
    const RuntimeValue* restored = model.Runtime().Output(
        *node, kDataDatasetOutputPortId);
    Require(restoredNode && restoredNode->Data() &&
        restoredNode->Data()->type == ValueType::Dataset &&
        restoredNode->FindPort(kDataDatasetOutputPortId) && restored &&
        restored->AsDataset() &&
        restored->AsDataset()->rows[0].cells[1].value == 7.0,
        "snapshot rebuild restores Dataset port/type and canonical payload");
}

void TestDatasetHistoryAndResourceLifetime()
{
    WorkflowCanvasModel model(WorkflowId{"workflow.dataset.history"});
    const auto node = model.CreateDatasetNode(
        NumericDataset(3.0, 4.0), {20.0, 30.0});
    Require(node.has_value(), "history fixture creates Dataset node");
    const auto* initial = model.InstanceStore().FindDataForNode(*node);
    Require(initial && initial->dataset, "history fixture resolves resource");
    const ResourceId resource = initial->resourceId;
    WorkflowPresentationHistory history(model);
    WorkflowInstanceStore* stableStore = &model.InstanceStore();

    Require(history.Execute("Replace Dataset", [&]
        {
            return model.InstanceStore().SetDataset(resource,
                NumericDataset(30.0, 40.0)) == InstanceStateError::None;
        }), "Dataset payload replacement is captured by existing history");
    Require(history.Undo() && &model.InstanceStore() == stableStore,
        "Dataset Undo preserves live store identity");
    Require(model.Runtime().MarkResourceDirty(resource) == 1 &&
        model.Runtime().Execute(*node).IsSuccess() &&
        model.Runtime().Output(*node, kDataDatasetOutputPortId)->AsDataset()
            ->rows[0].cells[1].value == 3.0,
        "runtime evaluates the restored Dataset after Undo");
    Require(history.Redo() && &model.InstanceStore() == stableStore &&
        model.Runtime().MarkResourceDirty(resource) == 1 &&
        model.Runtime().Execute(*node).IsSuccess() &&
        model.Runtime().Output(*node, kDataDatasetOutputPortId)->AsDataset()
            ->rows[0].cells[1].value == 30.0,
        "runtime evaluates the restored Dataset after Redo");

    Require(history.Execute("Delete Dataset node",
        [&] { return model.DeleteNode(*node); }) &&
        !model.InstanceStore().FindData(resource),
        "Dataset resource deletion participates in structural history");
    Require(history.Undo() && &model.InstanceStore() == stableStore &&
        model.InstanceStore().FindData(resource) &&
        model.Runtime().Execute(*node).IsSuccess(),
        "Undo reconstructs the Dataset node/resource with stable authorities");
}

void TestDatasetConnectionHistoryBranching()
{
    WorkflowCanvasModel model(WorkflowId{"workflow.dataset.connections"});
    const auto data = model.CreateDatasetNode(NumericDataset(), {20.0, 20.0});
    const auto chart = model.CreateNode(
        WorkflowNodeFactoryKind::Chart, {250.0, 20.0});
    Require(data && chart, "Dataset connection fixture creates nodes");
    WorkflowPresentationHistory history(model);
    const auto connect = [&]
    {
        return model.BeginConnectionDrag(*data, kDataDatasetOutputPortId) &&
            model.CompleteConnectionDrag(*chart,
                kChartDatasetInputPortId).IsValid();
    };
    Require(history.Execute("Connect Dataset", connect) &&
        model.Runtime().Graph().Connections().size() == 1,
        "Dataset typed-port connection is captured");
    Require(history.Undo() && model.Runtime().Graph().Connections().empty(),
        "Dataset connection Undo preserves the resource");
    Require(history.Execute("Reconnect Dataset", connect) &&
        !history.CanRedo() &&
        model.Runtime().Graph().Connections().size() == 1,
        "reconnection invalidates the old Redo branch");
    Require(history.Undo() && history.Redo() &&
        model.Runtime().Graph().Connections().size() == 1 &&
        model.InstanceStore().FindDataForNode(*data)->dataset.has_value(),
        "reconnected Dataset edge and payload survive Undo/Redo");
}

void TestExtendedMappingHistoryRoundTrip()
{
    WorkflowCanvasModel model(WorkflowId{"workflow.dataset.mapping-history"});
    const auto chart = model.CreateNode(
        WorkflowNodeFactoryKind::Chart, {250.0, 20.0});
    Require(chart.has_value(), "mapping history fixture creates chart");
    DatasetChartMapping mapping;
    mapping.mode = DatasetChartMappingMode::Explicit;
    mapping.xColumnId = "x";
    mapping.yColumnId = "y";
    mapping.additionalValueColumnIds = {"z"};
    mapping.categoryColumnId = "category";
    mapping.seriesColumnId = "series";
    mapping.labelColumnId = "label";
    mapping.legendMode = DatasetSemanticPresentationMode::Custom;
    mapping.seriesLabelOverrides = {{"y", "Observed"}, {"z", "Forecast"}};
    WorkflowPresentationHistory history(model);
    Require(history.Execute("Apply Dataset mapping", [&]
        {
            return model.InstanceStore().SetDatasetChartMapping(
                *chart, mapping) == InstanceStateError::None;
        }), "extended mapping uses existing history authority");
    Require(model.InstanceStore().FindVisual(*chart)->datasetChartMapping == mapping,
        "applied mapping becomes the consumer-owned canonical value");
    Require(history.Undo() &&
        model.InstanceStore().FindVisual(*chart)->datasetChartMapping != mapping,
        "mapping Undo restores the previous snapshot");
    Require(history.Redo() &&
        model.InstanceStore().FindVisual(*chart)->datasetChartMapping == mapping,
        "mapping Redo restores all stable role selections");
}

void TestResolvedPresentationCrossesSharedProjectionBoundary()
{
    WorkflowCanvasModel model(WorkflowId{"workflow.dataset.presentation"});
    auto dataset = NumericDataset();
    dataset.columns.push_back({"z", "Forecast",
        DatasetColumnRole::Value, DatasetValueType::Numeric,
        std::string{"meters"}});
    dataset.rows[0].cells.push_back(DatasetCell::Finite(12.0));
    dataset.rows[1].cells.push_back(DatasetCell::Finite(22.0));
    const auto data = model.CreateDatasetNode(dataset, {20.0, 20.0});
    const auto chart = model.CreateNode(WorkflowNodeFactoryKind::Chart,
        {240.0, 20.0});
    Require(data && chart &&
        model.BeginConnectionDrag(*data, kDataDatasetOutputPortId) &&
        model.CompleteConnectionDrag(*chart, kChartDatasetInputPortId).IsValid(),
        "Dataset connects to Chart for shared projection");
    DatasetChartMapping mapping;
    mapping.mode = DatasetChartMappingMode::Explicit;
    mapping.xColumnId = "x";
    mapping.yColumnId = "y";
    mapping.additionalValueColumnIds = {"z"};
    EditorState snapshot;
    snapshot.data.clear();
    model.InstanceStore().FindVisual(*chart)->editorSnapshot = snapshot;
    Require(model.InstanceStore().SetDatasetChartMapping(*chart, mapping) ==
            InstanceStateError::None && model.Runtime().Execute().IsSuccess(),
        "multi-value mapping commits through existing consumer authority");
    Application::WorkflowProjectionController resolver;
    const auto resolved = resolver.Resolve(model.Runtime(),
        model.InstanceStore(), *chart,
        *TemporalEvaluationContext::FromUnit(1.0));
    const auto* output = std::get_if<Application::ResolvedChartOutput>(
        &resolved.payload);
    Require(output != nullptr, "shared projection resolves Chart output");
    Require(output->datasetPresentation.has_value(),
        "shared projection carries transient Dataset presentation");
    Require(output->datasetPresentation->series.size() == 2,
        "shared projection preserves two series");
    Require(output->state.data.empty(),
        "shared projection does not flatten Dataset into EditorState");
}

void TestDatasetOperationsUseWorkflowHistoryAuthority()
{
    WorkflowCanvasModel model(WorkflowId{"workflow.dataset.operations"});
    const auto node = model.CreateDatasetNode(NumericDataset(), {20.0, 20.0});
    Require(node.has_value(), "operation fixture creates Dataset node");
    const auto* before = model.InstanceStore().FindDataForNode(*node);
    Require(before && before->dataset, "operation fixture resolves Dataset");
    const auto resourceId = before->resourceId;
    DatasetOperationSpecification spec{"derive.center",
        DerivedColumnOperationKind::MeanCenter, {"y"}, 0.0,
        MissingValuePolicy::Exclude, "y.centered", "Centered Y"};
    const auto derived = DeriveDatasetColumn(*before->dataset, spec);
    Require(derived.IsReady(), "shared core derives the Workflow Dataset");
    DatasetFilterSpecification filter{"y",
        DatasetFilterComparison::GreaterOrEqual, DatasetCell::Finite(15.0)};
    DatasetGroupingSpecification grouping{"x", "y",
        DatasetAggregationKind::Mean, false};
    WorkflowPresentationHistory history(model);
    Require(history.Execute("Apply Dataset operation", [&]
        {
            return model.InstanceStore().SetDatasetAnalysis(resourceId,
                derived.dataset, filter, grouping, {spec}) ==
                InstanceStateError::None;
        }), "Dataset operation participates in canonical Workflow history");
    const auto* applied = model.InstanceStore().FindData(resourceId);
    Require(applied && applied->filter == filter &&
        applied->grouping == grouping && applied->operations.size() == 1 &&
        applied->dataset->columns.back().id == "y.centered",
        "derived Dataset and provenance commit atomically");
    Require(history.Undo(), "Dataset operation Undo succeeds");
    const auto* undone = model.InstanceStore().FindData(resourceId);
    Require(undone && undone->operations.empty() &&
        undone->dataset->columns.size() == 2,
        "Undo restores source Dataset without stale provenance");
    Require(history.Redo(), "Dataset operation Redo succeeds");
    const auto* redone = model.InstanceStore().FindData(resourceId);
    Require(redone && redone->operations ==
        std::vector<DatasetOperationSpecification>{spec} &&
        model.Runtime().Execute(*node).IsSuccess(),
        "Redo restores derived values and runtime evaluation");
    Require(model.InstanceStore().SetDataset(resourceId, NumericDataset()) ==
            InstanceStateError::None &&
        model.InstanceStore().FindData(resourceId)->operations.empty() &&
        !model.InstanceStore().FindData(resourceId)->filter &&
        !model.InstanceStore().FindData(resourceId)->grouping,
        "source Dataset replacement invalidates stale analysis provenance");
}

void TestAnalyzedDatasetCrossesWorkflowProjectionBoundary()
{
    WorkflowCanvasModel model(WorkflowId{"workflow.dataset.analysis-output"});
    const auto source = AnalysisDataset();
    const auto data = model.CreateDatasetNode(source, {20.0, 20.0});
    const auto chart = model.CreateNode(WorkflowNodeFactoryKind::Chart,
        {240.0, 20.0});
    Require(data && chart &&
        model.BeginConnectionDrag(*data, kDataDatasetOutputPortId) &&
        model.CompleteConnectionDrag(*chart,
            kChartDatasetInputPortId).IsValid(),
        "analyzed Dataset connects through the canonical typed port");
    const auto* resource = model.InstanceStore().FindDataForNode(*data);
    Require(resource && resource->dataset,
        "analysis projection fixture resolves its canonical resource");
    const DatasetGroupingSpecification grouping{"group", "value",
        DatasetAggregationKind::Mean, false};
    Require(model.InstanceStore().SetDatasetAnalysis(resource->resourceId,
            source, std::nullopt, grouping, {}) == InstanceStateError::None,
        "grouping specification commits to the Dataset resource");

    DatasetChartMapping mapping;
    mapping.mode = DatasetChartMappingMode::Explicit;
    mapping.source = DatasetChartSource::GroupedAggregated;
    mapping.categoryColumnId = "group";
    mapping.yColumnId = "analysis.aggregate.2.value";
    Require(model.InstanceStore().SetDatasetChartMapping(*chart, mapping) ==
            InstanceStateError::None && model.Runtime().Execute().IsSuccess(),
        "Chart mapping explicitly selects the grouped transient result");

    Application::WorkflowProjectionController resolver;
    const auto resolved = resolver.Resolve(model.Runtime(),
        model.InstanceStore(), *chart,
        *TemporalEvaluationContext::FromUnit(0.5));
    const auto* output = std::get_if<Application::ResolvedChartOutput>(
        &resolved.payload);
    Require(output && output->datasetPresentation &&
        output->datasetPresentation->series.size() == 1 &&
        output->datasetPresentation->series.front().alignedValues.size() == 2,
        "Workflow Preview consumes the shared analyzed presentation");
    const auto& values = output->datasetPresentation->series.front().alignedValues;
    Require(values[0].status == ResolvedChartValueStatus::Finite &&
        values[1].status == ResolvedChartValueStatus::Finite &&
        values[0].value == 15.0 && values[1].value == 40.0,
        "grouped means reach Workflow Preview without flattening canonical data");

    Require(model.InstanceStore().SetDataset(resource->resourceId, source) ==
            InstanceStateError::None,
        "replacing the source invalidates resource-owned analysis state");
    const auto unavailable = resolver.Resolve(model.Runtime(),
        model.InstanceStore(), *chart,
        *TemporalEvaluationContext::FromUnit(0.5));
    Require(!unavailable.IsResolved(),
        "a stale grouped mapping fails closed after source replacement");
}

void TestImportedDatasetNewReplaceAndHistory()
{
    const auto parsed = DataImport::ParseDelimitedText(
        "ID,Group,Before,After\nP01,Treatment,150,140\n"
        "P02,Treatment,145,138\nP03,Control,160,148");
    DataImport::TypedImportOptions options;
    options.headerMode = DataImport::HeaderMode::FirstRowHeader;
    const auto imported = DataImport::BuildTypedDataset(parsed.table, options);
    Require(imported.Succeeded(), "mixed import fixture builds before Workflow mutation");

    WorkflowCanvasModel model(WorkflowId{"workflow.import.transaction"});
    WorkflowPresentationHistory history(model);
    std::optional<NodeId> node;
    Require(history.Execute("Create imported Data node", [&]
        {
            node = model.CreateDatasetNode(imported.dataset, {20.0, 20.0});
            return node.has_value();
        }) && node, "explicit New Data node import participates in Workflow history");
    const auto* resource = model.InstanceStore().FindDataForNode(*node);
    Require(resource && resource->dataset && resource->dataset->rows.size() == 3,
        "new Data node owns the complete canonical Dataset");
    const ResourceId resourceId = resource->resourceId;

    auto replacement = imported.dataset;
    replacement.rows[0].cells[2] = DatasetCell::Integer(151);
    Require(DataImport::CheckDatasetReplacementCompatibility(
            *resource->dataset, replacement) ==
            DataImport::DatasetReplacementCompatibility::Compatible &&
        history.Execute("Replace imported Dataset", [&]
        {
            return model.InstanceStore().SetDataset(resourceId, replacement) ==
                InstanceStateError::None;
        }), "compatible Replace preserves node/resource identity and history");
    Require(model.InstanceStore().FindDataForNode(*node)->resourceId == resourceId &&
        model.InstanceStore().FindData(resourceId)->dataset->rows[0].cells[2].IntegerValue() ==
            151, "replacement updates the selected resource rather than creating a node");
    Require(history.Undo() &&
        model.InstanceStore().FindData(resourceId)->dataset->rows[0].cells[2].IntegerValue() ==
            150 && history.Redo(),
        "Dataset replacement round-trips through canonical Undo/Redo");

    auto incompatible = replacement;
    incompatible.columns[0].id = "different.identity";
    const auto before = *model.InstanceStore().FindData(resourceId)->dataset;
    Require(DataImport::CheckDatasetReplacementCompatibility(before, incompatible) ==
            DataImport::DatasetReplacementCompatibility::ColumnIdentityChanged &&
        *model.InstanceStore().FindData(resourceId)->dataset == before,
        "invalid replacement is rejected before mutation and preserves original data");
}

void TestRegisteredDatasetCrossesProjectionBoundary()
{
    Application::DatasetRegistry registry;
    const Application::DatasetId datasetId{"dataset.registered"};
    Require(registry.Create({datasetId,L"Registered",1,NumericDataset(),{}}).
        Succeeded(),"registry fixture creates canonical Dataset");
    WorkflowCanvasModel model(WorkflowId{"workflow.registered"});
    model.InstanceStore().SetDatasetResolver(
        [&registry](const DataModel::DatasetId& id)
            ->const DataModel::TypedDataset*
        {const auto* record=registry.Resolve(id);return record?&record->dataset:nullptr;});
    const auto data=model.CreateDatasetNode(NumericDataset(),{10,10});
    const auto chart=model.CreateNode(WorkflowNodeFactoryKind::Chart,{250,10});
    Require(data&&chart,"registered projection fixture creates nodes");
    const auto* resource=model.InstanceStore().FindDataForNode(*data);
    Require(resource&&model.InstanceStore().BindRegisteredDataset(
        resource->resourceId,datasetId)==InstanceStateError::None,
        "Workflow resource stores stable DatasetId instead of a payload copy");
    Require(model.BeginConnectionDrag(*data,kDataDatasetOutputPortId)&&
        model.CompleteConnectionDrag(*chart,kChartDatasetInputPortId).IsValid(),
        "registered Dataset connects to Chart");
    Application::WorkflowProjectionController resolver;
    const auto output=resolver.Resolve(model.Runtime(),model.InstanceStore(),
        *chart,*TemporalEvaluationContext::FromUnit(.5));
    const auto* projected=std::get_if<Application::ResolvedChartOutput>(
        &output.payload);
    Require(output.IsResolved()&&projected&&projected->datasetPresentation,
        "shared Preview/Formal projection resolves canonical registry payload");
}
}

int main()
{
    TestCanonicalDatasetResourceAndRuntimeTransport();
    TestNumericDatasetAndLegacySeriesCompatibility();
    TestValidationMissingResourceAndStableRestore();
    TestWorkflowSnapshotRestoresDatasetNodeContract();
    TestDatasetHistoryAndResourceLifetime();
    TestDatasetConnectionHistoryBranching();
    TestExtendedMappingHistoryRoundTrip();
    TestResolvedPresentationCrossesSharedProjectionBoundary();
    TestDatasetOperationsUseWorkflowHistoryAuthority();
    TestAnalyzedDatasetCrossesWorkflowProjectionBoundary();
    TestImportedDatasetNewReplaceAndHistory();
    TestRegisteredDatasetCrossesProjectionBoundary();
    std::cout << "DatasetWorkflowResourceTests passed\n";
}
