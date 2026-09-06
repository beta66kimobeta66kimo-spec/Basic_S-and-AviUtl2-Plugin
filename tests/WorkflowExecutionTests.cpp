#include "Workflow/WorkflowRuntime.h"
#include "XYDataModel.h"

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <string_view>
#include <utility>
#include <vector>

namespace
{
using namespace Workflow;

void Require(bool condition, std::string_view message)
{
    if (condition) return;
    std::cerr << "FAILED: " << message << '\n';
    std::exit(EXIT_FAILURE);
}

PortDescriptor Port(const char* id, const char* owner,
    PortDirection direction, bool required = false,
    ConnectionCardinality cardinality = ConnectionCardinality::Single,
    ValueType type = ValueType::Scalar)
{
    return {PortId{id}, NodeId{owner}, direction, type, required, cardinality};
}

WorkflowNode SourceNode(const char* id, const char* resource = nullptr)
{
    WorkflowNode node(NodeId{id}, "source.scalar", "Source", id);
    Require(node.AddPort(Port("out", id, PortDirection::Output, false,
        ConnectionCardinality::Multiple)), "source output port added");
    if (resource)
        Require(node.SetDataReference(
            DataReference{ResourceId{resource}, ValueType::Scalar}),
            "source resource identity added");
    return node;
}

WorkflowNode UnaryNode(const char* id, bool required = true)
{
    WorkflowNode node(NodeId{id}, "transform.scalar", "Transform", id);
    Require(node.AddPort(Port("in", id, PortDirection::Input, required)),
        "unary input port added");
    Require(node.AddPort(Port("out", id, PortDirection::Output, false,
        ConnectionCardinality::Multiple)), "unary output port added");
    return node;
}

WorkflowNode MultiInputNode(const char* id)
{
    WorkflowNode node(NodeId{id}, "merge.scalar", "Merge", id);
    Require(node.AddPort(Port("values", id, PortDirection::Input, true,
        ConnectionCardinality::Multiple)), "multiple input port added");
    Require(node.AddPort(Port("out", id, PortDirection::Output, false,
        ConnectionCardinality::Multiple)), "merge output port added");
    return node;
}

WorkflowNode TwoInputNode(const char* id)
{
    WorkflowNode node(NodeId{id}, "combine.scalar", "Combine", id);
    Require(node.AddPort(Port("a", id, PortDirection::Input, true)),
        "first distinct input added");
    Require(node.AddPort(Port("b", id, PortDirection::Input, true)),
        "second distinct input added");
    Require(node.AddPort(Port("out", id, PortDirection::Output, false,
        ConnectionCardinality::Multiple)), "combine output port added");
    return node;
}

WorkflowConnection Link(const char* id, const char* source,
    const char* target, const char* targetPort = "in")
{
    return {ConnectionId{id}, NodeId{source}, PortId{"out"},
        NodeId{target}, PortId{targetPort}};
}

struct ScalarState
{
    double value = 0.0;
    bool fail = false;
    mutable int evaluations = 0;
};

class SourceScalarEvaluator final : public INodeEvaluator
{
public:
    explicit SourceScalarEvaluator(std::shared_ptr<ScalarState> state)
        : state_(std::move(state)) {}

    NodeEvaluationResult Evaluate(const NodeEvaluationContext&) const override
    {
        ++state_->evaluations;
        if (state_->fail)
            return NodeEvaluationResult::Failure(
                EvaluationError::EvaluatorRejected, "source failure");
        auto value = RuntimeValue::Scalar(state_->value);
        if (!value) return NodeEvaluationResult::Failure(
            EvaluationError::EvaluatorRejected, "non-finite source");
        NodeOutputs outputs;
        outputs.emplace(PortId{"out"}, std::move(*value));
        return NodeEvaluationResult::Success(std::move(outputs));
    }

private:
    std::shared_ptr<ScalarState> state_;
};

class UnaryScalarEvaluator final : public INodeEvaluator
{
public:
    UnaryScalarEvaluator(double multiplier, double offset,
        std::shared_ptr<ScalarState> state)
        : multiplier_(multiplier), offset_(offset), state_(std::move(state)) {}

    NodeEvaluationResult Evaluate(const NodeEvaluationContext& context) const override
    {
        ++state_->evaluations;
        if (state_->fail) return NodeEvaluationResult::Failure(
            EvaluationError::EvaluatorRejected, "transform failure");
        const auto input = context.inputs.find(PortId{"in"});
        if (input == context.inputs.end() || input->second.size() != 1 ||
            !input->second.front().AsScalar())
            return NodeEvaluationResult::Failure(
                EvaluationError::EvaluatorRejected, "invalid unary input");
        auto value = RuntimeValue::Scalar(
            *input->second.front().AsScalar() * multiplier_ + offset_);
        NodeOutputs outputs;
        outputs.emplace(PortId{"out"}, std::move(*value));
        return NodeEvaluationResult::Success(std::move(outputs));
    }

private:
    double multiplier_ = 1.0;
    double offset_ = 0.0;
    std::shared_ptr<ScalarState> state_;
};

class OptionalScalarEvaluator final : public INodeEvaluator
{
public:
    explicit OptionalScalarEvaluator(std::shared_ptr<ScalarState> state)
        : state_(std::move(state)) {}

    NodeEvaluationResult Evaluate(const NodeEvaluationContext& context) const override
    {
        ++state_->evaluations;
        double result = 7.0;
        const auto input = context.inputs.find(PortId{"in"});
        if (input != context.inputs.end() && !input->second.empty())
            result = *input->second.front().AsScalar();
        auto value = RuntimeValue::Scalar(result);
        NodeOutputs outputs;
        outputs.emplace(PortId{"out"}, std::move(*value));
        return NodeEvaluationResult::Success(std::move(outputs));
    }

private:
    std::shared_ptr<ScalarState> state_;
};

class SumScalarEvaluator final : public INodeEvaluator
{
public:
    SumScalarEvaluator(std::shared_ptr<ScalarState> state,
        std::shared_ptr<std::vector<double>> observed = {})
        : state_(std::move(state)), observed_(std::move(observed)) {}

    NodeEvaluationResult Evaluate(const NodeEvaluationContext& context) const override
    {
        ++state_->evaluations;
        double sum = 0.0;
        for (const auto& [portId, values] : context.inputs)
        {
            (void)portId;
            for (const RuntimeValue& value : values)
            {
                if (!value.AsScalar()) return NodeEvaluationResult::Failure(
                    EvaluationError::EvaluatorRejected, "invalid merge input");
                sum += *value.AsScalar();
                if (observed_) observed_->push_back(*value.AsScalar());
            }
        }
        auto output = RuntimeValue::Scalar(sum);
        NodeOutputs outputs;
        outputs.emplace(PortId{"out"}, std::move(*output));
        return NodeEvaluationResult::Success(std::move(outputs));
    }

private:
    std::shared_ptr<ScalarState> state_;
    std::shared_ptr<std::vector<double>> observed_;
};

double OutputScalar(const WorkflowRuntime& runtime, const char* node)
{
    const RuntimeValue* value = runtime.Output(NodeId{node}, PortId{"out"});
    Require(value && value->AsScalar(), "expected scalar output exists");
    return *value->AsScalar();
}

void RegisterSource(WorkflowRuntime& runtime, const char* node,
    const std::shared_ptr<ScalarState>& state)
{
    Require(runtime.RegisterEvaluator(NodeId{node},
        std::make_shared<SourceScalarEvaluator>(state)),
        "source evaluator registered");
}

void RegisterUnary(WorkflowRuntime& runtime, const char* node,
    double multiplier, double offset, const std::shared_ptr<ScalarState>& state)
{
    Require(runtime.RegisterEvaluator(NodeId{node},
        std::make_shared<UnaryScalarEvaluator>(multiplier, offset, state)),
        "unary evaluator registered");
}

void TestDependencyPlansAndDeterminism()
{
    WorkflowGraph single;
    Require(single.AddNode(SourceNode("A")) == NodeAddError::None,
        "single source graph constructed");
    Require(BuildExecutionPlan(single).order == std::vector<NodeId>{NodeId{"A"}},
        "single source plan is deterministic");

    WorkflowGraph chain;
    Require(chain.AddNode(SourceNode("A")) == NodeAddError::None &&
        chain.AddNode(UnaryNode("B")) == NodeAddError::None &&
        chain.AddNode(UnaryNode("C")) == NodeAddError::None,
        "chain nodes constructed");
    Require(chain.AddConnection(Link("A-B", "A", "B")).IsValid() &&
        chain.AddConnection(Link("B-C", "B", "C")).IsValid(),
        "chain connections constructed");
    const std::vector<NodeId> chainOrder{NodeId{"A"}, NodeId{"B"}, NodeId{"C"}};
    Require(BuildExecutionPlan(chain).order == chainOrder &&
        BuildExecutionPlan(chain).order == chainOrder,
        "repeated plan builds use stable NodeId tie-break");

    WorkflowGraph branch;
    for (auto node : {SourceNode("A"), UnaryNode("B"),
        UnaryNode("C"), UnaryNode("D")})
        Require(branch.AddNode(std::move(node)) == NodeAddError::None,
            "branch node added");
    Require(branch.AddConnection(Link("A-B", "A", "B")).IsValid() &&
        branch.AddConnection(Link("B-C", "B", "C")).IsValid() &&
        branch.AddConnection(Link("B-D", "B", "D")).IsValid(),
        "branch graph connected");
    Require(BuildExecutionPlan(branch).order == std::vector<NodeId>{
        NodeId{"A"}, NodeId{"B"}, NodeId{"C"}, NodeId{"D"}},
        "branch order is dependency-safe then lexical");

    WorkflowGraph merge;
    Require(merge.AddNode(SourceNode("A")) == NodeAddError::None &&
        merge.AddNode(SourceNode("B")) == NodeAddError::None &&
        merge.AddNode(TwoInputNode("C")) == NodeAddError::None,
        "merge nodes constructed");
    Require(merge.AddConnection(Link("A-C", "A", "C", "a")).IsValid() &&
        merge.AddConnection(Link("B-C", "B", "C", "b")).IsValid(),
        "merge inputs connected");
    Require(BuildExecutionPlan(merge).order == std::vector<NodeId>{
        NodeId{"A"}, NodeId{"B"}, NodeId{"C"}},
        "merge waits for both sources");

    WorkflowGraph disconnected;
    for (auto node : {SourceNode("A"), UnaryNode("B"),
        SourceNode("C"), UnaryNode("D")})
        Require(disconnected.AddNode(std::move(node)) == NodeAddError::None,
            "disconnected node added");
    Require(disconnected.AddConnection(Link("A-B", "A", "B")).IsValid() &&
        disconnected.AddConnection(Link("C-D", "C", "D")).IsValid(),
        "disconnected pipelines connected");
    Require(BuildExecutionPlan(disconnected).order == std::vector<NodeId>{
        NodeId{"A"}, NodeId{"B"}, NodeId{"C"}, NodeId{"D"}},
        "disconnected components use lexical ready-node tie-break");
}

WorkflowNode LoopNode(const char* id)
{
    return UnaryNode(id);
}

void TestCycleDetectionAndSafeInvalidRequests()
{
    WorkflowGraph self;
    Require(self.AddNode(LoopNode("A")) == NodeAddError::None,
        "self-loop node added");
    Require(self.AddConnection(Link("self", "A", "A")).IsValid(),
        "self-loop is structurally valid before plan validation");
    const auto selfPlan = BuildExecutionPlan(self);
    Require(selfPlan.error == PlanError::CycleDetected &&
        selfPlan.cycleNodes == std::vector<NodeId>{NodeId{"A"}},
        "self-loop cycle is explicit and finite");

    WorkflowGraph two;
    Require(two.AddNode(LoopNode("A")) == NodeAddError::None &&
        two.AddNode(LoopNode("B")) == NodeAddError::None,
        "two-cycle nodes added");
    Require(two.AddConnection(Link("A-B", "A", "B")).IsValid() &&
        two.AddConnection(Link("B-A", "B", "A")).IsValid(),
        "two-cycle connections added");
    Require(BuildExecutionPlan(two).error == PlanError::CycleDetected,
        "two-node cycle rejected");

    WorkflowGraph longCycle;
    for (auto node : {LoopNode("A"), LoopNode("B"), LoopNode("C")})
        Require(longCycle.AddNode(std::move(node)) == NodeAddError::None,
            "long-cycle node added");
    Require(longCycle.AddConnection(Link("A-B", "A", "B")).IsValid() &&
        longCycle.AddConnection(Link("B-C", "B", "C")).IsValid() &&
        longCycle.AddConnection(Link("C-A", "C", "A")).IsValid(),
        "long-cycle connections added");
    WorkflowRuntime cyclic(std::move(longCycle));
    const ExecutionResult cycleResult = cyclic.Execute();
    Require(cycleResult.error == ExecutionError::CycleDetected &&
        !cycleResult.cycleNodes.empty() && cycleResult.evaluatedNodes.empty(),
        "cycle fails before evaluation without recursion or crash");
    Require(cyclic.Execute(NodeId{"bad id"}).error == ExecutionError::InvalidRequest &&
        cyclic.Execute(NodeId{"missing"}).error == ExecutionError::InvalidRequest,
        "malformed and missing targeted requests fail safely");

    WorkflowGraph acyclic;
    Require(acyclic.AddNode(SourceNode("A")) == NodeAddError::None &&
        acyclic.AddNode(UnaryNode("B")) == NodeAddError::None,
        "acyclic recovery graph created");
    Require(acyclic.ValidateConnection(Link("invalid", "missing", "B")).error ==
        ConnectionError::MissingSourceNode,
        "invalid connection is rejected without mutating graph");
    Require(acyclic.AddConnection(Link("A-B", "A", "B")).IsValid() &&
        BuildExecutionPlan(acyclic).IsValid(),
        "acyclic graph remains executable after rejected connection");
}

void TestPropagationBranchMergeAndTargetedExecution()
{
    WorkflowGraph graph;
    for (auto node : {SourceNode("A"), UnaryNode("B"),
        UnaryNode("C"), UnaryNode("D")})
        Require(graph.AddNode(std::move(node)) == NodeAddError::None,
            "propagation node added");
    Require(graph.AddConnection(Link("A-B", "A", "B")).IsValid() &&
        graph.AddConnection(Link("B-C", "B", "C")).IsValid() &&
        graph.AddConnection(Link("B-D", "B", "D")).IsValid(),
        "propagation branch connected");
    WorkflowRuntime runtime(std::move(graph));
    auto a = std::make_shared<ScalarState>(); a->value = 3.0;
    auto b = std::make_shared<ScalarState>();
    auto c = std::make_shared<ScalarState>();
    auto d = std::make_shared<ScalarState>();
    RegisterSource(runtime, "A", a);
    RegisterUnary(runtime, "B", 2.0, 1.0, b);
    RegisterUnary(runtime, "C", 1.0, 10.0, c);
    RegisterUnary(runtime, "D", 3.0, 0.0, d);
    const ExecutionResult result = runtime.Execute();
    Require(result.IsSuccess() && OutputScalar(runtime, "B") == 7.0 &&
        OutputScalar(runtime, "C") == 17.0 && OutputScalar(runtime, "D") == 21.0,
        "source value propagates through chain and branch deterministically");
    Require(a->evaluations == 1 && b->evaluations == 1,
        "shared upstream evaluates once per generation");
    Require(runtime.Execute().IsSuccess() && a->evaluations == 1 &&
        b->evaluations == 1 && c->evaluations == 1 && d->evaluations == 1,
        "clean cached nodes do not recompute");

    WorkflowGraph targetedGraph;
    for (auto node : {SourceNode("A"), UnaryNode("B"),
        SourceNode("X"), UnaryNode("Y")})
        Require(targetedGraph.AddNode(std::move(node)) == NodeAddError::None,
            "targeted node added");
    Require(targetedGraph.AddConnection(Link("A-B", "A", "B")).IsValid() &&
        targetedGraph.AddConnection(Link("X-Y", "X", "Y")).IsValid(),
        "targeted branches connected");
    WorkflowRuntime targeted(std::move(targetedGraph));
    auto ta = std::make_shared<ScalarState>(); ta->value = 2.0;
    auto tb = std::make_shared<ScalarState>();
    auto tx = std::make_shared<ScalarState>(); tx->value = 99.0;
    auto ty = std::make_shared<ScalarState>();
    RegisterSource(targeted, "A", ta); RegisterUnary(targeted, "B", 2, 0, tb);
    RegisterSource(targeted, "X", tx); RegisterUnary(targeted, "Y", 1, 0, ty);
    const auto targetResult = targeted.Execute(NodeId{"B"});
    Require(targetResult.IsSuccess() && targetResult.evaluatedNodes ==
        std::vector<NodeId>{NodeId{"A"}, NodeId{"B"}} &&
        ta->evaluations == 1 && tb->evaluations == 1 &&
        tx->evaluations == 0 && ty->evaluations == 0,
        "targeted execution evaluates only the upstream dependency closure");
}

void TestMultipleInputsRequiredOptionalAndOrdering()
{
    WorkflowGraph distinctGraph;
    Require(distinctGraph.AddNode(SourceNode("A")) == NodeAddError::None &&
        distinctGraph.AddNode(SourceNode("B")) == NodeAddError::None &&
        distinctGraph.AddNode(TwoInputNode("C")) == NodeAddError::None,
        "distinct-input graph nodes added");
    Require(distinctGraph.AddConnection(Link("A-C", "A", "C", "a")).IsValid() &&
        distinctGraph.AddConnection(Link("B-C", "B", "C", "b")).IsValid(),
        "both distinct required inputs connected");
    WorkflowRuntime distinct(std::move(distinctGraph));
    auto distinctA = std::make_shared<ScalarState>(); distinctA->value = 4.0;
    auto distinctB = std::make_shared<ScalarState>(); distinctB->value = 6.0;
    auto distinctC = std::make_shared<ScalarState>();
    RegisterSource(distinct, "A", distinctA); RegisterSource(distinct, "B", distinctB);
    Require(distinct.RegisterEvaluator(NodeId{"C"},
        std::make_shared<SumScalarEvaluator>(distinctC)),
        "distinct-input merge evaluator registered");
    Require(distinct.Execute().IsSuccess() && OutputScalar(distinct, "C") == 10.0,
        "multi-input node receives both distinct inputs before evaluation");

    WorkflowGraph graph;
    Require(graph.AddNode(SourceNode("A")) == NodeAddError::None &&
        graph.AddNode(SourceNode("B")) == NodeAddError::None &&
        graph.AddNode(MultiInputNode("C")) == NodeAddError::None,
        "multi-input graph nodes added");
    Require(graph.AddConnection(Link("connection.2", "A", "C", "values")).IsValid() &&
        graph.AddConnection(Link("connection.1", "B", "C", "values")).IsValid(),
        "multi-input connections added out of lexical insertion order");
    WorkflowRuntime runtime(std::move(graph));
    auto a = std::make_shared<ScalarState>(); a->value = 1.0;
    auto b = std::make_shared<ScalarState>(); b->value = 2.0;
    auto c = std::make_shared<ScalarState>();
    auto observed = std::make_shared<std::vector<double>>();
    RegisterSource(runtime, "A", a); RegisterSource(runtime, "B", b);
    Require(runtime.RegisterEvaluator(NodeId{"C"},
        std::make_shared<SumScalarEvaluator>(c, observed)),
        "merge evaluator registered");
    Require(runtime.Execute().IsSuccess() && OutputScalar(runtime, "C") == 3.0 &&
        *observed == std::vector<double>{2.0, 1.0},
        "multiple input values arrive in stable ConnectionId order");

    WorkflowGraph requiredGraph;
    Require(requiredGraph.AddNode(UnaryNode("Required")) == NodeAddError::None,
        "required-input node added");
    WorkflowRuntime required(std::move(requiredGraph));
    auto requiredState = std::make_shared<ScalarState>();
    RegisterUnary(required, "Required", 1, 0, requiredState);
    const auto requiredResult = required.Execute();
    Require(requiredResult.error == ExecutionError::NodeFailure &&
        required.Status(NodeId{"Required"})->failure ==
            NodeFailure::MissingRequiredInput && requiredState->evaluations == 0,
        "missing required input prevents evaluator execution");

    WorkflowGraph optionalGraph;
    Require(optionalGraph.AddNode(UnaryNode("Optional", false)) == NodeAddError::None,
        "optional-input node added");
    WorkflowRuntime optional(std::move(optionalGraph));
    auto optionalState = std::make_shared<ScalarState>();
    Require(optional.RegisterEvaluator(NodeId{"Optional"},
        std::make_shared<OptionalScalarEvaluator>(optionalState)),
        "optional evaluator registered");
    Require(optional.Execute().IsSuccess() &&
        OutputScalar(optional, "Optional") == 7.0,
        "optional missing input is passed as an empty value list");
}

void TestDirtyCacheConnectionAndMetadataPolicies()
{
    WorkflowGraph graph;
    for (auto node : {SourceNode("A"), UnaryNode("B"), UnaryNode("C"),
        SourceNode("X"), UnaryNode("Y")})
        Require(graph.AddNode(std::move(node)) == NodeAddError::None,
            "dirty graph node added");
    Require(graph.AddConnection(Link("A-B", "A", "B")).IsValid() &&
        graph.AddConnection(Link("B-C", "B", "C")).IsValid() &&
        graph.AddConnection(Link("X-Y", "X", "Y")).IsValid(),
        "dirty graph connected");
    WorkflowRuntime runtime(std::move(graph));
    auto a = std::make_shared<ScalarState>(); a->value = 1;
    auto b = std::make_shared<ScalarState>();
    auto c = std::make_shared<ScalarState>();
    auto x = std::make_shared<ScalarState>(); x->value = 10;
    auto y = std::make_shared<ScalarState>();
    RegisterSource(runtime, "A", a); RegisterUnary(runtime, "B", 2, 0, b);
    RegisterUnary(runtime, "C", 2, 0, c); RegisterSource(runtime, "X", x);
    RegisterUnary(runtime, "Y", 2, 0, y);
    Require(runtime.Execute().IsSuccess(), "initial dirty graph executes");
    a->value = 3;
    Require(runtime.MarkNodeDirty(NodeId{"A"}), "execution state change marks source dirty");
    Require(runtime.Status(NodeId{"A"})->state == NodeExecutionState::Dirty &&
        runtime.Status(NodeId{"B"})->state == NodeExecutionState::Dirty &&
        runtime.Status(NodeId{"C"})->state == NodeExecutionState::Dirty &&
        runtime.Status(NodeId{"X"})->state == NodeExecutionState::Succeeded &&
        runtime.Status(NodeId{"Y"})->state == NodeExecutionState::Succeeded,
        "dirty propagation reaches downstream but not disconnected sibling branch");
    Require(runtime.Execute().IsSuccess() && OutputScalar(runtime, "C") == 12 &&
        a->evaluations == 2 && b->evaluations == 2 && c->evaluations == 2 &&
        x->evaluations == 1 && y->evaluations == 1,
        "dirty nodes recompute, clear dirty on success, and clean branch reuses cache");

    Require(runtime.SetNodeName(NodeId{"A"}, "Renamed Source") &&
        runtime.SetNodeLabel(NodeId{"A"}, "Data") && runtime.Execute().IsSuccess() &&
        a->evaluations == 2 && b->evaluations == 2,
        "Name and Label changes do not dirty execution cache");

    Require(runtime.RemoveConnection(ConnectionId{"A-B"}),
        "connection removal succeeds");
    Require(runtime.Status(NodeId{"A"})->state == NodeExecutionState::Succeeded &&
        runtime.Status(NodeId{"B"})->state == NodeExecutionState::Dirty &&
        runtime.Status(NodeId{"C"})->state == NodeExecutionState::Dirty &&
        runtime.Status(NodeId{"X"})->state == NodeExecutionState::Succeeded,
        "connection removal dirties target closure only");
    const auto removedResult = runtime.Execute();
    Require(removedResult.error == ExecutionError::NodeFailure &&
        runtime.Status(NodeId{"B"})->failure == NodeFailure::MissingRequiredInput &&
        runtime.Status(NodeId{"C"})->state == NodeExecutionState::Blocked &&
        runtime.Output(NodeId{"C"}, PortId{"out"}) == nullptr,
        "connection change prevents stale downstream output reuse");
}

void TestResourceIndependenceAndFailurePropagation()
{
    WorkflowGraph graph;
    for (auto node : {SourceNode("Rain", "rainfall"), UnaryNode("RainMean"),
        SourceNode("Temp", "temperature"), UnaryNode("TempMean")})
        Require(graph.AddNode(std::move(node)) == NodeAddError::None,
            "resource graph node added");
    Require(graph.AddConnection(Link("rain-mean", "Rain", "RainMean")).IsValid() &&
        graph.AddConnection(Link("temp-mean", "Temp", "TempMean")).IsValid(),
        "resource branches connected");
    WorkflowRuntime runtime(std::move(graph));
    auto rain = std::make_shared<ScalarState>(); rain->value = 5;
    auto rainMean = std::make_shared<ScalarState>();
    auto temp = std::make_shared<ScalarState>(); temp->value = 20;
    auto tempMean = std::make_shared<ScalarState>();
    RegisterSource(runtime, "Rain", rain);
    RegisterUnary(runtime, "RainMean", 1, 0, rainMean);
    RegisterSource(runtime, "Temp", temp);
    RegisterUnary(runtime, "TempMean", 1, 0, tempMean);
    Require(runtime.Execute().IsSuccess(), "resource branches initially execute");
    Require(runtime.SetNodeName(NodeId{"Rain"}, "Renamed Rainfall") &&
        runtime.MarkResourceDirty(ResourceId{"rainfall"}) == 1,
        "stable ResourceId remains dirty authority after rename");
    Require(runtime.Status(NodeId{"Rain"})->state == NodeExecutionState::Dirty &&
        runtime.Status(NodeId{"RainMean"})->state == NodeExecutionState::Dirty &&
        runtime.Status(NodeId{"Temp"})->state == NodeExecutionState::Succeeded &&
        runtime.Status(NodeId{"TempMean"})->state == NodeExecutionState::Succeeded,
        "rainfall invalidation does not collapse temperature resource branch");
    Require(runtime.Execute().IsSuccess() && rain->evaluations == 2 &&
        rainMean->evaluations == 2 && temp->evaluations == 1 &&
        tempMean->evaluations == 1,
        "resource-independent cache reuse is deterministic");

    rain->fail = true;
    Require(runtime.MarkNodeDirty(NodeId{"Rain"}), "failing source marked dirty");
    const auto failure = runtime.Execute();
    Require(failure.error == ExecutionError::NodeFailure &&
        runtime.Status(NodeId{"Rain"})->state == NodeExecutionState::Failed &&
        runtime.Status(NodeId{"RainMean"})->state == NodeExecutionState::Blocked &&
        runtime.Output(NodeId{"RainMean"}, PortId{"out"}) == nullptr &&
        runtime.Status(NodeId{"TempMean"})->state == NodeExecutionState::Succeeded &&
        tempMean->evaluations == 1,
        "evaluator failure clears stale output, blocks dependents, and preserves unrelated branch");
}

void TestConnectionAdditionAndGeneration()
{
    WorkflowGraph graph;
    Require(graph.AddNode(SourceNode("A")) == NodeAddError::None &&
        graph.AddNode(UnaryNode("B", false)) == NodeAddError::None &&
        graph.AddNode(UnaryNode("C")) == NodeAddError::None,
        "connection-add graph nodes added");
    Require(graph.AddConnection(Link("B-C", "B", "C")).IsValid(),
        "connection-add downstream connected");
    WorkflowRuntime runtime(std::move(graph));
    auto a = std::make_shared<ScalarState>(); a->value = 4;
    auto b = std::make_shared<ScalarState>();
    auto c = std::make_shared<ScalarState>();
    RegisterSource(runtime, "A", a);
    Require(runtime.RegisterEvaluator(NodeId{"B"},
        std::make_shared<OptionalScalarEvaluator>(b)),
        "optional middle evaluator registered");
    RegisterUnary(runtime, "C", 1, 0, c);
    const auto first = runtime.Execute();
    Require(first.IsSuccess() && OutputScalar(runtime, "C") == 7,
        "optional path executes before connection addition");
    Require(runtime.AddConnection(Link("A-B", "A", "B")).IsValid(),
        "incoming connection addition succeeds");
    Require(runtime.Status(NodeId{"A"})->state == NodeExecutionState::Succeeded &&
        runtime.Status(NodeId{"B"})->state == NodeExecutionState::Dirty &&
        runtime.Status(NodeId{"C"})->state == NodeExecutionState::Dirty,
        "connection addition dirties affected target closure only");
    const auto second = runtime.Execute();
    Require(second.IsSuccess() && OutputScalar(runtime, "C") == 4 &&
        a->evaluations == 1 && b->evaluations == 2 && c->evaluations == 2 &&
        second.generation > first.generation &&
        runtime.Generation() == second.generation,
        "new topology reuses clean upstream and advances monotonic generation");
}

void TestImmutableValueSnapshots()
{
    DataModel::DataSeries source{{{0.0, 10.0}, {1.0, 20.0}}};
    auto value = RuntimeValue::Series(source);
    Require(value && value->AsSeries(), "valid existing DataSeries becomes runtime value");
    const RuntimeValue branchCopy = *value;
    source.points[0].y = 999.0;
    Require(value->AsSeries()->points[0].y == 10.0 &&
        branchCopy.AsSeries() == value->AsSeries(),
        "runtime value snapshots isolate source mutation and share only const payloads");
}
}

int main()
{
    TestDependencyPlansAndDeterminism();
    TestCycleDetectionAndSafeInvalidRequests();
    TestPropagationBranchMergeAndTargetedExecution();
    TestMultipleInputsRequiredOptionalAndOrdering();
    TestDirtyCacheConnectionAndMetadataPolicies();
    TestResourceIndependenceAndFailurePropagation();
    TestConnectionAdditionAndGeneration();
    TestImmutableValueSnapshots();
    std::cout << "Workflow execution tests passed\n";
    return EXIT_SUCCESS;
}
