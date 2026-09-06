#pragma once

#include "WorkflowInstanceState.h"
#include "WorkflowRuntime.h"

#include <memory>
#include <string>

namespace Workflow
{

inline const PortId kMatrixInputAPortId{"matrix.a"};
inline const PortId kMatrixInputBPortId{"matrix.b"};
inline const PortId kMatrixOutputPortId{"matrix.out"};

[[nodiscard]] WorkflowNode MakeMatrixWorkflowNode(
    NodeId nodeId, ResourceId outputResourceId,
    std::string label = "Matrix", std::string name = "Matrix");

// Transactionally adds the graph node, its single authoritative instance
// state, and the standard evaluator. On failure no partial registration is
// retained.
[[nodiscard]] bool RegisterMatrixWorkflowNode(
    WorkflowRuntime& runtime, WorkflowInstanceStore& store,
    NodeId nodeId, ResourceId outputResourceId,
    std::string label = "Matrix", std::string name = "Matrix");

[[nodiscard]] bool RemoveMatrixWorkflowNode(
    WorkflowRuntime& runtime, WorkflowInstanceStore& store,
    const NodeId& nodeId);

class MatrixNodeEvaluator final : public INodeEvaluator
{
public:
    MatrixNodeEvaluator(NodeId nodeId, WorkflowInstanceStore& store,
        const WorkflowRuntime& runtime) noexcept;
    NodeEvaluationResult Evaluate(
        const NodeEvaluationContext& context) const override;

private:
    NodeId nodeId_;
    WorkflowInstanceStore* store_ = nullptr;
    const WorkflowRuntime* runtime_ = nullptr;
};

// Headless mutation bridge for Gate C. Every successful execution-relevant
// edit updates the one store-owned history and invalidates this node plus its
// downstream runtime cache. It never advances history during evaluation.
class MatrixNodeController
{
public:
    MatrixNodeController(NodeId nodeId, WorkflowInstanceStore& store,
        WorkflowRuntime& runtime) noexcept;

    [[nodiscard]] const MatrixNodeState* State() const noexcept;
    [[nodiscard]] bool SetOperation(
        MatrixOperations::MatrixOperationType operation);
    [[nodiscard]] bool SetLocalB(const MatrixData& matrix);
    [[nodiscard]] bool ClearLocalB();
    [[nodiscard]] bool SetCell(MatrixOperations::MatrixOperand operand,
        std::size_t row, std::size_t column, double value);
    [[nodiscard]] bool ResizeLocalB(std::size_t rows, std::size_t columns);
    [[nodiscard]] bool MoveRow(MatrixOperations::MatrixOperand operand,
        std::size_t from, std::size_t to);
    [[nodiscard]] bool MoveColumn(MatrixOperations::MatrixOperand operand,
        std::size_t from, std::size_t to);
    [[nodiscard]] bool Apply();
    [[nodiscard]] bool Previous();
    [[nodiscard]] bool Next();

private:
    [[nodiscard]] MatrixNodeState* MutableState() const noexcept;
    [[nodiscard]] bool CommitChange(MatrixNodeState& state) const;

    NodeId nodeId_;
    WorkflowInstanceStore* store_ = nullptr;
    WorkflowRuntime* runtime_ = nullptr;
};

} // namespace Workflow
