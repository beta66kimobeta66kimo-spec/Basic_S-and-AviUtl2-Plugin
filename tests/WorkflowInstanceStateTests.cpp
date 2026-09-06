#include "Workflow/WorkflowInstanceState.h"
#include "Workflow/WorkflowEditorBinding.h"
#include "Workflow/WorkflowImportAdapter.h"
#include "Workflow/OutputWorkflowNode.h"

#include <cstdlib>
#include <iostream>
#include <vector>

namespace
{
using namespace Workflow;

void Require(bool condition, const char* message)
{
    if (condition) return;
    std::cerr << "FAILED: " << message << '\n';
    std::exit(1);
}

DataModel::DataSeries Series(double first, double second)
{
    return {{{0.0, first}, {1.0, second}}};
}

WorkflowEditorContext Active(NodeId nodeId, ResourceId resourceId,
    EditorTarget target)
{
    return {WorkflowId{"workflow.instances"}, std::move(nodeId), NodeKind::Data,
        std::move(resourceId), target, EditorContextStatus::Active};
}

void TestDataIsolationAndSnapshots()
{
    WorkflowInstanceStore store;
    const NodeId nodeA{"data.rainfall"}, nodeB{"data.temperature"};
    const ResourceId rainfall{"rainfall"}, temperature{"temperature"};
    Require(store.RegisterDataNode(nodeA, rainfall, Series(10, 20)) ==
        InstanceStateError::None, "register rainfall data instance");
    Require(store.RegisterDataNode(nodeB, temperature, Series(30, 40)) ==
        InstanceStateError::None, "register temperature data instance");
    Require(store.DataCount() == 2 &&
        store.FindDataForNode(nodeA)->resourceId !=
            store.FindDataForNode(nodeB)->resourceId,
        "data nodes own distinct stable resources");

    const auto snapshot = store.SnapshotData(rainfall);
    Require(snapshot && snapshot->AsSeries() &&
        snapshot->AsSeries()->points[0].y == 10,
        "editable data produces immutable runtime snapshot");
    Require(store.SetData(rainfall, Series(99, 100)) == InstanceStateError::None,
        "mutate rainfall through store");
    Require(store.FindData(rainfall)->series.points[0].y == 99 &&
        store.FindData(temperature)->series.points[0].y == 30,
        "data mutation is resource isolated");
    Require(snapshot->AsSeries()->points[0].y == 10,
        "old runtime snapshot is unchanged by later edits");
    Require(HasDirty(store.FindData(rainfall)->dirty, InstanceDirty::Execution),
        "data edit records future execution invalidation intent");

    const auto contextA = Active(nodeA, rainfall, EditorTarget::Data);
    const auto contextB = Active(nodeB, temperature, EditorTarget::Data);
    Require(store.ResolveActiveData(contextA)->resourceId == rainfall &&
        store.ResolveActiveData(contextB)->resourceId == temperature,
        "active ResourceId deterministically selects data instance");
    Require(!store.FindData(ResourceId{"missing"}) &&
        !store.ResolveActiveData(Active(nodeA, ResourceId{"missing"},
            EditorTarget::Data)), "missing resources fail safely");
}

void TestVisualIsolationAndBinding()
{
    WorkflowInstanceStore store;
    const NodeId dataA{"data.rainfall"}, dataB{"data.temperature"};
    const NodeId chartA{"chart.rainfall.line"}, chartB{"chart.rainfall.pie"};
    const ResourceId rainfall{"rainfall"}, temperature{"temperature"};
    Require(store.RegisterDataNode(dataA, rainfall, Series(1, 2)) ==
        InstanceStateError::None, "register bound rainfall");
    Require(store.RegisterDataNode(dataB, temperature, Series(3, 4)) ==
        InstanceStateError::None, "register unrelated temperature");
    Require(store.RegisterVisualNode(chartA) == InstanceStateError::None &&
        store.RegisterVisualNode(chartB) == InstanceStateError::None,
        "register two visual instances");
    Require(store.BindVisualData(chartA, rainfall) == InstanceStateError::None &&
        store.BindVisualData(chartB, rainfall) == InstanceStateError::None,
        "explicit sharing binds two charts to one resource identity");

    auto chartAState = store.FindVisual(chartA)->chart;
    chartAState.chartType = ChartType::Line;
    Require(store.SetChartState(chartA, chartAState) == InstanceStateError::None,
        "set chart A type");
    auto chartBState = store.FindVisual(chartB)->chart;
    chartBState.chartType = ChartType::Polar;
    Require(store.SetChartState(chartB, chartBState) == InstanceStateError::None,
        "set chart B type");
    auto styleA = store.FindVisual(chartA)->style;
    styleA.primaryColor = 0x0000FF00;
    Require(store.SetStyleState(chartA, styleA) == InstanceStateError::None,
        "set chart A style");
    auto animationA = store.FindVisual(chartA)->animation;
    animationA.enabled = true;
    animationA.mode = 3;
    Require(store.SetAnimationState(chartA, animationA) == InstanceStateError::None,
        "set chart A animation");

    Require(store.FindVisual(chartA)->chart.chartType == ChartType::Line &&
        store.FindVisual(chartB)->chart.chartType == ChartType::Polar,
        "chart types remain instance-local");
    Require(store.FindVisual(chartB)->style.primaryColor == 0x003769B9 &&
        !store.FindVisual(chartB)->animation.enabled,
        "style and animation remain instance-local");
    Require(store.FindData(rainfall)->series.points[0].y == 1,
        "visual editing never mutates source data");
    Require(store.BindVisualData(chartB, temperature) == InstanceStateError::None &&
        store.FindVisual(chartA)->dataBinding->resourceId == rainfall &&
        store.FindVisual(chartB)->dataBinding->resourceId == temperature,
        "rebinding changes only the selected visual");
    Require(store.BindVisualData(chartA, ResourceId{"missing"}) ==
        InstanceStateError::ResourceMissing,
        "invalid binding is explicitly rejected");

    WorkflowEditorContext visualContext{WorkflowId{"workflow.instances"}, chartA,
        NodeKind::Chart, std::nullopt, EditorTarget::Style,
        EditorContextStatus::Active};
    Require(store.ResolveActiveVisual(visualContext)->nodeId == chartA,
        "same editor target resolves by stable NodeId");
    visualContext.activeNodeId = chartB;
    Require(store.ResolveActiveVisual(visualContext)->nodeId == chartB,
        "active chart switch resolves a different instance");
}

void TestDefaultsRemovalAndValueCopies()
{
    WorkflowInstanceStore store;
    const NodeId dataA{"data.a"}, dataB{"data.b"}, chartA{"chart.a"}, chartB{"chart.b"};
    const ResourceId resourceA{"resource.a"}, resourceB{"resource.b"};
    Require(store.RegisterDataNode(dataA, resourceA) == InstanceStateError::None &&
        store.RegisterDataNode(dataB, resourceB) == InstanceStateError::None &&
        store.RegisterVisualNode(chartA) == InstanceStateError::None &&
        store.RegisterVisualNode(chartB) == InstanceStateError::None,
        "default instances register");
    Require(store.FindVisual(chartA)->chart.chartType == ChartType::Bar &&
        store.FindVisual(chartA)->chart.width == 600 &&
        store.FindVisual(chartA)->chart.height == 400 &&
        !store.FindVisual(chartA)->animation.enabled,
        "visual defaults match existing Basic_S defaults");
    auto style = store.FindVisual(chartA)->style;
    style.primaryColor = 1;
    Require(store.SetStyleState(chartA, style) == InstanceStateError::None &&
        store.FindVisual(chartB)->style.primaryColor == 0x003769B9,
        "default visual states are independent value copies");
    const auto visualSnapshot = store.SnapshotVisual(chartA);
    style.primaryColor = 2;
    Require(store.SetStyleState(chartA, style) == InstanceStateError::None &&
        visualSnapshot->style.primaryColor == 1,
        "visual snapshot is isolated from editable store mutation");

    Require(store.BindVisualData(chartA, resourceA) == InstanceStateError::None &&
        store.BindVisualData(chartB, resourceA) == InstanceStateError::None,
        "build shared-resource removal fixture");
    Require(store.RemoveNode(chartA) && !store.FindVisual(chartA) &&
        store.FindVisual(chartB), "visual removal cleans only its state");
    Require(store.RemoveNode(dataA) && !store.FindData(resourceA),
        "data-node removal cleans its owned resource");
    Require(store.FindVisual(chartB)->dataBinding &&
        !store.FindData(store.FindVisual(chartB)->dataBinding->resourceId),
        "consumer remains explicitly unresolved instead of retargeting");
    Require(store.FindData(resourceB) && store.DataCount() == 1 &&
        store.VisualCount() == 1, "unrelated instances survive removal");
}

void TestBindingControllerAndCompleteSnapshots()
{
    struct CompleteEditorSnapshot
    {
        int chartType = 0;
        std::vector<int> mutableValues;
        std::string imagePath;
        std::uint32_t styleColor = 0;
        int animationMode = 0;
        bool meanLineEnabled = false;
    };

    WorkflowInstanceStore store;
    const NodeId dataA{"data.a"}, dataB{"data.b"};
    const NodeId chartA{"chart.a"}, chartB{"chart.b"};
    const ResourceId resourceA{"resource.a"}, resourceB{"resource.b"};
    Require(store.RegisterDataNode(dataA, resourceA, Series(1, 2)) ==
        InstanceStateError::None &&
        store.RegisterDataNode(dataB, resourceB, Series(3, 4)) ==
        InstanceStateError::None &&
        store.RegisterVisualNode(chartA) == InstanceStateError::None &&
        store.RegisterVisualNode(chartB) == InstanceStateError::None,
        "binding fixtures register");
    Require(store.BindVisualData(chartA, resourceA) == InstanceStateError::None &&
        store.BindVisualData(chartB, resourceB) == InstanceStateError::None,
        "preview fixtures bind distinct resources");

    WorkflowRuntime runtime;
    auto addProducer = [&runtime](const NodeId& id, const char* name)
    {
        WorkflowNode node(id, "chart", "Chart", name);
        return node.AddPort({kVisualOutputPortId, id, PortDirection::Output,
                   ValueType::VisualOutput, false,
                   ConnectionCardinality::Multiple}) &&
            runtime.AddNode(std::move(node)) == NodeAddError::None;
    };
    const NodeId output{"output.main"};
    Require(addProducer(chartA, "Chart A") && addProducer(chartB, "Chart B") &&
        RegisterOutputWorkflowNode(runtime, output),
        "formal authority graph fixtures register");
    auto connectOutput = [&runtime, &output](const NodeId& producer,
        const char* connectionId)
    {
        return runtime.AddConnection({ConnectionId{connectionId}, producer,
            kVisualOutputPortId, output, kOutputVisualInputPortId}).IsValid();
    };
    Require(connectOutput(chartA, "formal.a"), "Chart A drives Output");

    CompleteEditorSnapshot snapshot{1, {1, 2, 3}, "image-a.png",
        0x00112233, 4, true};
    Require(store.SetVisualEditorSnapshot(chartA, snapshot) ==
        InstanceStateError::None, "store complete visual editor snapshot");
    snapshot.mutableValues[0] = 99;
    const auto* saved = std::any_cast<CompleteEditorSnapshot>(
        &store.FindVisual(chartA)->editorSnapshot);
    Require(saved && saved->mutableValues[0] == 1 &&
        saved->imagePath == "image-a.png" &&
        saved->styleColor == 0x00112233 && saved->animationMode == 4 &&
        saved->meanLineEnabled,
        "complete projection preserves chart/style/animation/statistics/background state");

    WorkflowEditorBinding binding;
    Require(binding.Source() == EditorStateSource::LegacyHost,
        "no workflow context selects legacy Host source");
    auto dataContext = Active(dataA, resourceA, EditorTarget::Data);
    binding.Activate(dataContext, store, &runtime);
    Require(binding.Source() == EditorStateSource::WorkflowData &&
        binding.ActiveData()->resourceId == resourceA,
        "active Data context resolves resource state");
    dataContext.activeNodeId = dataB;
    dataContext.activeResourceId = resourceB;
    binding.Activate(dataContext, store, &runtime);
    Require(binding.ActiveData()->resourceId == resourceB,
        "same Data editor target switches deterministically by ResourceId");

    WorkflowEditorContext visualContext{WorkflowId{"workflow.instances"}, chartA,
        NodeKind::Chart, std::nullopt, EditorTarget::Chart,
        EditorContextStatus::Active};
    binding.Activate(visualContext, store, &runtime);
    Require(binding.Source() == EditorStateSource::WorkflowVisual &&
        binding.ActiveVisual()->nodeId == chartA &&
        binding.PreviewData()->resourceId == resourceA,
        "active Visual and preview resolve the same instance binding");
    Require(binding.BindFormalVisual(chartA) &&
        binding.FormalVisual()->nodeId == chartA &&
        binding.FormalData()->resourceId == resourceA,
        "formal projection explicitly binds visual A and resolves resource A");
    binding.Activate(Active(dataA, resourceA, EditorTarget::Data), store, &runtime);
    Require(binding.Source() == EditorStateSource::WorkflowData &&
        binding.FormalVisual()->nodeId == chartA,
        "navigating Data changes editor source without changing Formal Visual");
    binding.Activate(visualContext, store, &runtime);
    visualContext.activeNodeId = chartB;
    visualContext.editorTarget = EditorTarget::Animation;
    binding.Activate(visualContext, store, &runtime);
    Require(binding.ActiveVisual()->nodeId == chartB &&
        binding.PreviewData()->resourceId == resourceB,
        "page target changes tool while NodeId remains state authority");
    Require(runtime.RemoveConnection(ConnectionId{"formal.a"}) &&
        connectOutput(chartB, "formal.b") && binding.BindFormalVisual(chartB) &&
        binding.FormalVisual()->nodeId == chartB &&
        binding.FormalData()->resourceId == resourceB,
        "formal A to B switch uses one complete instance source");
    Require(runtime.RemoveConnection(ConnectionId{"formal.b"}) &&
        connectOutput(chartA, "formal.a2") && binding.BindFormalVisual(chartA) &&
        binding.FormalVisual()->nodeId == chartA &&
        binding.FormalData()->resourceId == resourceA,
        "formal A to B to A restores A without mixed state");

    Require(runtime.RemoveConnection(ConnectionId{"formal.a2"}) &&
        connectOutput(chartB, "formal.b2") && binding.BindFormalVisual(chartB),
        "restore formal B removal fixture");
    Require(store.RemoveNode(dataB), "remove bound preview resource");
    Require(binding.Source() == EditorStateSource::WorkflowVisual &&
        !binding.PreviewData() && !binding.FormalData(),
        "unresolved preview/formal binding never falls back to legacy data");
    Require(store.RemoveNode(chartB) && !binding.ReconcileFormalVisual() &&
        !binding.FormalVisualId(),
        "deleting formal-bound visual clears binding without choosing another chart");
    binding.Clear();
    Require(binding.Source() == EditorStateSource::LegacyHost &&
        !binding.IsWorkflowBound(),
        "clearing workflow context restores deterministic legacy source");

    WorkflowEditorContext invalid;
    invalid.workflowId = WorkflowId{"workflow.instances"};
    binding.Activate(invalid, store, &runtime);
    Require(binding.Source() == EditorStateSource::InvalidWorkflow,
        "invalid Workflow context never falls through to legacy Host authority");
    binding.Clear();
}

void TestWorkflowImportDestinationAdapter()
{
    WorkflowInstanceStore store;
    const NodeId dataA{"data.a"}, dataB{"data.b"};
    const ResourceId resourceA{"resource.a"}, resourceB{"resource.b"};
    Require(store.RegisterDataNode(dataA, resourceA, Series(1, 2)) ==
        InstanceStateError::None &&
        store.RegisterDataNode(dataB, resourceB, Series(3, 4)) ==
        InstanceStateError::None, "register import destinations");

    DataImport::PreparedImportCommit ordinal;
    ordinal.yValues = {10.0f, 20.0f, 30.0f};
    ordinal.xState.mode = XData::Mode::Ordinal;
    ordinal.xState.values = XData::MakeOrdinalValues();
    Require(CommitWorkflowImport(ordinal, resourceA, store) ==
        WorkflowImportError::None, "ordinal import commits active resource A");
    Require(store.FindData(resourceA)->series.points.size() == 3 &&
        store.FindData(resourceA)->series.points[2].x == 2.0 &&
        store.FindData(resourceA)->series.points[2].y == 30.0 &&
        store.FindData(resourceB)->series.points[0].y == 3.0,
        "ordinal import preserves rows and leaves B untouched");

    DataImport::PreparedImportCommit explicitX;
    explicitX.yValues = {7.0f, 8.0f};
    explicitX.xState.mode = XData::Mode::Explicit;
    explicitX.xState.values = XData::MakeOrdinalValues();
    explicitX.xState.values[0] = 100.0;
    explicitX.xState.values[1] = 250.0;
    Require(CommitWorkflowImport(explicitX, resourceB, store) ==
        WorkflowImportError::None, "explicit X import commits active resource B");
    Require(store.FindData(resourceB)->series.points[0].x == 100.0 &&
        store.FindData(resourceB)->series.points[1].x == 250.0 &&
        store.FindData(resourceA)->series.points[2].y == 30.0,
        "explicit X/Y is preserved and A remains independent");

    const auto beforeFailure = store.SnapshotData(resourceA);
    DataImport::PreparedImportCommit invalid;
    invalid.xState.mode = XData::Mode::Ordinal;
    invalid.xState.values = XData::MakeOrdinalValues();
    Require(CommitWorkflowImport(invalid, resourceA, store) ==
        WorkflowImportError::InvalidPreparedData &&
        store.FindData(resourceA)->series.points.size() ==
            beforeFailure->AsSeries()->points.size() &&
        store.FindData(resourceA)->series.points[0].x ==
            beforeFailure->AsSeries()->points[0].x &&
        store.FindData(resourceA)->series.points[0].y ==
            beforeFailure->AsSeries()->points[0].y,
        "failed import is non-mutating and cannot corrupt another resource");
}

void TestLegacySeedPolicy()
{
    struct SeedSnapshot { int chartType; int style; int animation; int data; };
    WorkflowLegacySeedPolicy policy;
    Require(policy.TryClaimDataSeed() && !policy.TryClaimDataSeed(),
        "legacy Data seed is claimable exactly once");
    Require(policy.TryClaimVisualSeed() && !policy.TryClaimVisualSeed(),
        "legacy Visual seed is claimable exactly once");

    WorkflowInstanceStore store;
    const NodeId chart{"chart.seed"};
    Require(store.RegisterVisualNode(chart) == InstanceStateError::None &&
        store.SetVisualEditorSnapshot(chart, SeedSnapshot{1, 2, 3, 4}) ==
            InstanceStateError::None,
        "representative legacy chart/style/animation/data seed is stored");
    Require(store.SetVisualEditorSnapshot(chart, SeedSnapshot{9, 8, 7, 6}) ==
        InstanceStateError::None && !policy.TryClaimVisualSeed(),
        "edited Workflow instance rejects repeat legacy seed");
    const auto* edited = std::any_cast<SeedSnapshot>(
        &store.FindVisual(chart)->editorSnapshot);
    Require(edited && edited->chartType == 9 && edited->style == 8 &&
        edited->animation == 7 && edited->data == 6,
        "later refresh/binding preserves edited instance snapshot");
    policy.Reset();
    Require(policy.TryClaimDataSeed() && policy.TryClaimVisualSeed(),
        "a new Workflow session resets deterministic seed ownership");
}
}

int main()
{
    TestDataIsolationAndSnapshots();
    TestVisualIsolationAndBinding();
    TestDefaultsRemovalAndValueCopies();
    TestBindingControllerAndCompleteSnapshots();
    TestWorkflowImportDestinationAdapter();
    TestLegacySeedPolicy();
    std::cout << "WorkflowInstanceStateTests passed\n";
}
