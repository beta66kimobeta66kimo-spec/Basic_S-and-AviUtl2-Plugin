#include "MatrixEditorModel.h"
#include "Workflow/MatrixWorkflowNode.h"

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <string>
#include <vector>

using namespace Workflow;
using namespace MatrixOperations;

namespace
{
void Require(bool condition, const char* message)
{
    if (!condition) { std::cerr << "FAILED: " << message << '\n'; std::exit(1); }
}

MatrixData M(std::size_t rows, std::size_t columns,
    std::initializer_list<double> values)
{
    return MatrixData(rows, columns, std::vector<double>(values));
}

struct Fixture
{
    WorkflowRuntime runtime;
    WorkflowInstanceStore store;
    NodeId id{"matrix.editor"};

    Fixture()
    {
        Require(RegisterMatrixWorkflowNode(runtime, store, id,
            ResourceId{"matrix.editor.output"}), "register matrix");
        store.FindMatrix(id)->history.SetInitialMatrix(M(2, 2, {1, 2, 3, 4}));
    }

    MatrixNodeController Controller() { return {id, store, runtime}; }
    MatrixNodeState& State() { return *store.FindMatrix(id); }
};

void TestProjectionAndCellEditing()
{
    Fixture fixture;
    auto controller = fixture.Controller();
    Require(controller.ResizeLocalB(2, 2), "create local B");
    Require(controller.SetCell(MatrixOperand::B, 0, 0, 1) &&
        controller.SetCell(MatrixOperand::B, 1, 1, 1), "edit B cells");
    auto projection = MatrixEditor::Project(fixture.State());
    Require(projection.step.inputA.Values() == std::vector<double>({1,2,3,4}),
        "A projected");
    Require(projection.step.inputB && projection.step.inputB->IsValid(),
        "B projected");
    Require(projection.step.result &&
        projection.step.result->Values() == std::vector<double>({1,2,3,4}),
        "Result projected and recalculated");
    Require(projection.step.dimensions.resultRows == 2 &&
        projection.step.dimensions.resultColumns == 2 && projection.canApply,
        "dimensions/validation/buttons projected");
    Require(controller.SetCell(MatrixOperand::A, 0, 1, 5), "edit A cell");
    Require(fixture.State().history.CurrentResult()->Values()[0] == 1 &&
        fixture.State().history.CurrentResult()->Values()[1] == 5,
        "A edit recalculates result");
    Require(!controller.SetCell(MatrixOperand::A, 9, 0, 1) &&
        !controller.SetCell(MatrixOperand::A, 0, 0,
            (std::numeric_limits<double>::infinity)()), "invalid cell safe");
}

void TestParseAndResize()
{
    double value = 0;
    Require(MatrixEditor::ParseFiniteCell(L"-12.5", value) && value == -12.5,
        "finite numeric cell parsed");
    Require(!MatrixEditor::ParseFiniteCell(L"12x", value) &&
        !MatrixEditor::ParseFiniteCell(L"nan", value) &&
        !MatrixEditor::ParseFiniteCell(L"inf", value), "invalid cell rejected");
    Fixture fixture;
    auto controller = fixture.Controller();
    Require(controller.ResizeLocalB(2, 2) &&
        controller.SetCell(MatrixOperand::B, 0, 0, 7) &&
        controller.ResizeLocalB(2, 3), "B resize accepted");
    const auto& b = *fixture.State().history.CurrentStep().inputB;
    Require(b.Rows() == 2 && b.Columns() == 3 && b.Values()[0] == 7 &&
        b.Values()[2] == 0, "resize preserves overlap and zero-fills");
    Require(fixture.State().history.CurrentStep().validation.IsValid() &&
        fixture.State().history.CurrentResult()->Columns() == 3,
        "valid resized dimensions enable result");
    Require(controller.ResizeLocalB(3, 3) &&
        fixture.State().history.CurrentStep().validation.code ==
            MatrixValidationCode::DimensionMismatch,
        "incompatible resize validation projected");
    Require(!controller.ResizeLocalB(0, 2) && !controller.ResizeLocalB(257, 257),
        "invalid/oversized B rejected");
}

void TestReorderHistoryAndDirty()
{
    Fixture fixture;
    auto controller = fixture.Controller();
    Require(controller.ResizeLocalB(2, 1) &&
        controller.SetCell(MatrixOperand::B, 0, 0, 1) &&
        controller.SetCell(MatrixOperand::B, 1, 0, 10), "configure B");
    const MatrixData originalA = fixture.State().history.CurrentStep().inputA;
    Require(controller.MoveRow(MatrixOperand::A, 1, 0) &&
        controller.MoveColumn(MatrixOperand::A, 1, 0), "drag adapters move row/column");
    Require(originalA.Values() == std::vector<double>({1,2,3,4}),
        "upstream/value snapshot unchanged");
    Require(HasDirty(fixture.State().dirty, InstanceDirty::Editor) &&
        HasDirty(fixture.State().dirty, InstanceDirty::Execution),
        "mutations mark dirty");
    Require(!controller.MoveRow(MatrixOperand::A, 99, 0), "invalid drag safe");
    Require(controller.Apply(), "Apply advances valid step");
    auto projection = MatrixEditor::Project(fixture.State());
    Require(projection.stepIndex == 1 && projection.stepCount == 2 &&
        !projection.step.inputB && !projection.step.result && projection.canPrevious,
        "post-Apply projection is new A with empty B/result");
    Require(controller.Previous(), "Previous works");
    projection = MatrixEditor::Project(fixture.State());
    Require(projection.step.inputB && projection.step.result && projection.canNext,
        "Previous restores complete step");
    Require(controller.SetCell(MatrixOperand::B, 0, 0, 2), "historical edit works");
    projection = MatrixEditor::Project(fixture.State());
    Require(projection.stepCount == 1 && !projection.canNext,
        "historical edit truncates forward history");
}

void TestSourcePolicyAndMultiInstance()
{
    Fixture first;
    auto firstController = first.Controller();
    Require(firstController.ResizeLocalB(2, 1), "first local B");
    first.State().upstreamA = first.State().history.CurrentStep().inputA;
    first.State().upstreamASource = MatrixNodeState::InputSource{
        NodeId{"source.a"}, PortId{"matrix.out"}};
    auto projection = MatrixEditor::Project(first.State());
    Require(projection.aConnected && projection.bLocal && !projection.bConnected,
        "connected A/local B statuses projected");
    first.State().upstreamB = *first.State().localB;
    first.State().upstreamBSource = MatrixNodeState::InputSource{
        NodeId{"source.b"}, PortId{"matrix.out"}};
    projection = MatrixEditor::Project(first.State());
    Require(projection.bConnected && !firstController.SetCell(
        MatrixOperand::B, 0, 0, 9) && !firstController.MoveRow(
        MatrixOperand::B, 0, 1), "connected B is protected");

    WorkflowRuntime runtime;
    WorkflowInstanceStore store;
    Require(RegisterMatrixWorkflowNode(runtime, store, NodeId{"A"}, ResourceId{"A.out"}),
        "register A");
    Require(RegisterMatrixWorkflowNode(runtime, store, NodeId{"B"}, ResourceId{"B.out"}),
        "register B");
    store.FindMatrix(NodeId{"A"})->history.SetInitialMatrix(M(1,1,{2}));
    store.FindMatrix(NodeId{"B"})->history.SetInitialMatrix(M(1,1,{8}));
    MatrixNodeController a(NodeId{"A"}, store, runtime);
    Require(a.ResizeLocalB(1,1) && a.SetCell(MatrixOperand::B,0,0,3), "edit A instance");
    Require(store.FindMatrix(NodeId{"A"})->history.CurrentResult()->Values()[0] == 6 &&
        store.FindMatrix(NodeId{"B"})->history.CurrentStep().inputA.Values()[0] == 8,
        "instances remain independent");
}

void TestUxContracts()
{
    using MatrixEditor::GridRole;
    Require(MatrixEditor::IsGridEditable(GridRole::MatrixSource) &&
        MatrixEditor::IsGridEditable(GridRole::InputA) &&
        MatrixEditor::IsGridEditable(GridRole::LocalB),
        "source, A, and local B are directly editable");
    Require(!MatrixEditor::IsGridEditable(GridRole::ConnectedB) &&
        !MatrixEditor::IsGridEditable(GridRole::Result),
        "connected B and result are read-only");

    const auto compact = MatrixEditor::CalculateGridViewport(3, 28, 86, 360);
    Require(compact.height == 114 && !compact.verticalScroll,
        "small matrices use compact content height");
    const auto large = MatrixEditor::CalculateGridViewport(49, 28, 86, 360);
    Require(large.height == 360 && large.verticalScroll,
        "large matrices cap height and scroll");
    const auto highDpi = MatrixEditor::CalculateGridViewport(3, 42, 129, 540);
    Require(highDpi.height == 170 && !highDpi.verticalScroll,
        "adaptive grid math scales consistently at higher DPI");
    Require(MatrixEditor::CalculateGridViewport(3, 0, 86, 360).height == 0,
        "invalid layout input fails safely");

    Require(MatrixEditor::ResolveHeaderDragTarget(0, 2, 3) == 2,
        "valid row or column drag resolves target");
    Require(!MatrixEditor::ResolveHeaderDragTarget(1, 1, 3) &&
        !MatrixEditor::ResolveHeaderDragTarget(0, 3, 3) &&
        !MatrixEditor::ResolveHeaderDragTarget(3, 0, 3),
        "same and out-of-range drag targets are rejected");
}
}

int main()
{
    TestProjectionAndCellEditing();
    TestParseAndResize();
    TestReorderHistoryAndDirty();
    TestSourcePolicyAndMultiInstance();
    TestUxContracts();
    std::cout << "Matrix editor tests passed\n";
}
