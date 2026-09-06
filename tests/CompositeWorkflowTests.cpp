#include "CompositeSnapshot.h"
#include "Workflow/CompositeWorkflowNode.h"
#include "Workflow/HeatmapWorkflowNode.h"
#include "Workflow/MatrixSourceWorkflowNode.h"
#include "Workflow/OutputWorkflowNode.h"
#include "Workflow/WorkflowCanvasModel.h"
#include "Workflow/WorkflowEditorBinding.h"
#include "Workflow/VisualModifierWorkflowNode.h"
#include "Workflow/VisualProjectionContextResolver.h"

#include <cmath>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <optional>
#include <vector>

using namespace Workflow;

namespace
{
void Require(bool condition, const char* message);
bool Connect(WorkflowCanvasModel& model, const NodeId& source,
    const PortId& sourcePort, const NodeId& target, const PortId& targetPort);

void TestModifierChainCompositePreviewResolution()
{
    WorkflowCanvasModel model(WorkflowId{"composite.modifier-preview"});
    const NodeId chart = *model.CreateNode(WorkflowNodeFactoryKind::Chart, {0,0});
    const NodeId style = *model.CreateNode(WorkflowNodeFactoryKind::Style, {200,0});
    const NodeId animation = *model.CreateNode(WorkflowNodeFactoryKind::Animation,
        {400,0});
    const NodeId composite = *model.CreateNode(WorkflowNodeFactoryKind::Composite,
        {600,0});
    Require(Connect(model, chart, kVisualOutputPortId, style,
            kVisualModifierInputPortId) &&
        Connect(model, style, kVisualModifierOutputPortId, animation,
            kVisualModifierInputPortId) &&
        Connect(model, animation, kVisualModifierOutputPortId, composite,
            kCompositeVisualInputPortId),
        "Chart through Style and Animation connects to Composite");
    for (const NodeId& requested : {chart, style, animation})
    {
        const auto resolved = ResolveVisualProjectionContext(
            model.Runtime().Graph(), requested);
        Require(resolved.IsResolved() && resolved.ownerNodeId == chart,
            "Composite preview source resolves through the generic modifier chain");
    }
}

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

std::optional<ConnectionId> ConnectionTo(const WorkflowCanvasModel& model,
    const NodeId& target)
{
    for (const auto& [id, connection] : model.Runtime().Graph().Connections())
        if (connection.targetNodeId == target) return id;
    return std::nullopt;
}

std::optional<ConnectionId> ConnectionFromTo(const WorkflowCanvasModel& model,
    const NodeId& source, const NodeId& target)
{
    for (const auto& [id, connection] : model.Runtime().Graph().Connections())
        if (connection.sourceNodeId == source && connection.targetNodeId == target)
            return id;
    return std::nullopt;
}

void TestTypedCompositeAndOutputAuthority()
{
    WorkflowCanvasModel model(WorkflowId{"composite.typed"});
    const NodeId data = *model.CreateNode(WorkflowNodeFactoryKind::Data, {-220,0});
    const NodeId chartA = *model.CreateNode(WorkflowNodeFactoryKind::Chart, {0,0});
    const NodeId chartB = *model.CreateNode(WorkflowNodeFactoryKind::Chart, {0,180});
    const NodeId composite = *model.CreateNode(WorkflowNodeFactoryKind::Composite, {300,0});
    const NodeId output = *model.CreateNode(WorkflowNodeFactoryKind::Output, {600,0});
    Require(Connect(model, data, PortId{"series.out"}, chartA,
            kChartSeriesInputPortId) &&
        Connect(model, data, PortId{"series.out"}, chartB,
            kChartSeriesInputPortId),
        "shared Data feeds both two-Chart control visuals");
    Require(Connect(model, chartA, PortId{"visual.out"}, composite,
        kCompositeVisualInputPortId), "first VisualOutput connects to Composite");
    Require(Connect(model, chartB, PortId{"visual.out"}, composite,
        kCompositeVisualInputPortId), "multiple VisualOutput input accepts second visual");
    Require(Connect(model, composite, kCompositeVisualOutputPortId, output,
        kOutputVisualInputPortId), "Composite emits generic VisualOutput");
    Require(!Connect(model, composite, kCompositeVisualOutputPortId, composite,
        kCompositeVisualInputPortId), "Composite nesting is rejected");

    const auto* state = model.InstanceStore().FindComposite(composite);
    Require(state && state->elements.size() == 2,
        "connections materialize two stable Composite elements");
    Require(state->elements[0].x != state->elements[1].x ||
        state->elements[0].y != state->elements[1].y,
        "default placement is non-overlapping");
    Require(SynchronizeFormalOutput(model.Runtime()).IsSuccess() &&
        model.Runtime().Status(chartA)->state == NodeExecutionState::Succeeded &&
        model.Runtime().Status(chartB)->state == NodeExecutionState::Succeeded &&
        model.Runtime().Status(composite)->state == NodeExecutionState::Succeeded &&
        model.Runtime().Status(output)->state == NodeExecutionState::Succeeded,
        "two Charts through Composite evaluate for explicit Formal apply");

    WorkflowEditorBinding binding;
    Require(model.SelectNode(chartA), "select unrelated child editor");
    binding.Activate(model.Session().Current(), model.InstanceStore(), &model.Runtime());
    Require(binding.FormalVisualId() == std::optional<NodeId>{composite} &&
        binding.FormalComposite() != nullptr,
        "Output remains authority while active editor is a child visual");
}

void TestElementEditingAndConnectionLifetime()
{
    WorkflowCanvasModel model(WorkflowId{"composite.editing"});
    const NodeId chart = *model.CreateNode(WorkflowNodeFactoryKind::Chart, {0,0});
    const NodeId composite = *model.CreateNode(WorkflowNodeFactoryKind::Composite, {300,0});
    Require(Connect(model, chart, PortId{"visual.out"}, composite,
        kCompositeVisualInputPortId), "connect editing fixture");
    const auto connection = ConnectionTo(model, composite);
    Require(connection.has_value(), "stable connection identity is available");
    Require(model.InstanceStore().SetCompositeElementRect(composite, *connection,
        37.5, 18.25, 240.0, 135.0), "move and resize update Composite-local rectangle");
    Require(model.InstanceStore().SetCompositeElementVisible(composite,
        *connection, false), "visibility toggles independently");
    const auto* state = model.InstanceStore().FindComposite(composite);
    Require(state && std::abs(state->elements[0].x - 37.5) < 1e-9 &&
        state->elements[0].width == 240.0 && !state->elements[0].visible,
        "edited element state remains attached to stable connection");
    Require(model.Disconnect(*connection) &&
        model.InstanceStore().FindComposite(composite)->elements.empty(),
        "disconnect removes the matching Composite element");
    Require(Connect(model, chart, PortId{"visual.out"}, composite,
        kCompositeVisualInputPortId), "rewire creates a fresh safe element");
    Require(model.DeleteNode(chart) &&
        model.InstanceStore().FindComposite(composite)->elements.empty(),
        "source deletion removes stale Composite element identity");
}

void TestRecoverableLayersAndCompositeOpacity()
{
    WorkflowCanvasModel model(WorkflowId{"composite.layers"});
    const NodeId data = *model.CreateNode(WorkflowNodeFactoryKind::Data, {-220,0});
    const NodeId chartA = *model.CreateNode(WorkflowNodeFactoryKind::Chart, {0,0});
    const NodeId chartB = *model.CreateNode(WorkflowNodeFactoryKind::Chart, {0,140});
    const NodeId chartC = *model.CreateNode(WorkflowNodeFactoryKind::Chart, {0,280});
    const NodeId composite = *model.CreateNode(WorkflowNodeFactoryKind::Composite, {300,0});
    const NodeId unrelated = *model.CreateNode(WorkflowNodeFactoryKind::Composite, {600,0});
    const NodeId output = *model.CreateNode(WorkflowNodeFactoryKind::Output, {820,0});
    Require(Connect(model, data, PortId{"series.out"}, chartA,
            kChartSeriesInputPortId) &&
        Connect(model, data, PortId{"series.out"}, chartB,
            kChartSeriesInputPortId) &&
        Connect(model, data, PortId{"series.out"}, chartC,
            kChartSeriesInputPortId) &&
        Connect(model, chartA, kVisualOutputPortId, composite,
            kCompositeVisualInputPortId) &&
        Connect(model, chartB, kVisualOutputPortId, composite,
            kCompositeVisualInputPortId) &&
        Connect(model, chartC, kVisualOutputPortId, composite,
            kCompositeVisualInputPortId) &&
        Connect(model, chartA, kVisualOutputPortId, unrelated,
            kCompositeVisualInputPortId) &&
        Connect(model, composite, kCompositeVisualOutputPortId, output,
            kOutputVisualInputPortId),
        "three visible layers and an unrelated Composite connect");
    Require(SynchronizeFormalOutput(model.Runtime()).IsSuccess(),
        "layer fixture evaluates before establishing applied baseline");
    model.Runtime().FormalApplication().MarkApplied();
    const auto a = ConnectionFromTo(model, chartA, composite);
    const auto b = ConnectionFromTo(model, chartB, composite);
    const auto c = ConnectionFromTo(model, chartC, composite);
    Require(a && b && c, "each layer retains stable connection identity");
    const auto* originalSource = model.InstanceStore().FindVisual(chartA);
    const double sourceOpacity = originalSource->style.opacity;
    Require(model.InstanceStore().SetCompositeElementBackgroundOpacity(
            composite, *a, 25.0) &&
        model.InstanceStore().SetCompositeElementRect(composite, *b,
            37.5, 18.25, 240.0, 135.0) &&
        model.InstanceStore().SetCompositeElementBackgroundOpacity(
            composite, *b, 0.0) &&
        model.InstanceStore().SetCompositeElementVisible(composite, *b, false),
        "hide stores a Composite-local transparent-background override");
    const auto* hidden = model.InstanceStore().FindComposite(composite);
    const auto hiddenB = std::find_if(hidden->elements.begin(), hidden->elements.end(),
        [&](const auto& element) { return element.connectionId == *b; });
    Require(hiddenB != hidden->elements.end() && !hiddenB->visible &&
        std::abs(hiddenB->x - 37.5) < 1e-9 &&
        std::abs(hiddenB->width - 240.0) < 1e-9 &&
        hiddenB->backgroundOpacity == 0.0 &&
        model.Runtime().Graph().FindConnection(*b) != nullptr,
        "hide preserves graph connection, placement, size and opacity");
    Require(model.InstanceStore().SetCompositeElementVisible(composite, *b, true),
        "show restores the same element without reconnecting");
    const auto* shown = model.InstanceStore().FindComposite(composite);
    const auto shownB = std::find_if(shown->elements.begin(), shown->elements.end(),
        [&](const auto& element) { return element.connectionId == *b; });
    Require(shownB != shown->elements.end() && shownB->visible &&
        shownB->sourceVisualNodeId == chartB &&
        std::abs(shownB->x - 37.5) < 1e-9 &&
        shownB->backgroundOpacity == 0.0,
        "show retains stable source identity and presentation metadata");
    Require(model.InstanceStore().FindVisual(chartA)->style.opacity == sourceOpacity,
        "Composite background override never mutates source Visual style");
    const auto* unrelatedState = model.InstanceStore().FindComposite(unrelated);
    Require(unrelatedState && unrelatedState->elements[0].backgroundOpacity == 100.0,
        "the same source has independent 25 and 100 percent Composite overrides");

    Require(model.InstanceStore().SetCompositeElementVisibleLayerIndex(
            composite, *a, 0), "bottom layer can be dragged to top list index");
    const auto* reordered = model.InstanceStore().FindComposite(composite);
    const auto top = std::max_element(reordered->elements.begin(),
        reordered->elements.end(), [](const auto& left, const auto& right)
        { return left.zOrder < right.zOrder; });
    Require(top != reordered->elements.end() && top->connectionId == *a,
        "top list item maps to highest z and therefore topmost rendering");
    std::vector<int> z;
    for (const auto& element : reordered->elements) z.push_back(element.zOrder);
    std::sort(z.begin(), z.end());
    Require(z == std::vector<int>({0, 1, 2}),
        "reorder deterministically normalizes z-order to zero through N minus one");
    const auto unrelatedRevision = unrelatedState->revision;
    Require(model.Runtime().MarkNodeDirty(composite) &&
        model.Runtime().FormalApplication().Status() ==
            FormalApplicationStatus::ChangesPending &&
        model.InstanceStore().FindComposite(unrelated)->revision == unrelatedRevision,
        "layer edit dirties only its Output dependency and not unrelated Composite state");

    Require(model.Disconnect(*b) &&
        model.InstanceStore().FindComposite(composite)->elements.size() == 2,
        "explicit graph disconnect removes the unavailable layer safely");
    Require(model.DeleteNode(chartC) &&
        model.InstanceStore().FindComposite(composite)->elements.size() == 1,
        "source deletion removes its layer without a dangling entry");
}

void TestIndependentCompositesAndDescriptorValidation()
{
    WorkflowCanvasModel model(WorkflowId{"composite.branching"});
    const NodeId chart = *model.CreateNode(WorkflowNodeFactoryKind::Chart, {0,0});
    const NodeId first = *model.CreateNode(WorkflowNodeFactoryKind::Composite, {300,0});
    const NodeId second = *model.CreateNode(WorkflowNodeFactoryKind::Composite, {300,220});
    Require(Connect(model, chart, PortId{"visual.out"}, first,
        kCompositeVisualInputPortId) && Connect(model, chart,
        PortId{"visual.out"}, second, kCompositeVisualInputPortId),
        "one visual can branch to independent Composites");
    const auto firstConnection = ConnectionTo(model, first);
    Require(firstConnection && model.InstanceStore().SetCompositeElementRect(first,
        *firstConnection, 90, 70, 120, 80), "edit first Composite only");
    Require(model.InstanceStore().FindComposite(second)->elements[0].x != 90,
        "Composite placement state is independent");

    CompositeTransport::Snapshot snapshot;
    snapshot.canvasWidth = 640;
    snapshot.canvasHeight = 360;
    snapshot.elementCount = 1;
    snapshot.elements[0].width = 320;
    snapshot.elements[0].height = 180;
    snapshot.elements[0].visual.valueCount = 1;
    snapshot.elements[0].visual.values[0].value = 42.0f;
    snapshot.elements[0].visual.animationEnabled = 1;
    snapshot.elements[0].visual.chartType = 5;
    snapshot.elements[0].visual.heatmapRows = 1;
    snapshot.elements[0].visual.heatmapColumns = 1;
    Require(CompositeTransport::Validate(snapshot) ==
        CompositeTransport::ValidationError::None &&
        CompositeTransport::IsDrawable(snapshot),
        "mixed visual/animation snapshot is valid and drawable");
    std::vector<unsigned char> bytes(sizeof(snapshot));
    std::memcpy(bytes.data(), &snapshot, sizeof(snapshot));
    CompositeTransport::Snapshot roundTrip;
    std::memcpy(&roundTrip, bytes.data(), sizeof(roundTrip));
    Require(CompositeTransport::Validate(roundTrip) ==
        CompositeTransport::ValidationError::None &&
        roundTrip.elements[0].visual.values[0].value == 42.0f,
        "typed descriptor round-trips as an immutable value snapshot");
    const auto immutableCopy = snapshot;
    CompositeTransport::Snapshot absent;
    Require(CompositeTransport::Validate(absent) ==
        CompositeTransport::ValidationError::None &&
        !CompositeTransport::IsDrawable(absent),
        "absent/empty descriptor preserves legacy single-visual behavior");
    snapshot.magic = 0;
    Require(CompositeTransport::Validate(snapshot) ==
        CompositeTransport::ValidationError::InvalidMagic,
        "malformed descriptor fails closed");
    snapshot = immutableCopy;
    snapshot.version = 99;
    Require(CompositeTransport::Validate(snapshot) ==
        CompositeTransport::ValidationError::UnsupportedVersion,
        "version mismatch fails closed");
    snapshot = immutableCopy;
    snapshot.elementCount = CompositeTransport::kMaximumElements + 1;
    Require(CompositeTransport::Validate(snapshot) ==
        CompositeTransport::ValidationError::ExcessiveElementCount,
        "excess element count fails closed before indexing");
    snapshot = immutableCopy;
    snapshot.elements[0].width = -1;
    Require(CompositeTransport::Validate(snapshot) ==
        CompositeTransport::ValidationError::InvalidPlacement,
        "invalid placement fails closed");
    snapshot = immutableCopy;
    snapshot.elements[0].visual.valueCount =
        CompositeTransport::kMaximumValues + 1;
    Require(CompositeTransport::Validate(snapshot) ==
        CompositeTransport::ValidationError::InvalidVisual,
        "oversized visual payload fails closed before materialization");
    Require(immutableCopy.elements[0].visual.values[0].value == 42.0f,
        "value snapshot remains valid independently of source lifetime");
}

void TestExplicitFormalApplicationLifecycle()
{
    WorkflowCanvasModel model(WorkflowId{"composite.explicit-apply"});
    const NodeId data = *model.CreateNode(WorkflowNodeFactoryKind::Data, {0,0});
    const NodeId chart = *model.CreateNode(WorkflowNodeFactoryKind::Chart, {220,0});
    const NodeId composite = *model.CreateNode(
        WorkflowNodeFactoryKind::Composite, {440,0});
    const NodeId output = *model.CreateNode(WorkflowNodeFactoryKind::Output, {660,0});
    Require(Connect(model, data, PortId{"series.out"}, chart,
        kChartSeriesInputPortId) && Connect(model, chart, kVisualOutputPortId,
        composite, kCompositeVisualInputPortId) && Connect(model, composite,
        kCompositeVisualOutputPortId, output, kOutputVisualInputPortId),
        "Data to Chart to Composite to Output connects");
    Require(model.Runtime().Status(output)->state == NodeExecutionState::Dirty,
        "connection propagation marks Output dirty before explicit apply");
    Require(model.Runtime().FormalApplication().Status() ==
            FormalApplicationStatus::ChangesPending &&
        !model.Runtime().FormalApplication().HasAppliedPayload(),
        "connected Draft is pending while Formal remains unapplied");

    const auto first = SynchronizeFormalOutput(model.Runtime());
    Require(first.IsSuccess() &&
        model.Runtime().Status(data)->state == NodeExecutionState::Succeeded &&
        model.Runtime().Status(chart)->state == NodeExecutionState::Succeeded &&
        model.Runtime().Status(composite)->state == NodeExecutionState::Succeeded &&
        model.Runtime().Status(output)->state == NodeExecutionState::Succeeded,
        "explicit apply evaluation resolves the full dependency chain");
    Require(model.Runtime().FormalApplication().Status() ==
            FormalApplicationStatus::ChangesPending,
        "evaluation alone does not commit or mark Formal applied");
    model.Runtime().FormalApplication().MarkApplied();
    Require(model.Runtime().FormalApplication().Status() ==
            FormalApplicationStatus::Applied &&
        model.Runtime().FormalApplication().HasAppliedPayload(),
        "successful Host commit marks the current Draft revision applied");
    const auto outputEvaluationCount =
        model.Runtime().Status(output)->evaluationCount;
    const auto firstAppliedRevision =
        model.Runtime().FormalApplication().AppliedRevision();

    Require(model.Runtime().MarkNodeDirty(chart),
        "Chart presentation change dirties downstream");
    Require(model.Runtime().FormalApplication().Status() ==
            FormalApplicationStatus::ChangesPending &&
        model.Runtime().FormalApplication().AppliedRevision() == firstAppliedRevision,
        "Chart edit marks Draft pending without changing applied revision");
    const auto chartChange = SynchronizeFormalOutput(model.Runtime());
    Require(chartChange.IsSuccess() &&
        model.Runtime().Status(output)->evaluationCount ==
            outputEvaluationCount + 1,
        "explicit apply re-evaluates Composite and Output");
    model.Runtime().FormalApplication().MarkApplied();

    const auto* resource = model.InstanceStore().FindDataForNode(data);
    Require(resource && model.Runtime().MarkResourceDirty(resource->resourceId) == 1,
        "Data revision dirties its dependency closure and pending state");
    const auto dataChange = SynchronizeFormalOutput(model.Runtime());
    Require(dataChange.IsSuccess() &&
        model.Runtime().Status(output)->state == NodeExecutionState::Succeeded,
        "Data revision resolves only when explicit apply evaluates Output");
    model.Runtime().FormalApplication().MarkApplied();

    const auto connection = ConnectionTo(model, composite);
    Require(connection && model.InstanceStore().SetCompositeElementRect(composite,
        *connection, 25, 30, 300, 180) &&
        model.InstanceStore().SetCompositeElementVisible(composite, *connection,
            false) && model.Runtime().MarkNodeDirty(composite),
        "Composite move/resize/visibility uses one presentation dirty trigger");
    Require(model.Runtime().FormalApplication().Status() ==
            FormalApplicationStatus::ChangesPending,
        "Composite presentation edit marks Changes Pending");
    const auto presentationChange = SynchronizeFormalOutput(model.Runtime());
    Require(presentationChange.IsSuccess() &&
        model.Runtime().Status(output)->state == NodeExecutionState::Succeeded,
        "Output apply resolves Composite presentation without manual Execute");
    model.Runtime().FormalApplication().MarkApplied();

    const NodeId unrelated = *model.CreateNode(
        WorkflowNodeFactoryKind::Chart, {660,240});
    Require(model.Runtime().MarkNodeDirty(unrelated) &&
        model.Runtime().FormalApplication().Status() ==
            FormalApplicationStatus::Applied,
        "unrelated dirty branch does not change Output applied status");
    const auto targeted = SynchronizeFormalOutput(model.Runtime());
    Require(targeted.IsSuccess() &&
        model.Runtime().Status(unrelated)->state == NodeExecutionState::Dirty,
        "explicit apply evaluates only the Output dependency closure");

    const auto outputConnection = [&]() -> std::optional<ConnectionId>
    {
        for (const auto& [id, link] : model.Runtime().Graph().Connections())
            if (link.targetNodeId == output) return id;
        return std::nullopt;
    }();
    Require(outputConnection && model.Disconnect(*outputConnection) &&
        ResolveFormalOutput(model.Runtime().Graph()).status ==
            FormalOutputStatus::Disconnected,
        "disconnect makes Draft unresolved without clearing applied Formal");
    const auto appliedBeforeFailure =
        model.Runtime().FormalApplication().AppliedRevision();
    Require(model.Runtime().FormalApplication().HasAppliedPayload() &&
        model.Runtime().FormalApplication().Status() ==
            FormalApplicationStatus::ChangesPending,
        "disconnect preserves the previous applied payload");
    const auto invalidApply = SynchronizeFormalOutput(model.Runtime());
    Require(!invalidApply.IsSuccess(), "disconnected Output apply fails safely");
    model.Runtime().FormalApplication().MarkApplyFailed(
        FormalApplyFailureReason::DescriptorReadbackFailed,
        L"Composite element 2 descriptor readback failed");
    Require(model.Runtime().FormalApplication().Status() ==
            FormalApplicationStatus::ApplyFailed &&
        model.Runtime().FormalApplication().FailureReason() ==
            FormalApplyFailureReason::DescriptorReadbackFailed &&
        model.Runtime().FormalApplication().FailureMessage() ==
            L"Composite element 2 descriptor readback failed" &&
        model.Runtime().FormalApplication().HasAppliedPayload() &&
        model.Runtime().FormalApplication().AppliedRevision() == appliedBeforeFailure,
        "failed apply reports its reason and leaves previous Formal intact");
    Require(Connect(model, composite, kCompositeVisualOutputPortId, output,
        kOutputVisualInputPortId) && SynchronizeFormalOutput(model.Runtime()).IsSuccess(),
        "reconnect permits a later valid explicit apply");
    model.Runtime().FormalApplication().MarkApplied();
    Require(model.Runtime().FormalApplication().FailureReason() ==
            FormalApplyFailureReason::None &&
        model.Runtime().FormalApplication().FailureMessage().empty(),
        "successful retry clears the previous failure reason");

    model.Runtime().FormalApplication().MarkCleared();
    Require(model.Runtime().FormalApplication().Status() ==
            FormalApplicationStatus::AppliedEmpty &&
        !model.Runtime().FormalApplication().HasAppliedPayload(),
        "explicit clear records an applied empty Formal state");
    Require(model.Runtime().MarkNodeDirty(composite) &&
        SynchronizeFormalOutput(model.Runtime()).IsSuccess(),
        "a valid Draft can be reapplied after clear");
    model.Runtime().FormalApplication().MarkApplied();
    Require(model.Runtime().FormalApplication().HasAppliedPayload(),
        "subsequent valid apply restores Formal output");

    const NodeId matrixSource = *model.CreateNode(
        WorkflowNodeFactoryKind::MatrixSource, {0,240});
    const NodeId heatmap = *model.CreateNode(
        WorkflowNodeFactoryKind::Heatmap, {220,240});
    Require(Connect(model, matrixSource, kMatrixSourceOutputPortId, heatmap,
        kHeatmapMatrixInputPortId) && Connect(model, heatmap,
        kHeatmapVisualOutputPortId, composite, kCompositeVisualInputPortId) &&
        SynchronizeFormalOutput(model.Runtime()).IsSuccess(),
        "mixed Chart and Heatmap Composite resolves during explicit apply");
    model.Runtime().FormalApplication().MarkApplied();
    const auto* mixed = model.InstanceStore().FindComposite(composite);
    Require(mixed && mixed->elements.size() == 2 &&
        model.Runtime().Status(heatmap)->state == NodeExecutionState::Succeeded &&
        model.Runtime().Status(output)->state == NodeExecutionState::Succeeded,
        "mixed visual outputs are current at the same Formal generation");
}
}

int main()
{
    TestModifierChainCompositePreviewResolution();
    TestTypedCompositeAndOutputAuthority();
    TestElementEditingAndConnectionLifetime();
    TestRecoverableLayersAndCompositeOpacity();
    TestIndependentCompositesAndDescriptorValidation();
    TestExplicitFormalApplicationLifecycle();
    std::cout << "Composite schema audit: Snapshot="
              << sizeof(CompositeTransport::Snapshot)
              << " bytes, VisualSnapshot="
              << sizeof(CompositeTransport::VisualSnapshot)
              << " bytes, Element="
              << sizeof(CompositeTransport::Element) << " bytes\n";
    std::cout << "CompositeWorkflowTests PASS\n";
}
