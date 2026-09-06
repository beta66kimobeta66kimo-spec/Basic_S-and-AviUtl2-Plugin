#include "Workflow/MatrixWorkflowNode.h"

#include <utility>

namespace Workflow
{
namespace
{

bool SameMatrix(const MatrixData& left, const MatrixData& right) noexcept
{
    return left.Rows() == right.Rows() &&
        left.Columns() == right.Columns() &&
        left.Values() == right.Values();
}

const MatrixData* SingleMatrixInput(
    const NodeInputs& inputs, const PortId& portId) noexcept
{
    const auto found = inputs.find(portId);
    if (found == inputs.end() || found->second.size() != 1)
        return nullptr;
    return found->second.front().AsMatrix();
}

bool HasInput(const NodeInputs& inputs, const PortId& portId) noexcept
{
    const auto found = inputs.find(portId);
    return found != inputs.end() && !found->second.empty();
}

std::optional<MatrixNodeState::InputSource> ResolveInputSource(
    const WorkflowRuntime& runtime, const NodeId& targetNodeId,
    const PortId& targetPortId)
{
    for (const auto& [connectionId, connection] :
        runtime.Graph().Connections())
    {
        (void)connectionId;
        if (connection.targetNodeId == targetNodeId &&
            connection.targetPortId == targetPortId)
            return MatrixNodeState::InputSource{
                connection.sourceNodeId, connection.sourcePortId};
    }
    return std::nullopt;
}

std::string ValidationMessage(const MatrixOperations::MatrixValidation& value)
{
    using MatrixOperations::MatrixValidationCode;
    switch (value.code)
    {
    case MatrixValidationCode::Valid:
        return {};
    case MatrixValidationCode::MissingA:
        return "Matrix input A is missing.";
    case MatrixValidationCode::MissingB:
        return "Matrix input B is required for multiplication.";
    case MatrixValidationCode::DimensionMismatch:
        return "Matrix dimensions are incompatible: A columns (" +
            std::to_string(value.aColumns) + ") must equal B rows (" +
            std::to_string(value.bRows) + ").";
    case MatrixValidationCode::InvalidShape:
        return "A matrix input has an invalid shape.";
    case MatrixValidationCode::NonFiniteInput:
        return "A matrix input contains a non-finite value.";
    case MatrixValidationCode::NonFiniteResult:
        return "The matrix operation produced a non-finite result.";
    case MatrixValidationCode::InvalidOperation:
        return "The matrix operation is not supported.";
    }
    return "The matrix operation is invalid.";
}

} // namespace

WorkflowNode MakeMatrixWorkflowNode(NodeId nodeId, ResourceId outputResourceId,
    std::string label, std::string name)
{
    WorkflowNode node(nodeId, "matrix", std::move(label), std::move(name));
    (void)node.SetDataReference(
        DataReference{outputResourceId, ValueType::Matrix});
    (void)node.AddPort({kMatrixInputAPortId, nodeId, PortDirection::Input,
        ValueType::Matrix, true, ConnectionCardinality::Single});
    // B remains optional at the graph level so future unary operations and a
    // locally configured B remain representable. Multiply validates B in the
    // evaluator according to its operation contract.
    (void)node.AddPort({kMatrixInputBPortId, nodeId, PortDirection::Input,
        ValueType::Matrix, false, ConnectionCardinality::Single});
    (void)node.AddPort({kMatrixOutputPortId, nodeId, PortDirection::Output,
        ValueType::Matrix, false, ConnectionCardinality::Multiple});
    return node;
}

bool RegisterMatrixWorkflowNode(WorkflowRuntime& runtime,
    WorkflowInstanceStore& store, NodeId nodeId, ResourceId outputResourceId,
    std::string label, std::string name)
{
    const NodeId stableNodeId = nodeId;
    const ResourceId stableResourceId = outputResourceId;
    WorkflowNode node = MakeMatrixWorkflowNode(std::move(nodeId),
        std::move(outputResourceId), std::move(label), std::move(name));
    if (runtime.AddNode(std::move(node)) != NodeAddError::None)
        return false;
    if (store.RegisterMatrixNode(stableNodeId, stableResourceId) !=
        InstanceStateError::None)
    {
        (void)runtime.RemoveNode(stableNodeId);
        return false;
    }
    if (!runtime.RegisterEvaluator(stableNodeId,
        std::make_shared<MatrixNodeEvaluator>(stableNodeId, store, runtime)))
    {
        (void)store.RemoveNode(stableNodeId);
        (void)runtime.RemoveNode(stableNodeId);
        return false;
    }
    return true;
}

bool RemoveMatrixWorkflowNode(WorkflowRuntime& runtime,
    WorkflowInstanceStore& store, const NodeId& nodeId)
{
    if (!runtime.RemoveNode(nodeId)) return false;
    return store.RemoveNode(nodeId);
}

MatrixNodeEvaluator::MatrixNodeEvaluator(
    NodeId nodeId, WorkflowInstanceStore& store,
    const WorkflowRuntime& runtime) noexcept
    : nodeId_(std::move(nodeId)), store_(&store), runtime_(&runtime)
{
}

NodeEvaluationResult MatrixNodeEvaluator::Evaluate(
    const NodeEvaluationContext& context) const
{
    if (!store_ || !runtime_ || context.node.Id() != nodeId_)
        return NodeEvaluationResult::Failure(
            EvaluationError::EvaluatorRejected, "Matrix instance is unavailable.");
    MatrixNodeState* state = store_->FindMatrix(nodeId_);
    if (!state)
        return NodeEvaluationResult::Failure(
            EvaluationError::EvaluatorRejected, "Matrix instance is unavailable.");

    const MatrixData* inputA = SingleMatrixInput(context.inputs,
        kMatrixInputAPortId);
    if (!inputA)
        return NodeEvaluationResult::Failure(EvaluationError::EvaluatorRejected,
            "Matrix input A is missing or invalid.");

    bool stateChanged = false;
    const auto sourceA = ResolveInputSource(
        *runtime_, nodeId_, kMatrixInputAPortId);
    const bool rebaseA = !state->upstreamA ||
        sourceA != state->upstreamASource ||
        !SameMatrix(*state->upstreamA, *inputA);
    if (rebaseA)
    {
        state->history.SetInitialMatrix(*inputA);
        state->upstreamA = *inputA;
        state->upstreamASource = sourceA;
        stateChanged = true;
    }

    const bool hasB = HasInput(context.inputs, kMatrixInputBPortId);
    const MatrixData* inputB = hasB
        ? SingleMatrixInput(context.inputs, kMatrixInputBPortId) : nullptr;
    if (hasB && !inputB)
        return NodeEvaluationResult::Failure(EvaluationError::EvaluatorRejected,
            "Matrix input B is invalid.");

    if (inputB)
    {
        const auto sourceB = ResolveInputSource(
            *runtime_, nodeId_, kMatrixInputBPortId);
        const auto& currentB = state->history.CurrentStep().inputB;
        if (rebaseA || !state->upstreamB ||
            sourceB != state->upstreamBSource ||
            !SameMatrix(*state->upstreamB, *inputB) || !currentB ||
            !SameMatrix(*currentB, *inputB))
        {
            state->history.SetInputB(*inputB);
            stateChanged = true;
        }
        state->upstreamB = *inputB;
        state->upstreamBSource = sourceB;
    }
    else
    {
        const bool disconnectedUpstreamB = state->upstreamB.has_value();
        state->upstreamB.reset();
        state->upstreamBSource.reset();
        if (rebaseA || disconnectedUpstreamB)
        {
            if (state->localB) state->history.SetInputB(*state->localB);
            else state->history.ClearInputB();
            stateChanged = true;
        }
    }

    if (stateChanged) ++state->revision;
    state->history.Recalculate();
    const auto& step = state->history.CurrentStep();
    if (!step.validation.IsValid() || !step.result)
        return NodeEvaluationResult::Failure(EvaluationError::EvaluatorRejected,
            ValidationMessage(step.validation));

    auto output = RuntimeValue::Matrix(*step.result);
    if (!output)
        return NodeEvaluationResult::Failure(EvaluationError::InvalidOutput,
            "The Matrix result cannot be represented as a runtime value.");
    NodeOutputs outputs;
    outputs.emplace(kMatrixOutputPortId, std::move(*output));
    return NodeEvaluationResult::Success(std::move(outputs));
}

MatrixNodeController::MatrixNodeController(NodeId nodeId,
    WorkflowInstanceStore& store, WorkflowRuntime& runtime) noexcept
    : nodeId_(std::move(nodeId)), store_(&store), runtime_(&runtime)
{
}

const MatrixNodeState* MatrixNodeController::State() const noexcept
{
    return store_ ? store_->FindMatrix(nodeId_) : nullptr;
}

bool MatrixNodeController::SetOperation(
    MatrixOperations::MatrixOperationType operation)
{
    MatrixNodeState* state = MutableState();
    if (!state) return false;
    state->history.SetOperation(operation);
    return CommitChange(*state);
}

bool MatrixNodeController::SetLocalB(const MatrixData& matrix)
{
    MatrixNodeState* state = MutableState();
    if (!state || !matrix.IsValid()) return false;
    state->localB = matrix;
    if (!state->upstreamB) state->history.SetInputB(matrix);
    return CommitChange(*state);
}

bool MatrixNodeController::ClearLocalB()
{
    MatrixNodeState* state = MutableState();
    if (!state) return false;
    state->localB.reset();
    if (!state->upstreamB) state->history.ClearInputB();
    return CommitChange(*state);
}

bool MatrixNodeController::SetCell(MatrixOperations::MatrixOperand operand,
    std::size_t row, std::size_t column, double value)
{
    MatrixNodeState* state = MutableState();
    if (!state || (operand == MatrixOperations::MatrixOperand::B &&
        state->upstreamB) || !state->history.SetCell(operand, row, column, value))
        return false;
    if (operand == MatrixOperations::MatrixOperand::B)
        state->localB = state->history.CurrentStep().inputB;
    return CommitChange(*state);
}

bool MatrixNodeController::ResizeLocalB(std::size_t rows, std::size_t columns)
{
    MatrixNodeState* state = MutableState();
    if (!state || state->upstreamB ||
        !state->history.ResizeInputB(rows, columns, 0.0)) return false;
    state->localB = state->history.CurrentStep().inputB;
    return CommitChange(*state);
}

bool MatrixNodeController::MoveRow(MatrixOperations::MatrixOperand operand,
    std::size_t from, std::size_t to)
{
    MatrixNodeState* state = MutableState();
    if (!state || (operand == MatrixOperations::MatrixOperand::B &&
        state->upstreamB)) return false;
    if (!state->history.MoveRow(operand, from, to)) return false;
    if (operand == MatrixOperations::MatrixOperand::B)
        state->localB = state->history.CurrentStep().inputB;
    return CommitChange(*state);
}

bool MatrixNodeController::MoveColumn(MatrixOperations::MatrixOperand operand,
    std::size_t from, std::size_t to)
{
    MatrixNodeState* state = MutableState();
    if (!state || (operand == MatrixOperations::MatrixOperand::B &&
        state->upstreamB)) return false;
    if (!state->history.MoveColumn(operand, from, to)) return false;
    if (operand == MatrixOperations::MatrixOperand::B)
        state->localB = state->history.CurrentStep().inputB;
    return CommitChange(*state);
}

bool MatrixNodeController::Apply()
{
    MatrixNodeState* state = MutableState();
    if (!state || !state->history.Apply()) return false;
    // Gate A deliberately starts an applied step with unconfigured local B.
    // A connected upstream B remains separately authoritative and will be
    // projected again by the evaluator on the next execution.
    if (!state->upstreamB) state->localB.reset();
    return CommitChange(*state);
}

bool MatrixNodeController::Previous()
{
    MatrixNodeState* state = MutableState();
    if (!state || !state->history.Previous()) return false;
    return CommitChange(*state);
}

bool MatrixNodeController::Next()
{
    MatrixNodeState* state = MutableState();
    if (!state || !state->history.Next()) return false;
    return CommitChange(*state);
}

MatrixNodeState* MatrixNodeController::MutableState() const noexcept
{
    return store_ ? store_->FindMatrix(nodeId_) : nullptr;
}

bool MatrixNodeController::CommitChange(MatrixNodeState& state) const
{
    ++state.revision;
    state.dirty = state.dirty | InstanceDirty::Editor | InstanceDirty::Execution;
    return runtime_ && runtime_->MarkNodeDirty(nodeId_);
}

} // namespace Workflow
