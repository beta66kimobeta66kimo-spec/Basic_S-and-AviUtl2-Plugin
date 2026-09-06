#include "Workflow/MatrixWorkflowNode.h"

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <memory>
#include <string>
#include <utility>
#include <vector>

using namespace Workflow;
using namespace MatrixOperations;

namespace
{

void Require(bool condition, const std::string& message)
{
    if (!condition)
    {
        std::cerr << "FAILED: " << message << '\n';
        std::exit(1);
    }
}

MatrixData M(std::size_t rows, std::size_t columns,
    std::initializer_list<double> values)
{
    return MatrixData(rows, columns, std::vector<double>(values));
}

void RequireMatrix(const MatrixData* actual, std::size_t rows,
    std::size_t columns, std::initializer_list<double> expected,
    const std::string& message)
{
    Require(actual && actual->Rows() == rows && actual->Columns() == columns,
        message + " dimensions");
    Require(actual->Values().size() == expected.size(), message + " size");
    std::size_t index = 0;
    for (double value : expected)
        Require(std::abs(actual->Values()[index++] - value) < 1e-10,
            message + " values");
}

struct MatrixSourceState
{
    MatrixData value;
    std::uint64_t evaluations = 0;
    bool fail = false;
};

class MatrixSourceEvaluator final : public INodeEvaluator
{
public:
    explicit MatrixSourceEvaluator(std::shared_ptr<MatrixSourceState> state)
        : state_(std::move(state)) {}

    NodeEvaluationResult Evaluate(const NodeEvaluationContext&) const override
    {
        ++state_->evaluations;
        if (state_->fail)
            return NodeEvaluationResult::Failure(
                EvaluationError::EvaluatorRejected, "source failed");
        auto value = RuntimeValue::Matrix(state_->value);
        if (!value)
            return NodeEvaluationResult::Failure(
                EvaluationError::EvaluatorRejected, "invalid matrix source");
        NodeOutputs outputs;
        outputs.emplace(PortId{"matrix.out"}, std::move(*value));
        return NodeEvaluationResult::Success(std::move(outputs));
    }

private:
    std::shared_ptr<MatrixSourceState> state_;
};

WorkflowNode MatrixSourceNode(const std::string& id)
{
    const NodeId nodeId{id};
    WorkflowNode node(nodeId, "matrix-source", "Matrix Source", id);
    Require(node.AddPort({PortId{"matrix.out"}, nodeId,
        PortDirection::Output, ValueType::Matrix, false,
        ConnectionCardinality::Multiple}), "source output port");
    return node;
}

std::shared_ptr<MatrixSourceState> AddSource(WorkflowRuntime& runtime,
    const std::string& id, MatrixData value)
{
    auto state = std::make_shared<MatrixSourceState>();
    state->value = std::move(value);
    Require(runtime.AddNode(MatrixSourceNode(id)) == NodeAddError::None,
        "matrix source registered");
    Require(runtime.RegisterEvaluator(NodeId{id},
        std::make_shared<MatrixSourceEvaluator>(state)),
        "matrix source evaluator registered");
    return state;
}

WorkflowConnection Link(const std::string& id, const std::string& source,
    const std::string& target, const PortId& targetPort)
{
    return {ConnectionId{id}, NodeId{source}, PortId{"matrix.out"},
        NodeId{target}, targetPort};
}

const MatrixData* Output(const WorkflowRuntime& runtime, const std::string& node)
{
    const RuntimeValue* value = runtime.Output(NodeId{node}, kMatrixOutputPortId);
    return value ? value->AsMatrix() : nullptr;
}

void RegisterMatrix(WorkflowRuntime& runtime, WorkflowInstanceStore& store,
    const std::string& id)
{
    Require(RegisterMatrixWorkflowNode(runtime, store, NodeId{id},
        ResourceId{"resource." + id}, "Matrix", id), "matrix node registered");
}

void ConnectMultiply(WorkflowRuntime& runtime, const std::string& a,
    const std::string& b, const std::string& matrix,
    const std::string& prefix)
{
    Require(runtime.AddConnection(Link(prefix + ".a", a, matrix,
        kMatrixInputAPortId)).IsValid(), "A connection accepted");
    Require(runtime.AddConnection(Link(prefix + ".b", b, matrix,
        kMatrixInputBPortId)).IsValid(), "B connection accepted");
}

void TestFactoryAndInstanceLifecycle()
{
    WorkflowRuntime runtime;
    WorkflowInstanceStore store;
    RegisterMatrix(runtime, store, "matrix.one");
    const WorkflowNode* node = runtime.Graph().FindNode(NodeId{"matrix.one"});
    Require(node && ResolveNodeKind(node->TypeIdentity()) == NodeKind::Matrix &&
        node->Id() == NodeId{"matrix.one"}, "factory creates stable Matrix kind");
    const PortDescriptor* a = node->FindPort(kMatrixInputAPortId);
    const PortDescriptor* b = node->FindPort(kMatrixInputBPortId);
    const PortDescriptor* out = node->FindPort(kMatrixOutputPortId);
    Require(a && a->required && a->type == ValueType::Matrix &&
        b && !b->required && b->type == ValueType::Matrix &&
        out && out->direction == PortDirection::Output &&
        out->type == ValueType::Matrix, "factory creates semantic A/B/output ports");
    Require(node->Data() && node->Data()->type == ValueType::Matrix &&
        store.FindMatrix(NodeId{"matrix.one"}) && store.MatrixCount() == 1 &&
        store.FindMatrix(NodeId{"matrix.one"})->history.CurrentStep().validation.code ==
            MatrixValidationCode::MissingA, "safe Matrix state registered");
    Require(RemoveMatrixWorkflowNode(runtime, store, NodeId{"matrix.one"}) &&
        !runtime.Graph().FindNode(NodeId{"matrix.one"}) &&
        !store.FindMatrix(NodeId{"matrix.one"}) && store.MatrixCount() == 0,
        "delete removes graph and instance state");
}

void TestEvaluationCacheAndFailures()
{
    WorkflowRuntime runtime;
    WorkflowInstanceStore store;
    auto a = AddSource(runtime, "A", M(2, 3, {1, 2, 3, 4, 5, 6}));
    auto b = AddSource(runtime, "B", M(3, 2, {1, 2, 3, 4, 5, 6}));
    RegisterMatrix(runtime, store, "M");
    ConnectMultiply(runtime, "A", "B", "M", "multiply");
    Require(runtime.Execute().IsSuccess(), "valid rectangular multiply executes");
    RequireMatrix(Output(runtime, "M"), 2, 2, {22, 28, 49, 64},
        "runtime output uses Gate A result");
    const RuntimeValue outputSnapshot = *runtime.Output(NodeId{"M"},
        kMatrixOutputPortId);
    const auto firstCount = runtime.Status(NodeId{"M"})->evaluationCount;
    Require(runtime.Execute().IsSuccess() &&
        runtime.Status(NodeId{"M"})->evaluationCount == firstCount &&
        a->evaluations == 1 && b->evaluations == 1,
        "clean execution reuses Matrix cache");

    MatrixNodeController controller(NodeId{"M"}, store, runtime);
    Require(controller.MoveRow(MatrixOperand::A, 1, 0),
        "operation state edit accepted");
    Require(runtime.Status(NodeId{"M"})->state == NodeExecutionState::Dirty &&
        runtime.Execute().IsSuccess() &&
        runtime.Status(NodeId{"M"})->evaluationCount == firstCount + 1,
        "operation edit dirties and recomputes");
    RequireMatrix(Output(runtime, "M"), 2, 2, {49, 64, 22, 28},
        "reordered A changes output");
    RequireMatrix(outputSnapshot.AsMatrix(), 2, 2, {22, 28, 49, 64},
        "old runtime output remains immutable");

    b->value = M(4, 1, {1, 2, 3, 4});
    Require(runtime.MarkNodeDirty(NodeId{"B"}), "invalid B dirtied");
    Require(!runtime.Execute().IsSuccess() && !Output(runtime, "M") &&
        runtime.Status(NodeId{"M"})->state == NodeExecutionState::Failed &&
        runtime.Status(NodeId{"M"})->message.find("A columns (3)") !=
            std::string::npos, "dimension failure is detailed and clears output");

    b->value = M(3, 1, {1, 2,
        (std::numeric_limits<double>::quiet_NaN)()});
    Require(runtime.MarkNodeDirty(NodeId{"B"}), "non-finite B dirtied");
    Require(!runtime.Execute().IsSuccess() &&
        store.FindMatrix(NodeId{"M"})->history.CurrentStep().validation.code ==
            MatrixValidationCode::NonFiniteInput,
        "non-finite Gate A validation reaches runtime failure");
}

void TestMissingAndTwoInputIdentity()
{
    WorkflowRuntime runtime;
    WorkflowInstanceStore store;
    AddSource(runtime, "A", M(1, 2, {1, 10}));
    AddSource(runtime, "B", M(2, 1, {2, 3}));
    RegisterMatrix(runtime, store, "M");
    Require(!runtime.Execute().IsSuccess() &&
        runtime.Status(NodeId{"M"})->failure == NodeFailure::MissingRequiredInput,
        "missing required A fails before evaluation");
    Require(runtime.AddConnection(Link("late.a", "A", "M",
        kMatrixInputAPortId)).IsValid(), "A connected");
    Require(!runtime.Execute().IsSuccess() &&
        runtime.Status(NodeId{"M"})->message.find("input B") != std::string::npos,
        "missing Multiply B fails explicitly");
    // Connect in reverse semantic/creation order. Port identity, not connection
    // ordering, remains authoritative.
    Require(runtime.AddConnection(Link("early.b", "B", "M",
        kMatrixInputBPortId)).IsValid(), "B connected out of order");
    Require(runtime.Execute().IsSuccess(), "two-source multiply executes");
    RequireMatrix(Output(runtime, "M"), 1, 1, {32},
        "A and B never swap by connection order");
}

void TestRewireAndDisconnect()
{
    WorkflowRuntime runtime;
    WorkflowInstanceStore store;
    AddSource(runtime, "A", M(1, 2, {1, 2}));
    AddSource(runtime, "C", M(1, 2, {10, 20}));
    AddSource(runtime, "E", M(1, 2, {10, 20}));
    AddSource(runtime, "B", M(2, 1, {3, 4}));
    AddSource(runtime, "D", M(2, 1, {5, 6}));
    RegisterMatrix(runtime, store, "M");
    ConnectMultiply(runtime, "A", "B", "M", "initial");
    Require(runtime.Execute().IsSuccess(), "initial wiring executes");
    RequireMatrix(Output(runtime, "M"), 1, 1, {11}, "initial wiring result");

    Require(runtime.RemoveConnection(ConnectionId{"initial.a"}) &&
        runtime.AddConnection(Link("rewire.a", "C", "M",
            kMatrixInputAPortId)).IsValid() && runtime.Execute().IsSuccess(),
        "A rewires safely");
    RequireMatrix(Output(runtime, "M"), 1, 1, {110}, "rewired A result");
    MatrixNodeController controller(NodeId{"M"}, store, runtime);
    Require(controller.Apply() &&
        store.FindMatrix(NodeId{"M"})->history.StepCount() == 2,
        "history exists before same-value source rewire");
    Require(runtime.RemoveConnection(ConnectionId{"rewire.a"}) &&
        runtime.AddConnection(Link("same-value.a", "E", "M",
            kMatrixInputAPortId)).IsValid() && runtime.Execute().IsSuccess() &&
        store.FindMatrix(NodeId{"M"})->history.StepCount() == 1,
        "stable source identity change rebases even when values are equal");
    Require(runtime.RemoveConnection(ConnectionId{"initial.b"}) &&
        runtime.AddConnection(Link("rewire.b", "D", "M",
            kMatrixInputBPortId)).IsValid() && runtime.Execute().IsSuccess(),
        "B rewires safely");
    RequireMatrix(Output(runtime, "M"), 1, 1, {170}, "rewired B result");

    Require(runtime.RemoveConnection(ConnectionId{"rewire.b"}), "B disconnects");
    Require(!runtime.Execute().IsSuccess() && !Output(runtime, "M"),
        "disconnect B clears stale output");
    Require(runtime.RemoveConnection(ConnectionId{"same-value.a"}), "A disconnects");
    Require(!runtime.Execute().IsSuccess() && !Output(runtime, "M") &&
        runtime.Status(NodeId{"M"})->failure == NodeFailure::MissingRequiredInput,
        "disconnect A reports required input failure");
}

void TestLocalBPrecedenceAndDirtying()
{
    WorkflowRuntime runtime;
    WorkflowInstanceStore store;
    AddSource(runtime, "A", M(1, 2, {1, 10}));
    AddSource(runtime, "ConnectedB", M(2, 1, {5, 6}));
    RegisterMatrix(runtime, store, "M");
    Require(runtime.AddConnection(Link("local.a", "A", "M",
        kMatrixInputAPortId)).IsValid(), "local-B A connected");
    MatrixNodeController controller(NodeId{"M"}, store, runtime);
    Require(controller.SetLocalB(M(2, 1, {2, 3})) &&
        runtime.Execute().IsSuccess(), "local B supplies unconnected B input");
    RequireMatrix(Output(runtime, "M"), 1, 1, {32}, "local B result");
    Require(controller.MoveRow(MatrixOperand::B, 1, 0) &&
        runtime.Status(NodeId{"M"})->state == NodeExecutionState::Dirty &&
        runtime.Execute().IsSuccess(), "local B reorder dirties execution");
    RequireMatrix(Output(runtime, "M"), 1, 1, {23},
        "local B reorder changes result");

    Require(runtime.AddConnection(Link("local.connected.b", "ConnectedB", "M",
        kMatrixInputBPortId)).IsValid() && runtime.Execute().IsSuccess(),
        "connected B overrides local B");
    RequireMatrix(Output(runtime, "M"), 1, 1, {65}, "connected B result");
    Require(!controller.MoveRow(MatrixOperand::B, 1, 0),
        "connected authoritative B rejects local reorder");
    Require(runtime.RemoveConnection(ConnectionId{"local.connected.b"}) &&
        runtime.Execute().IsSuccess(), "disconnect restores local B");
    RequireMatrix(Output(runtime, "M"), 1, 1, {23},
        "local B remains separate fallback state");
}

void TestBranchingAndMultiInstance()
{
    WorkflowRuntime runtime;
    WorkflowInstanceStore store;
    auto source = AddSource(runtime, "S", M(2, 2, {1, 2, 3, 4}));
    AddSource(runtime, "I", M(2, 2, {1, 0, 0, 1}));
    RegisterMatrix(runtime, store, "MA");
    RegisterMatrix(runtime, store, "MB");
    ConnectMultiply(runtime, "S", "I", "MA", "branch.a");
    ConnectMultiply(runtime, "S", "I", "MB", "branch.b");
    Require(runtime.Execute().IsSuccess() && source->evaluations == 1,
        "shared source evaluates once for branching consumers");
    RequireMatrix(Output(runtime, "MA"), 2, 2, {1, 2, 3, 4}, "branch A input");
    RequireMatrix(Output(runtime, "MB"), 2, 2, {1, 2, 3, 4}, "branch B input");

    MatrixNodeController a(NodeId{"MA"}, store, runtime);
    MatrixNodeController b(NodeId{"MB"}, store, runtime);
    Require(a.MoveRow(MatrixOperand::A, 1, 0) && runtime.Execute().IsSuccess(),
        "branch A edit executes");
    RequireMatrix(Output(runtime, "MA"), 2, 2, {3, 4, 1, 2},
        "branch A independently reordered");
    RequireMatrix(Output(runtime, "MB"), 2, 2, {1, 2, 3, 4},
        "branch B remains unchanged");
    Require(a.Apply(), "history A applies");
    Require(store.FindMatrix(NodeId{"MA"})->history.StepCount() == 2 &&
        store.FindMatrix(NodeId{"MB"})->history.StepCount() == 1,
        "histories are independent");
    Require(RemoveMatrixWorkflowNode(runtime, store, NodeId{"MA"}) &&
        store.FindMatrix(NodeId{"MB"}) && store.MatrixCount() == 1,
        "deleting A preserves B");
    (void)b;
}

void TestChainTargetAndRebase()
{
    WorkflowRuntime runtime;
    WorkflowInstanceStore store;
    auto source = AddSource(runtime, "S", M(1, 2, {1, 2}));
    AddSource(runtime, "B1", M(2, 2, {1, 0, 0, 2}));
    auto b2 = AddSource(runtime, "B2", M(2, 1, {3, 4}));
    auto unrelated = AddSource(runtime, "X", M(1, 1, {99}));
    RegisterMatrix(runtime, store, "M1");
    RegisterMatrix(runtime, store, "M2");
    ConnectMultiply(runtime, "S", "B1", "M1", "chain.one");
    Require(runtime.AddConnection(Link("chain.two.a", "M1", "M2",
        kMatrixInputAPortId)).IsValid() &&
        runtime.AddConnection(Link("chain.two.b", "B2", "M2",
            kMatrixInputBPortId)).IsValid(), "Matrix chain connected");
    const auto targeted = runtime.Execute(NodeId{"M2"});
    Require(targeted.IsSuccess() && unrelated->evaluations == 0,
        "targeted execution evaluates only Matrix dependency closure");
    RequireMatrix(Output(runtime, "M2"), 1, 1, {19}, "chained result");

    MatrixNodeController controller(NodeId{"M1"}, store, runtime);
    Require(controller.Apply(), "M1 history applied before source change");
    Require(store.FindMatrix(NodeId{"M1"})->history.StepCount() == 2,
        "M1 has committed history");
    source->value = M(1, 2, {10, 20});
    Require(runtime.MarkNodeDirty(NodeId{"S"}) &&
        runtime.Status(NodeId{"M1"})->state == NodeExecutionState::Dirty &&
        runtime.Status(NodeId{"M2"})->state == NodeExecutionState::Dirty,
        "source change dirties Matrix chain");
    Require(runtime.Execute(NodeId{"M2"}).IsSuccess(),
        "rebased Matrix chain executes");
    Require(store.FindMatrix(NodeId{"M1"})->history.StepCount() == 1 &&
        store.FindMatrix(NodeId{"M1"})->history.CurrentIndex() == 0,
        "changed upstream A strictly rebases history");
    RequireMatrix(Output(runtime, "M2"), 1, 1, {190},
        "rebased chain has no stale result");
    Require(b2->evaluations == 1, "clean B source remains cached");
}

void TestEditorMutationDirtyAndNavigation()
{
    WorkflowRuntime runtime;
    WorkflowInstanceStore store;
    AddSource(runtime, "A", M(2, 2, {1, 2, 3, 4}));
    AddSource(runtime, "B", M(2, 2, {1, 0, 0, 2}));
    RegisterMatrix(runtime, store, "M");
    ConnectMultiply(runtime, "A", "B", "M", "edit");
    Require(runtime.Execute().IsSuccess(), "edit fixture executes");
    MatrixNodeController controller(NodeId{"M"}, store, runtime);

    Require(controller.MoveColumn(MatrixOperand::A, 1, 0) &&
        runtime.Status(NodeId{"M"})->state == NodeExecutionState::Dirty,
        "MoveColumn marks execution dirty");
    Require(runtime.Execute().IsSuccess(), "column edit recomputes");
    Require(controller.Apply() &&
        runtime.Status(NodeId{"M"})->state == NodeExecutionState::Dirty,
        "Apply marks execution dirty");
    Require(runtime.Execute().IsSuccess(),
        "connected B is reprojected after Apply without implicit Apply");
    const MatrixData stepOneResult = *Output(runtime, "M");
    const auto latestApplied =
        store.FindMatrix(NodeId{"M"})->history.LatestAppliedMatrix();
    RequireMatrix(latestApplied ? &*latestApplied : nullptr,
        2, 2, {2, 2, 4, 6},
        "LatestAppliedMatrix remains the committed editor/history value");
    RequireMatrix(&stepOneResult, 2, 2, {2, 4, 4, 12},
        "runtime output is CurrentResult rather than LatestAppliedMatrix");
    Require(controller.Previous() && runtime.Execute().IsSuccess(),
        "Previous marks dirty and changes current output");
    Require(controller.Next() && runtime.Execute().IsSuccess(),
        "Next marks dirty and restores current output");
    Require(Output(runtime, "M")->Values() == stepOneResult.Values(),
        "Next restores deterministic Step output");

    const auto evaluations = runtime.Status(NodeId{"M"})->evaluationCount;
    Require(runtime.SetNodeName(NodeId{"M"}, "Renamed Matrix") &&
        runtime.Execute().IsSuccess() &&
        runtime.Status(NodeId{"M"})->evaluationCount == evaluations,
        "rename is metadata-only and does not dirty execution");
}

void TestFailurePropagationAndRecovery()
{
    WorkflowRuntime runtime;
    WorkflowInstanceStore store;
    auto a = AddSource(runtime, "A", M(1, 2, {1, 2}));
    auto b = AddSource(runtime, "B", M(2, 1, {3, 4}));
    AddSource(runtime, "U", M(1, 1, {7}));
    RegisterMatrix(runtime, store, "M");
    RegisterMatrix(runtime, store, "Downstream");
    AddSource(runtime, "DB", M(1, 1, {2}));
    ConnectMultiply(runtime, "A", "B", "M", "failure.root");
    Require(runtime.AddConnection(Link("failure.down.a", "M", "Downstream",
        kMatrixInputAPortId)).IsValid() &&
        runtime.AddConnection(Link("failure.down.b", "DB", "Downstream",
            kMatrixInputBPortId)).IsValid(), "downstream Matrix connected");
    Require(runtime.Execute().IsSuccess(), "failure fixture initially succeeds");

    b->value = M(3, 1, {1, 2, 3});
    Require(runtime.MarkNodeDirty(NodeId{"B"}), "bad B dirtied");
    Require(!runtime.Execute().IsSuccess() && !Output(runtime, "M") &&
        runtime.Status(NodeId{"Downstream"})->state == NodeExecutionState::Blocked &&
        runtime.Status(NodeId{"U"})->state == NodeExecutionState::Succeeded,
        "failure clears stale output, blocks dependent, preserves unrelated branch");
    b->value = M(2, 1, {5, 6});
    Require(runtime.MarkNodeDirty(NodeId{"B"}) && runtime.Execute().IsSuccess(),
        "fixed inputs recover deterministically");
    RequireMatrix(Output(runtime, "M"), 1, 1, {17}, "recovered result");
    (void)a;
}

void TestActiveContextAndSnapshots()
{
    WorkflowRuntime runtime;
    WorkflowInstanceStore store;
    RegisterMatrix(runtime, store, "MA");
    RegisterMatrix(runtime, store, "MB");
    WorkflowEditorSession session(WorkflowId{"workflow.matrix"}, runtime.Graph());
    Require(session.SetActiveNode(NodeId{"MA"}).IsSuccess() &&
        session.Current().editorTarget == EditorTarget::Matrix &&
        store.ResolveActiveMatrix(session.Current()) ==
            store.FindMatrix(NodeId{"MA"}),
        "Active Context resolves Matrix A by NodeId");
    Require(session.SetActiveNode(NodeId{"MB"}).IsSuccess() &&
        store.ResolveActiveMatrix(session.Current()) ==
            store.FindMatrix(NodeId{"MB"}),
        "Active Context resolves independent Matrix B");
    const auto snapshot = store.SnapshotMatrix(NodeId{"MA"});
    Require(snapshot && snapshot->nodeId == NodeId{"MA"},
        "Matrix instance snapshot is a value copy");
}

} // namespace

int main()
{
    TestFactoryAndInstanceLifecycle();
    TestEvaluationCacheAndFailures();
    TestMissingAndTwoInputIdentity();
    TestRewireAndDisconnect();
    TestLocalBPrecedenceAndDirtying();
    TestBranchingAndMultiInstance();
    TestChainTargetAndRebase();
    TestEditorMutationDirtyAndNavigation();
    TestFailurePropagationAndRecovery();
    TestActiveContextAndSnapshots();
    std::cout << "MatrixWorkflowTests PASS\n";
    return 0;
}
