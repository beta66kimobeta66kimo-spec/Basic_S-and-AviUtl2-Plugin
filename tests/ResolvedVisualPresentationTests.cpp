#include "Workflow/ResolvedVisualPresentation.h"
#include "Workflow/OutputWorkflowNode.h"
#include "Workflow/TransitionWorkflowNode.h"

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <map>

namespace
{
void Require(bool value, const char* expression, int line)
{
    if (value) return;
    std::cerr << "FAILED line " << line << ": " << expression << '\n';
    std::exit(1);
}
#define REQUIRE(value) Require(static_cast<bool>(value), #value, __LINE__)
bool Near(double left, double right)
{ return std::abs(left - right) <= 1.0e-8; }

void RegisterVisual(Workflow::WorkflowRuntime& runtime,
    Workflow::WorkflowInstanceStore& store, const Workflow::NodeId& id,
    const char* type)
{
    Workflow::WorkflowNode node(id, type, id.Value(), id.Value());
    REQUIRE(node.AddPort({Workflow::kVisualOutputPortId, id,
        Workflow::PortDirection::Output, Workflow::ValueType::VisualOutput,
        false, Workflow::ConnectionCardinality::Multiple}));
    REQUIRE(runtime.AddNode(std::move(node)) == Workflow::NodeAddError::None);
    REQUIRE(store.RegisterVisualNode(id) == Workflow::InstanceStateError::None);
}

void Connect(Workflow::WorkflowRuntime& runtime, const char* id,
    const Workflow::NodeId& source, const Workflow::NodeId& target,
    const Workflow::PortId& targetPort)
{
    REQUIRE(runtime.AddConnection({Workflow::ConnectionId{id}, source,
        Workflow::kVisualOutputPortId, target, targetPort}).IsValid());
}
}

int main()
{
    using namespace Workflow;
    WorkflowRuntime runtime;
    WorkflowInstanceStore store;
    const NodeId a{"function.a"}, b{"function.b"}, tangent{"tangent"},
        synchronized{"synchronized"}, integral{"integral"};
    RegisterVisual(runtime, store, a, "function");
    RegisterVisual(runtime, store, b, "function");
    REQUIRE(RegisterTransitionWorkflowNode(runtime, store, tangent));
    REQUIRE(RegisterTransitionWorkflowNode(runtime, store, synchronized));
    REQUIRE(RegisterTransitionWorkflowNode(runtime, store, integral));
    Connect(runtime, "a-tangent", a, tangent, kTransitionInputAPortId);
    Connect(runtime, "b-tangent", b, tangent, kTransitionInputBPortId);
    Connect(runtime, "a-sync", a, synchronized, kTransitionInputAPortId);
    Connect(runtime, "b-sync", b, synchronized, kTransitionInputBPortId);
    Connect(runtime, "a-integral", a, integral, kTransitionInputAPortId);
    Connect(runtime, "b-integral", b, integral, kTransitionInputBPortId);

    auto tangentState = *store.FindTransition(tangent);
    tangentState.mode = TransitionMode::TangentMotion;
    tangentState.pointStart = -2.0;
    tangentState.pointEnd = 2.0;
    REQUIRE(store.SetTransitionState(tangent, tangentState));
    auto synchronizedState = *store.FindTransition(synchronized);
    synchronizedState.mode = TransitionMode::Synchronized;
    synchronizedState.pointStart = -2.0;
    synchronizedState.pointEnd = 2.0;
    REQUIRE(store.SetTransitionState(synchronized, synchronizedState));
    auto integralState = *store.FindTransition(integral);
    integralState.mode = TransitionMode::IntegralAnimation;
    integralState.integralUpperStart = -1.0;
    integralState.integralUpperEnd = 2.0;
    REQUIRE(store.SetTransitionState(integral, integralState));

    std::map<NodeId, EditorState> states;
    EditorState first;
    first.chartType = 1;
    first.functionEnabled = 1;
    first.functionExpression = L"x^2";
    first.functionXMin = -2.0;
    first.functionXMax = 2.0;
    states.emplace(a, first);
    EditorState second = first;
    second.functionExpression = L"2*x";
    states.emplace(b, second);
    const BaseVisualProjection endpoint = [&](const NodeId& id)
        -> std::optional<EditorState>
    {
        const auto found = states.find(id);
        return found == states.end() ? std::nullopt :
            std::optional<EditorState>{found->second};
    };

    for (const double progress : {0.0, .5, 1.0})
    {
        const auto time = *TemporalEvaluationContext::FromUnit(progress);
        const auto tangentFrame = ResolveVisualPresentation(runtime.Graph(),
            store, tangent, time, endpoint);
        REQUIRE(tangentFrame.IsResolved());
        REQUIRE(tangentFrame.analysis && tangentFrame.analysisResult);
        REQUIRE(tangentFrame.analysis->pointEnabled == 1 &&
            tangentFrame.analysis->tangentEnabled == 1);
        REQUIRE(Near(tangentFrame.analysis->pointX, -2.0 + 4.0 * progress));
        REQUIRE(tangentFrame.analysisResult->pointValid);

        const auto syncFrame = ResolveVisualPresentation(runtime.Graph(),
            store, synchronized, time, endpoint);
        REQUIRE(syncFrame.IsResolved() && syncFrame.analysis &&
            syncFrame.analysisResult);
        REQUIRE(syncFrame.state.functionExpression !=
            first.functionExpression);
        REQUIRE(Near(syncFrame.analysis->pointX, -2.0 + 4.0 * progress));

        const auto integralFrame = ResolveVisualPresentation(runtime.Graph(),
            store, integral, time, endpoint);
        REQUIRE(integralFrame.IsResolved() && integralFrame.analysis &&
            integralFrame.analysisResult);
        REQUIRE(integralFrame.analysis->integralEnabled == 1);
        REQUIRE(Near(integralFrame.analysis->integralB,
            -1.0 + 3.0 * progress));
        REQUIRE(integralFrame.analysisResult->integralValid);

        const auto repeated = ResolveVisualPresentation(runtime.Graph(), store,
            synchronized, time, endpoint);
        REQUIRE(repeated.IsResolved());
        REQUIRE(repeated.state.functionExpression ==
            syncFrame.state.functionExpression);
        REQUIRE(Near(repeated.analysisResult->value,
            syncFrame.analysisResult->value));
    }

    // A-B-C uses global sequence time and exposes the active segment as a
    // deterministic presentation instruction.
    const NodeId c{"chart.c"}, chartA{"chart.a"}, chartB{"chart.b"};
    const NodeId t1{"sequence.t1"}, t2{"sequence.t2"};
    RegisterVisual(runtime, store, chartA, "chart");
    RegisterVisual(runtime, store, chartB, "chart");
    RegisterVisual(runtime, store, c, "chart");
    REQUIRE(RegisterTransitionWorkflowNode(runtime, store, t1));
    REQUIRE(RegisterTransitionWorkflowNode(runtime, store, t2));
    Connect(runtime, "ca-t1", chartA, t1, kTransitionInputAPortId);
    Connect(runtime, "cb-t1", chartB, t1, kTransitionInputBPortId);
    REQUIRE(runtime.AddConnection({ConnectionId{"t1-t2"}, t1,
        kTransitionVisualOutputPortId, t2, kTransitionInputAPortId}).IsValid());
    Connect(runtime, "c-t2", c, t2, kTransitionInputBPortId);
    for (const auto& id : {t1, t2})
    {
        auto state = *store.FindTransition(id);
        state.mode = TransitionMode::ChartTransition;
        state.previewDurationSeconds = id == t1 ? 1.0 : 3.0;
        REQUIRE(store.SetTransitionState(id, state));
    }
    EditorState bar;
    bar.chartType = 0;
    bar.data = {{1.0f, 0x00FF0000u, 100}, {2.0f, 0x0000FF00u, 100}};
    states.emplace(chartA, bar);
    bar.data[0].value = 3.0f;
    states.emplace(chartB, bar);
    bar.data[0].value = 5.0f;
    states.emplace(c, bar);
    const auto boundary = ResolveVisualPresentation(runtime.Graph(), store,
        t2, *TemporalEvaluationContext::FromUnit(.25), endpoint);
    REQUIRE(boundary.IsResolved() && boundary.transitionFrame &&
        boundary.temporalSegment);
    REQUIRE(boundary.temporalSegment->segmentIndex == 1);
    REQUIRE(boundary.temporalSegment->exactBoundary);

    std::cout << "ResolvedVisualPresentationTests PASS\n";
}
