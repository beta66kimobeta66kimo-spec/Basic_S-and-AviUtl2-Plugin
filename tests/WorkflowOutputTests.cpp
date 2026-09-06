#include "Workflow/OutputWorkflowNode.h"
#include "Workflow/HeatmapWorkflowNode.h"
#include "Workflow/WorkflowCanvasModel.h"
#include "Workflow/WorkflowEditorBinding.h"
#include "Workflow/VisualModifierWorkflowNode.h"
#include "Workflow/VisualProjectionContextResolver.h"
#include "Workflow/FunctionWorkflowNode.h"
#include "Workflow/TransitionWorkflowNode.h"
#include "Workflow/GeneratedVisualResolver.h"
#include "Workflow/CompositeWorkflowNode.h"

#include <cstdlib>
#include <iostream>
#include <string>

using namespace Workflow;

namespace
{
void Require(bool condition, const char* message)
{
    if (condition) return;
    std::cerr << "FAILED: " << message << '\n';
    std::exit(1);
}

bool Connect(WorkflowCanvasModel& model, const NodeId& source,
    const PortId& sourcePort, const NodeId& target, const PortId& targetPort)
{
    return model.BeginConnectionDrag(source, sourcePort) &&
        model.CompleteConnectionDrag(target, targetPort).IsValid();
}

std::optional<ConnectionId> OutputConnection(const WorkflowCanvasModel& model)
{
    for (const auto& [id, connection] : model.Runtime().Graph().Connections())
        if (connection.targetPortId == kOutputVisualInputPortId) return id;
    return std::nullopt;
}

void TestTypedAuthorityAndNavigationSeparation()
{
    WorkflowCanvasModel model(WorkflowId{"workflow.output.authority"});
    const NodeId data = *model.CreateNode(WorkflowNodeFactoryKind::Data, {0,0});
    const NodeId chartA = *model.CreateNode(WorkflowNodeFactoryKind::Chart, {240,0});
    const NodeId chartB = *model.CreateNode(WorkflowNodeFactoryKind::Chart, {240,160});
    const NodeId output = *model.CreateNode(WorkflowNodeFactoryKind::Output, {500,0});
    Require(!model.CreateNode(WorkflowNodeFactoryKind::Output, {500,160}),
        "a second production Output is rejected deterministically");
    Require(Connect(model, data, PortId{"series.out"}, chartA,
        PortId{"series.in"}), "Data connects to Chart A");
    Require(Connect(model, chartA, kVisualOutputPortId, output,
        kOutputVisualInputPortId), "Chart VisualOutput connects to Output");
    Require(SynchronizeFormalOutput(model.Runtime()).IsSuccess(),
        "direct Chart to Output evaluates for explicit Formal apply");
    Require(!Connect(model, data, PortId{"series.out"}, output,
        kOutputVisualInputPortId), "Series to Output is rejected");
    const NodeId matrix = *model.CreateNode(
        WorkflowNodeFactoryKind::MatrixSource, {0,320});
    Require(!Connect(model, matrix, PortId{"matrix.out"}, output,
        kOutputVisualInputPortId), "Matrix to Output is rejected");

    WorkflowEditorBinding binding;
    Require(model.SelectNode(chartB), "navigate Chart B");
    binding.Activate(model.Session().Current(), model.InstanceStore(),
        &model.Runtime());
    Require(binding.ActiveVisual()->nodeId == chartB &&
        binding.FormalVisualId() == std::optional<NodeId>{chartA},
        "active editor context is independent from Formal Output authority");
    Require(model.RenameNode(chartA, "Renamed A") &&
        model.MoveNode(chartA, {75,25}) &&
        binding.FormalVisualId() == std::optional<NodeId>{chartA},
        "rename and movement do not alter stable authority");

    const auto connection = OutputConnection(model);
    Require(connection && model.Disconnect(*connection) &&
        !binding.FormalVisual(), "disconnect resolves to safe empty");
    Require(Connect(model, chartB, kVisualOutputPortId, output,
        kOutputVisualInputPortId) &&
        binding.FormalVisualId() == std::optional<NodeId>{chartB},
        "rewire changes Formal authority to Chart B");
    Require(model.DeleteNode(chartA) &&
        binding.FormalVisualId() == std::optional<NodeId>{chartB},
        "deleting unrelated Visual preserves authority");
    Require(model.DeleteNode(chartB) && !binding.FormalVisual(),
        "deleting connected Visual clears authority without stale fallback");
    Require(model.DeleteNode(output) &&
        ResolveFormalOutput(model.Runtime().Graph()).status ==
            FormalOutputStatus::MissingOutputNode,
        "deleting Output leaves safe empty authority");
}

void TestHeatmapAndExtensibleVisualContract()
{
    WorkflowCanvasModel model(WorkflowId{"workflow.output.heatmap"});
    const NodeId matrix = *model.CreateNode(
        WorkflowNodeFactoryKind::MatrixSource, {0,0});
    const NodeId heatmap = *model.CreateNode(
        WorkflowNodeFactoryKind::Heatmap, {240,0});
    const NodeId output = *model.CreateNode(
        WorkflowNodeFactoryKind::Output, {500,0});
    Require(Connect(model, matrix, PortId{"matrix.out"}, heatmap,
        PortId{"matrix.in"}), "Matrix connects to Heatmap");
    Require(Connect(model, heatmap, kHeatmapVisualOutputPortId, output,
        kOutputVisualInputPortId), "Heatmap connects through VisualOutput");
    Require(SynchronizeFormalOutput(model.Runtime()).IsSuccess(),
        "direct Heatmap to Output evaluates for explicit Formal apply");
    const auto resolved = ResolveFormalOutput(model.Runtime().Graph());
    Require(resolved.IsResolved() && resolved.producerNodeId == heatmap,
        "Output core resolves Heatmap without chart-type branching");
    const NodeId chart = *model.CreateNode(
        WorkflowNodeFactoryKind::Chart, {240,180});
    Require(model.SelectNode(chart), "navigate unrelated Chart");
    WorkflowEditorBinding binding;
    binding.Activate(model.Session().Current(), model.InstanceStore(),
        &model.Runtime());
    Require(binding.ActiveVisual()->nodeId == chart &&
        binding.FormalVisualId() == std::optional<NodeId>{heatmap},
        "Heatmap Formal authority survives Chart navigation");

    WorkflowNode composite(NodeId{"future.composite"}, "composite",
        "Composite", "Future Composite");
    Require(composite.AddPort({kVisualOutputPortId, composite.Id(),
        PortDirection::Output, ValueType::VisualOutput, false,
        ConnectionCardinality::Multiple}),
        "future producers use the same VisualOutput contract");
}

void TestAmbiguousGraphFailsClosed()
{
    WorkflowRuntime runtime;
    Require(RegisterOutputWorkflowNode(runtime, NodeId{"output.a"}) &&
        RegisterOutputWorkflowNode(runtime, NodeId{"output.b"}) &&
        ResolveFormalOutput(runtime.Graph()).status ==
            FormalOutputStatus::MultipleOutputNodes,
        "an externally malformed multiple-Output graph fails closed");
}

void TestLegacyModeRemainsIndependent()
{
    WorkflowEditorBinding binding;
    Require(binding.Source() == EditorStateSource::LegacyHost &&
        !binding.FormalVisual(),
        "without Workflow activation legacy Host authority remains unchanged");
}

void TestModifierResolutionAndFormalAuthority()
{
    WorkflowCanvasModel model(WorkflowId{"workflow.modifier.chain"});
    const NodeId data = *model.CreateNode(WorkflowNodeFactoryKind::Data, {0,0});
    const NodeId chart = *model.CreateNode(WorkflowNodeFactoryKind::Chart, {220,0});
    const NodeId style = *model.CreateNode(WorkflowNodeFactoryKind::Style, {440,0});
    const NodeId analysis = *model.CreateNode(
        WorkflowNodeFactoryKind::StatisticalAnalysis, {550,0});
    const NodeId animation = *model.CreateNode(
        WorkflowNodeFactoryKind::Animation, {660,0});
    const NodeId output = *model.CreateNode(WorkflowNodeFactoryKind::Output, {880,0});
    Require(Connect(model, data, PortId{"series.out"}, chart,
        kChartSeriesInputPortId), "Data connects to modifier-chain Chart");
    Require(Connect(model, chart, kVisualOutputPortId, analysis,
        kVisualModifierInputPortId), "Chart connects to Statistical Analysis modifier");
    Require(Connect(model, analysis, kVisualModifierOutputPortId, style,
        kVisualModifierInputPortId), "Analysis connects to Style modifier");
    Require(Connect(model, style, kVisualModifierOutputPortId, animation,
        kVisualModifierInputPortId), "Style connects to Animation modifier");
    Require(Connect(model, animation, kVisualModifierOutputPortId, output,
        kOutputVisualInputPortId), "Animation connects to Output");

    const auto direct = ResolveVisualProjectionContext(model.Runtime().Graph(), chart);
    const auto styleContext = ResolveVisualProjectionContext(
        model.Runtime().Graph(), style);
    const auto analysisContext = ResolveVisualProjectionContext(
        model.Runtime().Graph(), analysis);
    const auto animationContext = ResolveVisualProjectionContext(
        model.Runtime().Graph(), animation);
    Require(direct.IsResolved() && direct.ownerNodeId == chart,
        "Chart resolves to itself as canonical visual owner");
    Require(styleContext.IsResolved() && styleContext.ownerNodeId == chart,
        "Style resolves its canonical upstream Chart");
    Require(analysisContext.IsResolved() && analysisContext.ownerNodeId == chart,
        "Statistical Analysis resolves its canonical upstream Chart");
    Require(animationContext.IsResolved() && animationContext.ownerNodeId == chart &&
        animationContext.upstreamChain ==
            std::vector<NodeId>{animation, style, analysis, chart},
        "Animation resolves the deterministic modifier chain");
    Require(!model.InstanceStore().FindVisual(style) &&
        !model.InstanceStore().FindVisual(analysis) &&
        !model.InstanceStore().FindVisual(animation),
        "modifiers never create duplicate canonical VisualNodeState");
    Require(SynchronizeFormalOutput(model.Runtime()).IsSuccess(),
        "modifier pass-through chain evaluates successfully");

    WorkflowEditorBinding binding;
    Require(model.SelectNode(style), "Style modifier can be selected");
    binding.Activate(model.Session().Current(), model.InstanceStore(),
        &model.Runtime());
    Require(model.Session().Current().activeNodeKind == NodeKind::Style &&
        model.Session().Current().editorTarget == EditorTarget::Style,
        "Style modifier retains Style editor identity");
    Require(binding.FormalVisualId() == std::optional<NodeId>{chart} &&
        binding.FormalVisual() == model.InstanceStore().FindVisual(chart),
        "Formal binding resolves modifier producer to canonical Chart owner");

    Require(model.Runtime().MarkNodeDirty(chart), "Chart can be marked dirty");
    Require(model.Runtime().Status(style)->state == NodeExecutionState::Dirty &&
        model.Runtime().Status(analysis)->state == NodeExecutionState::Dirty &&
        model.Runtime().Status(animation)->state == NodeExecutionState::Dirty &&
        model.Runtime().Status(output)->state == NodeExecutionState::Dirty,
        "dirty state propagates through both modifiers to Output");
}

void TestModifierFailureAndLifecycleContracts()
{
    WorkflowCanvasModel model(WorkflowId{"workflow.modifier.failures"});
    const NodeId chartA = *model.CreateNode(WorkflowNodeFactoryKind::Chart, {0,0});
    const NodeId chartB = *model.CreateNode(WorkflowNodeFactoryKind::Chart, {0,160});
    const NodeId style = *model.CreateNode(WorkflowNodeFactoryKind::Style, {240,0});
    const NodeId analysis = *model.CreateNode(
        WorkflowNodeFactoryKind::StatisticalAnalysis, {240,160});
    const NodeId animation = *model.CreateNode(
        WorkflowNodeFactoryKind::Animation, {480,0});
    Require(ResolveVisualProjectionContext(model.Runtime().Graph(), style).status ==
        VisualProjectionResolutionStatus::Missing,
        "disconnected Style fails closed as Missing");
    Require(ResolveVisualProjectionContext(model.Runtime().Graph(), analysis).status ==
        VisualProjectionResolutionStatus::Missing &&
        !model.InstanceStore().FindVisual(analysis),
        "disconnected Statistical Analysis fails closed and owns no duplicate state");
    Require(Connect(model, chartA, kVisualOutputPortId, style,
        kVisualModifierInputPortId), "connect first modifier owner");
    const NodeId data = *model.CreateNode(WorkflowNodeFactoryKind::Data, {0,320});
    Require(!Connect(model, data, PortId{"series.out"}, style,
        kVisualModifierInputPortId),
        "non-VisualOutput upstream is rejected by the typed-port contract");
    Require(Connect(model, style, kVisualModifierOutputPortId, animation,
        kVisualModifierInputPortId), "connect modifier lifecycle chain");
    Require(model.DeleteNode(chartA) &&
        ResolveVisualProjectionContext(model.Runtime().Graph(), animation).status ==
            VisualProjectionResolutionStatus::Missing,
        "deleting upstream owner invalidates the chain without stale fallback");

    Require(Connect(model, chartB, kVisualOutputPortId, style,
        kVisualModifierInputPortId), "rewire Style to Chart B");
    Require(ResolveVisualProjectionContext(model.Runtime().Graph(), animation).ownerNodeId ==
        std::optional<NodeId>{chartB}, "rewire changes owner deterministically");
    const auto clones = model.CloneNodes({style}, {20,20});
    Require(clones.size() == 1 &&
        ResolveVisualProjectionContext(model.Runtime().Graph(), clones.front()).status ==
            VisualProjectionResolutionStatus::Missing &&
        !model.InstanceStore().FindVisual(clones.front()),
        "cloned modifier has fresh identity, no copied edge, and no canonical state");
    Require(model.DeleteNode(style) &&
        ResolveVisualProjectionContext(model.Runtime().Graph(), animation).status ==
            VisualProjectionResolutionStatus::Missing,
        "deleting a modifier leaves its downstream chain safely Missing");

    WorkflowRuntime cycleRuntime;
    Require(RegisterVisualModifierWorkflowNode(cycleRuntime, NodeId{"style.cycle"},
        VisualModifierKind::Style, "Style", "Style") &&
        RegisterVisualModifierWorkflowNode(cycleRuntime, NodeId{"animation.cycle"},
            VisualModifierKind::Animation, "Animation", "Animation"),
        "create cycle fixtures");
    Require(cycleRuntime.AddConnection({ConnectionId{"cycle.1"},
        NodeId{"style.cycle"}, kVisualModifierOutputPortId,
        NodeId{"animation.cycle"}, kVisualModifierInputPortId}).IsValid() &&
        cycleRuntime.AddConnection({ConnectionId{"cycle.2"},
            NodeId{"animation.cycle"}, kVisualModifierOutputPortId,
            NodeId{"style.cycle"}, kVisualModifierInputPortId}).IsValid(),
        "graph accepts a structurally typed cycle for deterministic detection");
    Require(ResolveVisualProjectionContext(cycleRuntime.Graph(),
        NodeId{"style.cycle"}).status == VisualProjectionResolutionStatus::Cycle,
        "resolver detects cycle without recursion or hang");

    WorkflowRuntime invalidRuntime;
    WorkflowNode invalid(NodeId{"invalid.modifier"}, "style", "Style", "Style");
    Require(invalid.AddPort({kVisualModifierInputPortId, invalid.Id(),
        PortDirection::Input, ValueType::Series, true,
        ConnectionCardinality::Single}) &&
        invalidRuntime.AddNode(std::move(invalid)) == NodeAddError::None,
        "create invalid typed modifier fixture");
    Require(ResolveVisualProjectionContext(invalidRuntime.Graph(),
        NodeId{"invalid.modifier"}).status ==
            VisualProjectionResolutionStatus::Missing,
        "unconnected invalid modifier remains safely Missing");
    Require(ResolveVisualProjectionContext(invalidRuntime.Graph(),
        NodeId{"not.present"}).status == VisualProjectionResolutionStatus::Missing,
        "missing requested node fails closed");

    WorkflowRuntime ambiguousRuntime;
    WorkflowNode ownerA(NodeId{"owner.a"}, "chart", "Chart", "Chart A");
    WorkflowNode ownerB(NodeId{"owner.b"}, "chart", "Chart", "Chart B");
    WorkflowNode ambiguous(NodeId{"style.ambiguous"}, "statistics",
        "Statistical Analysis", "Analysis");
    Require(ownerA.AddPort({kVisualOutputPortId, ownerA.Id(),
        PortDirection::Output, ValueType::VisualOutput, false,
        ConnectionCardinality::Multiple}) &&
        ownerB.AddPort({kVisualOutputPortId, ownerB.Id(),
            PortDirection::Output, ValueType::VisualOutput, false,
            ConnectionCardinality::Multiple}) &&
        ambiguous.AddPort({kVisualModifierInputPortId, ambiguous.Id(),
            PortDirection::Input, ValueType::VisualOutput, true,
            ConnectionCardinality::Multiple}) &&
        ambiguousRuntime.AddNode(std::move(ownerA)) == NodeAddError::None &&
        ambiguousRuntime.AddNode(std::move(ownerB)) == NodeAddError::None &&
        ambiguousRuntime.AddNode(std::move(ambiguous)) == NodeAddError::None,
        "create ambiguous projection fixture");
    Require(ambiguousRuntime.AddConnection({ConnectionId{"ambiguous.1"},
        NodeId{"owner.a"}, kVisualOutputPortId, NodeId{"style.ambiguous"},
        kVisualModifierInputPortId}).IsValid() &&
        ambiguousRuntime.AddConnection({ConnectionId{"ambiguous.2"},
            NodeId{"owner.b"}, kVisualOutputPortId,
            NodeId{"style.ambiguous"}, kVisualModifierInputPortId}).IsValid(),
        "create multiple upstream visual candidates");
    Require(ResolveVisualProjectionContext(ambiguousRuntime.Graph(),
        NodeId{"style.ambiguous"}).status ==
            VisualProjectionResolutionStatus::Ambiguous,
        "multiple upstream owners fail closed without arbitrary selection");
    WorkflowGraph invalidGraph;
    WorkflowNode invalidSource(NodeId{"invalid.data"}, "custom.visual",
        "Unsupported", "Unsupported");
    WorkflowNode invalidAnalysis(NodeId{"invalid.analysis"}, "statistics",
        "Statistical Analysis", "Analysis");
    Require(invalidSource.AddPort({PortId{"wrong.out"}, invalidSource.Id(),
            PortDirection::Output, ValueType::VisualOutput, false,
            ConnectionCardinality::Multiple}) &&
        invalidAnalysis.AddPort({kVisualModifierInputPortId,
            invalidAnalysis.Id(), PortDirection::Input,
            ValueType::VisualOutput, true, ConnectionCardinality::Single}) &&
        invalidGraph.AddNode(std::move(invalidSource)) == NodeAddError::None &&
        invalidGraph.AddNode(std::move(invalidAnalysis)) == NodeAddError::None &&
        invalidGraph.AddConnection({ConnectionId{"invalid.analysis.edge"},
            NodeId{"invalid.data"}, PortId{"wrong.out"},
            NodeId{"invalid.analysis"}, kVisualModifierInputPortId}).IsValid(),
        "invalid analysis fixture registers an unsupported visual producer");
    Require(ResolveVisualProjectionContext(invalidGraph,
            NodeId{"invalid.analysis"}).status ==
            VisualProjectionResolutionStatus::InvalidType,
        "unsupported analytical upstream fails closed as InvalidType");
    Require(ResolveVisualProjectionContext(ambiguousRuntime.Graph(),
        NodeId{"owner.a"}).status == VisualProjectionResolutionStatus::Resolved &&
        ResolveVisualProjectionContext(ambiguousRuntime.Graph(),
            NodeId{"style.ambiguous"}).candidateOwnerNodeIds.size() == 2,
        "ambiguous diagnostic exposes stable candidate identities");
}

void TestSingleModifierFormalChains()
{
    const auto verify = [](WorkflowNodeFactoryKind modifierKind)
    {
        WorkflowCanvasModel model(WorkflowId{modifierKind ==
            WorkflowNodeFactoryKind::Style ? "workflow.style.only" :
            modifierKind == WorkflowNodeFactoryKind::Animation ?
            "workflow.animation.only" : "workflow.statistics.only"});
        const NodeId data = *model.CreateNode(WorkflowNodeFactoryKind::Data, {0,0});
        const NodeId chart = *model.CreateNode(WorkflowNodeFactoryKind::Chart, {200,0});
        const NodeId modifier = *model.CreateNode(modifierKind, {400,0});
        const NodeId output = *model.CreateNode(WorkflowNodeFactoryKind::Output, {600,0});
        Require(Connect(model, data, PortId{"series.out"}, chart,
            kChartSeriesInputPortId), "single modifier fixture data connection");
        Require(Connect(model, chart, kVisualOutputPortId, modifier,
            kVisualModifierInputPortId), "single modifier fixture visual input");
        Require(Connect(model, modifier, kVisualModifierOutputPortId, output,
            kOutputVisualInputPortId), "single modifier fixture Output connection");
        Require(SynchronizeFormalOutput(model.Runtime()).IsSuccess(),
            "single modifier chain executes");
        Require(ResolveVisualProjectionContext(model.Runtime().Graph(), modifier)
            .ownerNodeId == std::optional<NodeId>{chart},
            "single modifier resolves its Chart owner");
        Require(model.SelectNode(modifier), "single modifier selection succeeds");
        WorkflowEditorBinding binding;
        binding.Activate(model.Session().Current(), model.InstanceStore(),
            &model.Runtime());
        Require(binding.FormalVisualId() == std::optional<NodeId>{chart},
            "single modifier Formal authority resolves to Chart");
    };
    verify(WorkflowNodeFactoryKind::Style);
    verify(WorkflowNodeFactoryKind::Animation);
    verify(WorkflowNodeFactoryKind::StatisticalAnalysis);
}

void TestTemporalGeneratedVisualFormalChains()
{
    const auto verify = [](std::vector<WorkflowNodeFactoryKind> chain)
    {
        WorkflowCanvasModel model(WorkflowId{"workflow.temporal.formal"});
        const NodeId first = *model.CreateNode(
            WorkflowNodeFactoryKind::Function, {0, 0});
        const NodeId second = *model.CreateNode(
            WorkflowNodeFactoryKind::Function, {0, 160});
        const NodeId transition = *model.CreateNode(
            WorkflowNodeFactoryKind::Transition, {240, 80});
        Require(Connect(model, first, kFunctionVisualOutputPortId, transition,
            kTransitionInputAPortId) &&
            Connect(model, second, kFunctionVisualOutputPortId, transition,
                kTransitionInputBPortId),
            "Function producers connect to temporal Transition");
        NodeId producer = transition;
        PortId producerPort = kTransitionVisualOutputPortId;
        double x = 460.0;
        for (const auto kind : chain)
        {
            const NodeId modifier = *model.CreateNode(kind, {x, 80});
            Require(Connect(model, producer, producerPort, modifier,
                kVisualModifierInputPortId),
                "generated visual connects through generic modifier");
            producer = modifier;
            producerPort = kVisualModifierOutputPortId;
            x += 180.0;
        }
        const NodeId output = *model.CreateNode(
            WorkflowNodeFactoryKind::Output, {x, 80});
        Require(Connect(model, producer, producerPort, output,
            kOutputVisualInputPortId) &&
            SynchronizeFormalOutput(model.Runtime()).IsSuccess(),
            "Transition dependency closure evaluates through Output");

        auto state = *model.InstanceStore().FindTransition(transition);
        state.mode = TransitionMode::Synchronized;
        state.previewProgress = 0.25;
        Require(model.InstanceStore().SetTransitionState(transition, state),
            "temporal state fixture is valid");
        const auto preview = ResolveGeneratedVisual(model.Runtime().Graph(),
            model.InstanceStore(), transition,
            TemporalEvaluationContext{0.25});
        const auto formal = ResolveGeneratedVisual(model.Runtime().Graph(),
            model.InstanceStore(), transition,
            TemporalEvaluationContext{0.25});
        Require(preview.IsResolved() && formal.IsResolved() &&
            preview.result->kind == formal.result->kind &&
            preview.result->inputA == formal.result->inputA &&
            preview.result->inputB == formal.result->inputB &&
            preview.result->progress == formal.result->progress &&
            preview.result->easedProgress == formal.result->easedProgress &&
            preview.result->universalTransition &&
            formal.result->universalTransition &&
            preview.result->universalTransition->correspondence.edges ==
                formal.result->universalTransition->correspondence.edges,
            "Preview and Formal use one temporal generated descriptor");
    };
    verify({});
    verify({WorkflowNodeFactoryKind::Style});
    verify({WorkflowNodeFactoryKind::Animation});
    verify({WorkflowNodeFactoryKind::Style,
        WorkflowNodeFactoryKind::Animation});
    verify({WorkflowNodeFactoryKind::StatisticalAnalysis});

    WorkflowCanvasModel composite(WorkflowId{"workflow.temporal.composite"});
    const NodeId a = *composite.CreateNode(WorkflowNodeFactoryKind::Function,
        {0, 0});
    const NodeId b = *composite.CreateNode(WorkflowNodeFactoryKind::Function,
        {0, 160});
    const NodeId transition = *composite.CreateNode(
        WorkflowNodeFactoryKind::Transition, {220, 80});
    const NodeId composition = *composite.CreateNode(
        WorkflowNodeFactoryKind::Composite, {440, 80});
    const NodeId output = *composite.CreateNode(
        WorkflowNodeFactoryKind::Output, {660, 80});
    Require(Connect(composite, a, kFunctionVisualOutputPortId, transition,
        kTransitionInputAPortId) &&
        Connect(composite, b, kFunctionVisualOutputPortId, transition,
            kTransitionInputBPortId) &&
        Connect(composite, transition, kTransitionVisualOutputPortId,
            composition, kCompositeVisualInputPortId) &&
        Connect(composite, composition, kCompositeVisualOutputPortId, output,
            kOutputVisualInputPortId) &&
        SynchronizeFormalOutput(composite.Runtime()).IsSuccess(),
        "Composite remains a generic consumer of temporal VisualOutput");
}
}

int main()
{
    TestTypedAuthorityAndNavigationSeparation();
    TestHeatmapAndExtensibleVisualContract();
    TestAmbiguousGraphFailsClosed();
    TestLegacyModeRemainsIndependent();
    TestModifierResolutionAndFormalAuthority();
    TestModifierFailureAndLifecycleContracts();
    TestSingleModifierFormalChains();
    TestTemporalGeneratedVisualFormalChains();
    std::cout << "WorkflowOutputTests PASS\n";
}
