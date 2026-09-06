#include "Workflow/MatrixSourceWorkflowNode.h"
#include "Workflow/MatrixWorkflowNode.h"
#include "Workflow/WorkflowCanvasModel.h"

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <string>

namespace
{
using namespace Workflow;

void Require(bool condition, const char* message)
{
    if (condition) return;
    std::cerr << "FAILED: " << message << '\n';
    std::exit(1);
}

const MatrixData* Output(const WorkflowCanvasModel& model, const NodeId& node)
{
    const RuntimeValue* value = model.Runtime().Output(node, kMatrixOutputPortId);
    return value ? value->AsMatrix() : nullptr;
}

void RequireValues(const MatrixData* matrix,
    std::initializer_list<double> expected, const char* message)
{
    Require(matrix && matrix->ValueCount() == expected.size(), message);
    std::size_t index = 0;
    for (double value : expected)
        Require(std::abs(matrix->Values()[index++] - value) < 1e-10, message);
}

bool Connect(WorkflowCanvasModel& model, const NodeId& source,
    const NodeId& target, const PortId& input)
{
    return model.BeginConnectionDrag(source, kMatrixSourceOutputPortId) &&
        model.CompleteConnectionDrag(target, input).IsValid();
}

void TestProductionFactoriesAndExecution()
{
    WorkflowCanvasModel model(WorkflowId{"workflow.matrix.integration"});
    const auto a = model.CreateNode(WorkflowNodeFactoryKind::MatrixSource, {0, 0});
    const auto b = model.CreateNode(WorkflowNodeFactoryKind::MatrixSource, {0, 180});
    const auto operation = model.CreateNode(
        WorkflowNodeFactoryKind::MatrixOperation, {300, 80});
    Require(a && b && operation, "production Matrix factories create nodes");
    Require(model.Runtime().Graph().FindNode(*a)->TypeIdentity() == "matrix-source" &&
        model.Runtime().Graph().FindNode(*operation)->TypeIdentity() == "matrix",
        "source and operation remain distinct types");
    Require(model.InstanceStore().FindMatrixSource(*a) &&
        model.InstanceStore().FindMatrix(*operation),
        "source and operation own independent state");
    Require(Connect(model, *a, *operation, kMatrixInputAPortId) &&
        Connect(model, *b, *operation, kMatrixInputBPortId),
        "typed Matrix A/B connections accepted");
    Require(model.Runtime().Execute(*operation).IsSuccess(),
        "explicit targeted execution succeeds");
    RequireValues(Output(model, *operation), {1, 0, 0, 1},
        "identity sources multiply deterministically");
    Require(model.Runtime().Status(*operation)->state ==
        NodeExecutionState::Succeeded, "Succeeded status exposed");

    MatrixSourceController sourceA(*a, model.InstanceStore(), model.Runtime());
    Require(sourceA.SetCell(0, 0, 2) &&
        model.Runtime().Status(*operation)->state == NodeExecutionState::Dirty,
        "source edit dirties downstream operation");
    Require(model.Runtime().Execute(*operation).IsSuccess(),
        "dirty operation reruns explicitly");
    RequireValues(Output(model, *operation), {2, 0, 0, 1},
        "source revision reaches operation output");
}

void TestChainBranchLocalAndFailureRecovery()
{
    WorkflowCanvasModel model(WorkflowId{"workflow.matrix.chain"});
    const auto a = model.CreateNode(WorkflowNodeFactoryKind::MatrixSource, {0, 0});
    const auto b = model.CreateNode(WorkflowNodeFactoryKind::MatrixSource, {0, 160});
    const auto first = model.CreateNode(WorkflowNodeFactoryKind::MatrixOperation, {300, 0});
    const auto second = model.CreateNode(WorkflowNodeFactoryKind::MatrixOperation, {600, 0});
    const auto branch = model.CreateNode(WorkflowNodeFactoryKind::MatrixOperation, {600, 200});
    Require(a && b && first && second && branch, "chain fixtures created");
    Require(Connect(model, *a, *first, kMatrixInputAPortId) &&
        Connect(model, *b, *first, kMatrixInputBPortId) &&
        Connect(model, *first, *second, kMatrixInputAPortId) &&
        Connect(model, *b, *second, kMatrixInputBPortId) &&
        Connect(model, *first, *branch, kMatrixInputAPortId) &&
        Connect(model, *b, *branch, kMatrixInputBPortId),
        "matrix chain and branching connections accepted");
    Require(model.Runtime().Execute(*second).IsSuccess() &&
        model.Runtime().Execute(*branch).IsSuccess(),
        "chain and branch execute");
    Require(Output(model, *second) && Output(model, *branch),
        "branch consumers receive immutable matrix output");

    const auto bConnection = [&]() -> std::optional<ConnectionId>
    {
        for (const auto& [id, connection] : model.Runtime().Graph().Connections())
            if (connection.targetNodeId == *first &&
                connection.targetPortId == kMatrixInputBPortId) return id;
        return std::nullopt;
    }();
    Require(bConnection && model.Disconnect(*bConnection),
        "connected B disconnects safely");
    MatrixNodeController firstController(*first, model.InstanceStore(), model.Runtime());
    Require(firstController.SetLocalB(MatrixData(2, 2, {3, 0, 0, 3})) &&
        model.Runtime().Execute(*first).IsSuccess(),
        "local B becomes authority after disconnect");
    RequireValues(Output(model, *first), {3, 0, 0, 3},
        "local B output is deterministic");
    Require(Connect(model, *b, *first, kMatrixInputBPortId) &&
        model.Runtime().Execute(*first).IsSuccess(),
        "reconnected B takes precedence");
    const auto reconnected = [&]() -> std::optional<ConnectionId>
    {
        for (const auto& [id, connection] : model.Runtime().Graph().Connections())
            if (connection.targetNodeId == *first &&
                connection.targetPortId == kMatrixInputBPortId) return id;
        return std::nullopt;
    }();
    Require(reconnected && model.Disconnect(*reconnected) &&
        model.Runtime().Execute(*first).IsSuccess(),
        "disconnect restores preserved local B");
    RequireValues(Output(model, *first), {3, 0, 0, 3},
        "preserved local B restored");

    MatrixSourceController sourceA(*a, model.InstanceStore(), model.Runtime());
    Require(sourceA.Resize(2, 3) &&
        !model.Runtime().Execute(*first).IsSuccess() &&
        model.Runtime().Status(*first)->state == NodeExecutionState::Failed &&
        !Output(model, *first), "invalid dimensions fail without stale output");
    Require(sourceA.Resize(2, 2) && model.Runtime().Execute(*first).IsSuccess(),
        "dimension repair recovers");
}

void TestSourceMutationAndContextLifecycle()
{
    WorkflowCanvasModel model(WorkflowId{"workflow.matrix.lifecycle"});
    const auto source = model.CreateNode(WorkflowNodeFactoryKind::MatrixSource, {0, 0});
    const auto operation = model.CreateNode(WorkflowNodeFactoryKind::MatrixOperation, {300, 0});
    Require(source && operation, "lifecycle fixtures created");
    MatrixSourceController controller(*source, model.InstanceStore(), model.Runtime());
    Require(controller.Resize(2, 3) && controller.SetCell(0, 0, 1) &&
        controller.SetCell(0, 1, 2) && controller.SetCell(0, 2, 3) &&
        controller.SetCell(1, 0, 4) && controller.SetCell(1, 1, 5) &&
        controller.SetCell(1, 2, 6), "source grid edits supported");
    Require(controller.MoveRow(1, 0) && controller.MoveColumn(2, 0),
        "source row and column reorder supported");
    RequireValues(&controller.State()->matrix, {6, 4, 5, 3, 1, 2},
        "source reordering changes actual matrix order");
    Require(model.SelectNode(*source) &&
        model.Session().Current().activeNodeKind == NodeKind::Matrix &&
        model.Session().Current().editorTarget == EditorTarget::Matrix,
        "Matrix Source navigates through Matrix editor target");
    Require(model.RenameNode(*source, "Source A") &&
        controller.State()->matrix.Values()[0] == 6,
        "rename preserves source state");
    Require(model.DeleteNode(*operation) && model.Session().Current().IsActive(),
        "deleting unrelated operation preserves source editor context");
    Require(model.DeleteNode(*source) && !model.Session().Current().IsActive(),
        "deleting active source clears context safely");
}
}

int main()
{
    TestProductionFactoriesAndExecution();
    TestChainBranchLocalAndFailureRecovery();
    TestSourceMutationAndContextLifecycle();
    std::cout << "MatrixWorkflowIntegrationTests PASS\n";
}
