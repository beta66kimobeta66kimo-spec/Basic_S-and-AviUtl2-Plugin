#include "Workflow/TemporalVisualSequence.h"
#include "Workflow/OutputWorkflowNode.h"
#include "Workflow/TransitionPresentation.h"
#include "Workflow/TransitionWorkflowNode.h"

#include <cmath>
#include <cstdlib>
#include <iostream>

namespace
{
void Require(bool value, const char* message)
{
    if (!value) { std::cerr << "FAILED: " << message << '\n'; std::exit(1); }
}

bool Near(double a, double b) { return std::abs(a - b) < 1.0e-9; }
}

int main()
{
    using namespace Workflow;
    WorkflowRuntime runtime;
    WorkflowInstanceStore store;
    const NodeId a{"a"}, b{"b"}, c{"c"}, d{"d"};
    const NodeId t1{"t1"}, t2{"t2"}, t3{"t3"};
    auto registerVisual = [&](const NodeId& id,
        const char* typeIdentity = "chart")
    {
        WorkflowNode node(id, typeIdentity, id.Value(), id.Value());
        Require(node.AddPort({kVisualOutputPortId, id, PortDirection::Output,
            ValueType::VisualOutput, false, ConnectionCardinality::Multiple}),
            "add visual output");
        Require(runtime.AddNode(std::move(node)) == NodeAddError::None,
            "register visual graph node");
        Require(store.RegisterVisualNode(id) == InstanceStateError::None,
            "register visual state");
    };
    registerVisual(a); registerVisual(b); registerVisual(c); registerVisual(d);
    Require(RegisterTransitionWorkflowNode(runtime, store, t1), "register T1");
    Require(RegisterTransitionWorkflowNode(runtime, store, t2), "register T2");
    Require(RegisterTransitionWorkflowNode(runtime, store, t3), "register T3");
    auto connect = [&](const char* id, const NodeId& source,
        const PortId& sourcePort, const NodeId& target, const PortId& targetPort)
    {
        Require(runtime.AddConnection({ConnectionId{id}, source, sourcePort,
            target, targetPort}).IsValid(), id);
    };
    connect("a-t1", a, kVisualOutputPortId, t1, kTransitionInputAPortId);
    connect("b-t1", b, kVisualOutputPortId, t1, kTransitionInputBPortId);
    connect("t1-t2", t1, kTransitionVisualOutputPortId, t2,
        kTransitionInputAPortId);
    connect("c-t2", c, kVisualOutputPortId, t2, kTransitionInputBPortId);
    connect("t2-t3", t2, kTransitionVisualOutputPortId, t3,
        kTransitionInputAPortId);
    connect("d-t3", d, kVisualOutputPortId, t3, kTransitionInputBPortId);
    auto firstState = *store.FindTransition(t1);
    firstState.previewDurationSeconds = 2.0;
    firstState.easing = Animation::AnimationCurve::EaseIn;
    Require(store.SetTransitionState(t1, firstState), "set T1");
    auto secondState = *store.FindTransition(t2);
    secondState.previewDurationSeconds = 3.0;
    secondState.easing = Animation::AnimationCurve::EaseOut;
    Require(store.SetTransitionState(t2, secondState), "set T2");

    const auto one = ResolveTemporalVisualSequence(runtime.Graph(), store, t1);
    Require(one.IsResolved() && one.sequence->keyVisuals ==
        std::vector<NodeId>{a, b} && one.sequence->segments.size() == 1,
        "single transition is naturally a two-key sequence");

    const auto two = ResolveTemporalVisualSequence(runtime.Graph(), store, t2);
    Require(two.IsResolved(), "A-B-C resolves");
    Require(two.sequence->keyVisuals == std::vector<NodeId>{a, b, c},
        "shared B key identity");
    Require(two.sequence->segments.size() == 2 &&
        Near(two.sequence->totalDuration, 5.0), "unequal duration sequence");
    auto at0 = EvaluateTemporalVisualSequence(*two.sequence,
        TemporalEvaluationContext{0.0});
    auto at20 = EvaluateTemporalVisualSequence(*two.sequence,
        TemporalEvaluationContext{0.2});
    auto at40 = EvaluateTemporalVisualSequence(*two.sequence,
        TemporalEvaluationContext{0.4});
    auto at60 = EvaluateTemporalVisualSequence(*two.sequence,
        TemporalEvaluationContext{0.6});
    auto at100 = EvaluateTemporalVisualSequence(*two.sequence,
        TemporalEvaluationContext{1.0});
    Require(at0 && at0->segmentIndex == 0 && Near(at0->linearProgress, 0), "0=A");
    Require(at20 && at20->segmentIndex == 0 && Near(at20->linearProgress, .5),
        "20%=T1 half");
    Require(at40 && at40->segmentIndex == 1 && Near(at40->linearProgress, 0) &&
        at40->exactBoundary, "40%=canonical B boundary");
    Require(at60 && at60->segmentIndex == 1 && Near(at60->linearProgress, 1.0/3.0),
        "60%=T2 third");
    Require(at100 && at100->segmentIndex == 1 && Near(at100->linearProgress, 1),
        "100%=C");
    Require(at20->easedProgress != at20->linearProgress,
        "per-segment easing follows selection");
    const auto editedT2Start = EvaluateTemporalVisualSegment(*two.sequence, t2,
        TemporalEvaluationContext{0.0});
    const auto editedT2Half = EvaluateTemporalVisualSegment(*two.sequence, t2,
        TemporalEvaluationContext{0.5});
    const auto editedT2End = EvaluateTemporalVisualSegment(*two.sequence, t2,
        TemporalEvaluationContext{1.0});
    Require(editedT2Start && editedT2Start->segmentIndex == 1 &&
        Near(editedT2Start->linearProgress, 0.0),
        "second Transition editor starts from flattened B");
    Require(editedT2Half && editedT2Half->segmentIndex == 1 &&
        Near(editedT2Half->linearProgress, 0.5),
        "second Transition editor remains segment-local");
    Require(editedT2End && editedT2End->segmentIndex == 1 &&
        Near(editedT2End->linearProgress, 1.0),
        "second Transition editor ends at flattened C");
    auto equalDuration = *two.sequence;
    equalDuration.segments[0].duration = 1.0;
    equalDuration.segments[1].duration = 1.0;
    equalDuration.totalDuration = 2.0;
    const auto equalQuarter = EvaluateTemporalVisualSequence(equalDuration,
        TemporalEvaluationContext{0.25});
    const auto equalBoundary = EvaluateTemporalVisualSequence(equalDuration,
        TemporalEvaluationContext{0.5});
    Require(equalQuarter && equalQuarter->segmentIndex == 0 &&
        Near(equalQuarter->linearProgress, 0.5),
        "global quarter projects the previous active segment");
    Require(equalBoundary && equalBoundary->segmentIndex == 1 &&
        Near(equalBoundary->linearProgress, 0.0),
        "equal-duration boundary is exact shared B");

    const NodeId functionC{"function.c"}, chartFunction{"chart.function"};
    registerVisual(functionC, "function");
    Require(RegisterTransitionWorkflowNode(runtime, store, chartFunction),
        "register Chart-Function T2");
    connect("t1-chart-function", t1, kTransitionVisualOutputPortId,
        chartFunction, kTransitionInputAPortId);
    connect("function-chart-function", functionC, kVisualOutputPortId,
        chartFunction, kTransitionInputBPortId);
    const auto chartFunctionSequence = ResolveTemporalVisualSequence(
        runtime.Graph(), store, chartFunction);
    Require(chartFunctionSequence.IsResolved() &&
        chartFunctionSequence.sequence->keyVisuals ==
            std::vector<NodeId>{a, b, functionC} &&
        chartFunctionSequence.sequence->segments[1].sourceVisualNodeId == b &&
        chartFunctionSequence.sequence->segments[1].targetVisualNodeId ==
            functionC,
        "Transition prefix resolves flattened Chart B to Function C");
    const auto chartFunctionCapabilities = ResolveTemporalSegmentCapabilities(
        chartFunctionSequence.sequence->segments[1],
        DescribeVisualEndpoint(VisualEndpointKind::Bar, 1),
        DescribeVisualEndpoint(VisualEndpointKind::Function, 1));
    Require(chartFunctionCapabilities.IsResolved() &&
        chartFunctionCapabilities.transition.mode ==
            TransitionMode::FunctionChartTransition &&
        chartFunctionCapabilities.plan.bridge.kind ==
            RepresentationBridgeKind::Absorb,
        "flattened Chart-Function segment retains typed mode and Absorb bridge");

    const NodeId functionA{"function.a"}, functionB{"function.b"};
    const NodeId functionT1{"function.t1"}, functionT2{"function.t2"};
    registerVisual(functionA, "function");
    registerVisual(functionB, "function");
    Require(RegisterTransitionWorkflowNode(runtime, store, functionT1) &&
        RegisterTransitionWorkflowNode(runtime, store, functionT2),
        "register Function sequence");
    connect("fa-ft1", functionA, kVisualOutputPortId, functionT1,
        kTransitionInputAPortId);
    connect("fb-ft1", functionB, kVisualOutputPortId, functionT1,
        kTransitionInputBPortId);
    connect("ft1-ft2", functionT1, kTransitionVisualOutputPortId, functionT2,
        kTransitionInputAPortId);
    connect("fc-ft2", functionC, kVisualOutputPortId, functionT2,
        kTransitionInputBPortId);
    auto functionMorph1 = *store.FindTransition(functionT1);
    auto functionMorph2 = *store.FindTransition(functionT2);
    functionMorph1.mode = TransitionMode::FunctionTransition;
    functionMorph2.mode = TransitionMode::FunctionTransition;
    Require(store.SetTransitionState(functionT1, functionMorph1) &&
        store.SetTransitionState(functionT2, functionMorph2),
        "set Function Morph sequence modes");
    const auto functionSequence = ResolveTemporalVisualSequence(runtime.Graph(),
        store, functionT2);
    Require(functionSequence.IsResolved() &&
        functionSequence.sequence->keyVisuals ==
            std::vector<NodeId>{functionA, functionB, functionC} &&
        functionSequence.sequence->segments[1].sourceVisualNodeId == functionB,
        "Function prefix resolves previous Function key rather than generated frame");
    const auto specialized = ResolveTemporalSegmentCapabilities(
        functionSequence.sequence->segments[1],
        DescribeVisualEndpoint(VisualEndpointKind::Function, 1),
        DescribeVisualEndpoint(VisualEndpointKind::Function, 1));
    Require(specialized.IsResolved() && specialized.transition.mode ==
        TransitionMode::FunctionTransition,
        "Function Morph remains supported in a flattened Function sequence");
    auto tangentSegment = functionSequence.sequence->segments[1];
    tangentSegment.transition.mode = TransitionMode::TangentMotion;
    Require(ResolveTemporalSegmentCapabilities(tangentSegment,
            DescribeVisualEndpoint(VisualEndpointKind::Function, 1),
            DescribeVisualEndpoint(VisualEndpointKind::Function, 1)).status ==
            TemporalSegmentCapabilityStatus::UnsupportedSpecializedMode,
        "multi-segment Tangent Motion remains explicitly fail-closed");

    const auto three = ResolveTemporalVisualSequence(runtime.Graph(), store, t3);
    Require(three.IsResolved() && three.sequence->segments.size() == 3 &&
        three.sequence->keyVisuals == std::vector<NodeId>{a,b,c,d},
        "A-B-C-D resolves");

    const NodeId e{"e"}, t4{"t4"};
    registerVisual(e);
    Require(RegisterTransitionWorkflowNode(runtime, store, t4), "register T4");
    connect("t3-t4", t3, kTransitionVisualOutputPortId, t4,
        kTransitionInputAPortId);
    connect("e-t4", e, kVisualOutputPortId, t4, kTransitionInputBPortId);
    Require(ResolveTemporalVisualSequence(runtime.Graph(), store, t4).status ==
        TemporalSequenceStatus::TooLong, "sequence limit fails closed");

    const NodeId branch{"branch"};
    Require(RegisterTransitionWorkflowNode(runtime, store, branch),
        "register branching transition");
    connect("e-branch", e, kVisualOutputPortId, branch,
        kTransitionInputAPortId);
    connect("t1-branch-b", t1, kTransitionVisualOutputPortId, branch,
        kTransitionInputBPortId);
    Require(ResolveTemporalVisualSequence(runtime.Graph(), store, branch).status ==
        TemporalSequenceStatus::UnsupportedBranching,
        "transition ancestry on target branch fails closed");

    auto badDuration = *store.FindTransition(t2);
    badDuration.previewDurationSeconds = 0.0;
    Require(!store.SetTransitionState(t2, badDuration),
        "store rejects invalid duration");
    auto invalidSequence = *two.sequence;
    invalidSequence.segments[0].duration = 0.0;
    Require(!EvaluateTemporalVisualSequence(invalidSequence,
        TemporalEvaluationContext{.5}), "invalid duration fails closed");

    WorkflowRuntime cyclicRuntime;
    WorkflowInstanceStore cyclicStore;
    const NodeId cycleA{"cycle.a"}, cycleB{"cycle.b"};
    const NodeId cycleVisualA{"cycle.visual.a"};
    const NodeId cycleVisualB{"cycle.visual.b"};
    auto registerCyclicVisual = [&](const NodeId& id)
    {
        WorkflowNode node(id, "chart", id.Value(), id.Value());
        Require(node.AddPort({kVisualOutputPortId, id, PortDirection::Output,
            ValueType::VisualOutput, false, ConnectionCardinality::Multiple}),
            "cycle visual port");
        Require(cyclicRuntime.AddNode(std::move(node)) == NodeAddError::None &&
            cyclicStore.RegisterVisualNode(id) == InstanceStateError::None,
            "cycle visual registration");
    };
    registerCyclicVisual(cycleVisualA); registerCyclicVisual(cycleVisualB);
    Require(RegisterTransitionWorkflowNode(cyclicRuntime, cyclicStore, cycleA) &&
        RegisterTransitionWorkflowNode(cyclicRuntime, cyclicStore, cycleB),
        "cycle transitions register");
    auto cycleConnect = [&](const char* id, const NodeId& source,
        const PortId& sourcePort, const NodeId& target, const PortId& targetPort)
    {
        Require(cyclicRuntime.AddConnection({ConnectionId{id}, source,
            sourcePort, target, targetPort}).IsValid(), id);
    };
    cycleConnect("cycle-b-a", cycleB, kTransitionVisualOutputPortId,
        cycleA, kTransitionInputAPortId);
    cycleConnect("cycle-va-a", cycleVisualA, kVisualOutputPortId,
        cycleA, kTransitionInputBPortId);
    cycleConnect("cycle-a-b", cycleA, kTransitionVisualOutputPortId,
        cycleB, kTransitionInputAPortId);
    cycleConnect("cycle-vb-b", cycleVisualB, kVisualOutputPortId,
        cycleB, kTransitionInputBPortId);
    Require(ResolveTemporalVisualSequence(cyclicRuntime.Graph(), cyclicStore,
        cycleA).status == TemporalSequenceStatus::Cycle,
        "temporal cycle fails closed");

    // Random/reverse seeks are pure: repeating the same t yields the same result.
    for (double t : {0.8, 0.2, 0.8, 0.4})
    {
        const auto lhs = EvaluateTemporalVisualSequence(*two.sequence,
            TemporalEvaluationContext{t});
        const auto rhs = EvaluateTemporalVisualSequence(*two.sequence,
            TemporalEvaluationContext{t});
        Require(lhs && rhs && lhs->segmentIndex == rhs->segmentIndex &&
            Near(lhs->linearProgress, rhs->linearProgress), "stateless seek");
    }
    std::cout << "TemporalVisualSequenceTests PASS\n";
}
