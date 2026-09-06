#include "Workflow/MatrixSourceWorkflowNode.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <memory>
#include <utility>

namespace Workflow
{
namespace
{
bool SameMatrix(const MatrixData& left, const MatrixData& right) noexcept
{
    return left.Rows() == right.Rows() &&
        left.Columns() == right.Columns() && left.Values() == right.Values();
}

class MatrixSourceEvaluator final : public INodeEvaluator
{
public:
    MatrixSourceEvaluator(NodeId nodeId, WorkflowInstanceStore& store,
        WorkflowRuntime& runtime) noexcept
        : nodeId_(std::move(nodeId)), store_(&store), runtime_(&runtime) {}

    NodeEvaluationResult Evaluate(const NodeEvaluationContext& context) const override
    {
        auto* state = store_ ? store_->FindMatrixSource(nodeId_) : nullptr;
        if (!state)
            return NodeEvaluationResult::Failure(EvaluationError::EvaluatorRejected,
                "Matrix Source state is unavailable.");
        if (state->mode == MatrixSourceMode::ConnectedData)
        {
            const auto connected = runtime_ && store_
                ? ResolveConnectedMatrixSource(nodeId_, *store_, *runtime_)
                : std::nullopt;
            if (state->reshape.validation == MatrixSourceValidationCode::SourceMissing)
                return NodeEvaluationResult::Failure(EvaluationError::EvaluatorRejected,
                    "Connected Data must be confirmed with Build Matrix.");
            const auto input = context.inputs.find(kMatrixSourceDataInputPortId);
            const DataModel::DataSeries* series = input != context.inputs.end() &&
                input->second.size() == 1 ? input->second.front().AsSeries() : nullptr;
            if (!series || !connected || !connected->resource)
            {
                state->matrix = {};
                state->reshape.sourceResourceId.reset();
                state->reshape.builtSourceRevision.reset();
                state->reshape.validation = MatrixSourceValidationCode::SourceMissing;
                return NodeEvaluationResult::Failure(EvaluationError::EvaluatorRejected,
                    "Connected Data is unavailable.");
            }
            const MatrixReshapeResult reshaped = ReshapeSeriesRowMajor(
                *series, state->reshape.rows, state->reshape.columns);
            const auto previousValidation = state->reshape.validation;
            const auto previousResource = state->reshape.sourceResourceId;
            const auto previousRevision = state->reshape.builtSourceRevision;
            state->reshape.sourceResourceId = connected->resourceId;
            state->reshape.validation = reshaped.validation;
            if (!reshaped.IsValid())
            {
                const bool changed = state->matrix.IsValid() ||
                    previousValidation != reshaped.validation ||
                    previousResource != state->reshape.sourceResourceId ||
                    previousRevision != connected->resource->revision;
                state->matrix = {};
                state->reshape.builtSourceRevision.reset();
                if (changed) ++state->revision;
                return NodeEvaluationResult::Failure(EvaluationError::EvaluatorRejected,
                    "Connected Data no longer matches the committed Matrix shape.");
            }
            const bool changed = !SameMatrix(state->matrix, reshaped.matrix) ||
                previousValidation != reshaped.validation ||
                previousResource != state->reshape.sourceResourceId ||
                previousRevision != connected->resource->revision;
            state->matrix = reshaped.matrix;
            state->reshape.builtSourceRevision = connected->resource->revision;
            if (changed) ++state->revision;
        }
        auto value = RuntimeValue::Matrix(state->matrix);
        if (!value)
            return NodeEvaluationResult::Failure(EvaluationError::EvaluatorRejected,
                "Matrix Source is incomplete or invalid.");
        NodeOutputs outputs;
        outputs.emplace(kMatrixSourceOutputPortId, std::move(*value));
        return NodeEvaluationResult::Success(std::move(outputs));
    }

private:
    NodeId nodeId_;
    WorkflowInstanceStore* store_ = nullptr;
    WorkflowRuntime* runtime_ = nullptr;
};

MatrixData Reorder(const MatrixData& source, bool rows,
    std::size_t from, std::size_t to)
{
    if (!source.IsValid() || from == to) return source;
    const std::size_t count = rows ? source.Rows() : source.Columns();
    if (from >= count || to >= count) return {};
    std::vector<std::size_t> order(count);
    for (std::size_t i = 0; i < count; ++i) order[i] = i;
    const auto moved = order[from];
    order.erase(order.begin() + static_cast<std::ptrdiff_t>(from));
    order.insert(order.begin() + static_cast<std::ptrdiff_t>(to), moved);
    std::vector<double> values(source.ValueCount());
    for (std::size_t r = 0; r < source.Rows(); ++r)
        for (std::size_t c = 0; c < source.Columns(); ++c)
        {
            const std::size_t sr = rows ? order[r] : r;
            const std::size_t sc = rows ? c : order[c];
            values[r * source.Columns() + c] = *source.ValueAt(sr, sc);
        }
    return MatrixData(source.Rows(), source.Columns(), std::move(values));
}
}

std::optional<ConnectedMatrixSourceView> ResolveConnectedMatrixSource(
    const NodeId& matrixSourceNodeId, const WorkflowInstanceStore& store,
    const WorkflowRuntime& runtime) noexcept
{
    const WorkflowConnection* match = nullptr;
    for (const auto& [connectionId, connection] : runtime.Graph().Connections())
    {
        (void)connectionId;
        if (connection.targetNodeId != matrixSourceNodeId ||
            connection.targetPortId != kMatrixSourceDataInputPortId) continue;
        if (match) return std::nullopt;
        match = &connection;
    }
    if (!match) return std::nullopt;
    const WorkflowNode* sourceNode = runtime.Graph().FindNode(match->sourceNodeId);
    const PortDescriptor* sourcePort = sourceNode
        ? sourceNode->FindPort(match->sourcePortId) : nullptr;
    if (!sourceNode || !sourcePort ||
        sourcePort->direction != PortDirection::Output ||
        sourcePort->type != ValueType::Series || !sourceNode->Data() ||
        sourceNode->Data()->type != ValueType::Series) return std::nullopt;
    const DataResourceState* resource = store.FindDataForNode(match->sourceNodeId);
    if (!resource || resource->resourceId != sourceNode->Data()->resourceId)
        return std::nullopt;
    return ConnectedMatrixSourceView{match->sourceNodeId, match->sourcePortId,
        resource->resourceId, resource};
}

bool HasConnectedMatrixSource(const NodeId& matrixSourceNodeId,
    const WorkflowRuntime& runtime) noexcept
{
    for (const auto& [connectionId, connection] : runtime.Graph().Connections())
    {
        (void)connectionId;
        if (connection.targetNodeId == matrixSourceNodeId &&
            connection.targetPortId == kMatrixSourceDataInputPortId) return true;
    }
    return false;
}

MatrixReshapeResult ReshapeSeriesRowMajor(const DataModel::DataSeries& series,
    std::size_t rows, std::size_t columns) noexcept
{
    MatrixReshapeResult result;
    if (rows == 0 || columns == 0)
    {
        result.validation = MatrixSourceValidationCode::InvalidDimensions;
        return result;
    }
    if (rows > (std::numeric_limits<std::size_t>::max)() / columns)
    {
        result.validation = MatrixSourceValidationCode::Overflow;
        return result;
    }
    if (rows * columns != series.points.size())
    {
        result.validation = MatrixSourceValidationCode::CountMismatch;
        return result;
    }
    std::vector<double> values;
    values.reserve(series.points.size());
    for (const auto& point : series.points)
    {
        if (!std::isfinite(point.y))
        {
            result.validation = MatrixSourceValidationCode::NonFiniteSource;
            return result;
        }
        values.push_back(point.y);
    }
    result.matrix = MatrixData(rows, columns, std::move(values));
    result.validation = result.matrix.IsValid()
        ? MatrixSourceValidationCode::Valid
        : MatrixSourceValidationCode::NonFiniteSource;
    return result;
}
bool RegisterMatrixSourceWorkflowNode(WorkflowRuntime& runtime,
    WorkflowInstanceStore& store, NodeId nodeId, ResourceId outputResourceId,
    MatrixData initial, std::string label, std::string name)
{
    const NodeId stableNode = nodeId;
    const ResourceId stableResource = outputResourceId;
    WorkflowNode node(nodeId, "matrix-source", std::move(label), std::move(name));
    if (!node.SetDataReference({outputResourceId, ValueType::Matrix}) ||
        !node.AddPort({kMatrixSourceDataInputPortId, nodeId,
            PortDirection::Input, ValueType::Series, false,
            ConnectionCardinality::Single}) ||
        !node.AddPort({kMatrixSourceOutputPortId, nodeId, PortDirection::Output,
            ValueType::Matrix, false, ConnectionCardinality::Multiple}) ||
        runtime.AddNode(std::move(node)) != NodeAddError::None)
        return false;
    if (store.RegisterMatrixSourceNode(stableNode, stableResource,
        std::move(initial)) != InstanceStateError::None ||
        !runtime.RegisterEvaluator(stableNode,
            std::make_shared<MatrixSourceEvaluator>(stableNode, store, runtime)))
    {
        (void)store.RemoveNode(stableNode);
        (void)runtime.RemoveNode(stableNode);
        return false;
    }
    return true;
}

MatrixSourceController::MatrixSourceController(NodeId nodeId,
    WorkflowInstanceStore& store, WorkflowRuntime& runtime) noexcept
    : nodeId_(std::move(nodeId)), store_(&store), runtime_(&runtime) {}

const MatrixSourceNodeState* MatrixSourceController::State() const noexcept
{
    return store_ ? store_->FindMatrixSource(nodeId_) : nullptr;
}

bool MatrixSourceController::Commit(MatrixData matrix,
    std::optional<MatrixSourceMode> mode)
{
    auto* state = store_ ? store_->FindMatrixSource(nodeId_) : nullptr;
    if (!state || !matrix.IsValid() || !runtime_) return false;
    state->matrix = std::move(matrix);
    if (mode)
    {
        state->mode = *mode;
        if (*mode != MatrixSourceMode::Imported)
            state->importedOneDimensional = false;
    }
    state->reshape.validation = MatrixSourceValidationCode::Valid;
    ++state->revision;
    state->dirty = state->dirty | InstanceDirty::Editor | InstanceDirty::Execution;
    return runtime_->MarkNodeDirty(nodeId_);
}

bool MatrixSourceController::SetCell(
    std::size_t row, std::size_t column, double value)
{
    const auto* state = State();
    if (!state || state->mode == MatrixSourceMode::ConnectedData ||
        !std::isfinite(value) || row >= state->matrix.Rows() ||
        column >= state->matrix.Columns()) return false;
    auto values = state->matrix.Values();
    values[row * state->matrix.Columns() + column] = value;
    return Commit(MatrixData(state->matrix.Rows(), state->matrix.Columns(),
        std::move(values)));
}

bool MatrixSourceController::Resize(std::size_t rows, std::size_t columns)
{
    const auto* state = State();
    if (!state || state->mode == MatrixSourceMode::ConnectedData ||
        rows == 0 || columns == 0 || rows > 256 || columns > 256 ||
        rows > 65536 / columns) return false;
    std::vector<double> values(rows * columns, 0.0);
    for (std::size_t r = 0; r < std::min(rows, state->matrix.Rows()); ++r)
        for (std::size_t c = 0; c < std::min(columns, state->matrix.Columns()); ++c)
            values[r * columns + c] = *state->matrix.ValueAt(r, c);
    return Commit(MatrixData(rows, columns, std::move(values)));
}

bool MatrixSourceController::MoveRow(std::size_t from, std::size_t to)
{
    const auto* state = State();
    return state && state->mode != MatrixSourceMode::ConnectedData &&
        Commit(Reorder(state->matrix, true, from, to));
}

bool MatrixSourceController::MoveColumn(std::size_t from, std::size_t to)
{
    const auto* state = State();
    return state && state->mode != MatrixSourceMode::ConnectedData &&
        Commit(Reorder(state->matrix, false, from, to));
}

bool MatrixSourceController::BuildConnected(std::size_t rows,
    std::size_t columns)
{
    auto* state = store_ ? store_->FindMatrixSource(nodeId_) : nullptr;
    if (!state || !runtime_) return false;
    const auto connected = ResolveConnectedMatrixSource(nodeId_, *store_, *runtime_);
    if (!connected || !connected->resource)
    {
        state->mode = MatrixSourceMode::ConnectedData;
        state->matrix = {};
        state->reshape.sourceResourceId.reset();
        state->reshape.builtSourceRevision.reset();
        state->reshape.validation = MatrixSourceValidationCode::SourceMissing;
        ++state->revision;
        state->dirty = state->dirty | InstanceDirty::Editor | InstanceDirty::Execution;
        (void)runtime_->MarkNodeDirty(nodeId_);
        return false;
    }
    // Copy once: validation, reshape, and commit all consume this exact current
    // Graph-resolved Data resource snapshot.
    const DataModel::DataSeries sourceSnapshot = connected->resource->series;
    const std::uint64_t sourceRevision = connected->resource->revision;
    const bool sourceChanged = state->reshape.sourceResourceId !=
        connected->resourceId || state->reshape.builtSourceRevision != sourceRevision;
    if (sourceChanged)
    {
        state->matrix = {};
        state->reshape.validation = MatrixSourceValidationCode::SourceMissing;
    }
    state->reshape.sourceResourceId = connected->resourceId;
    const MatrixReshapeResult reshaped = ReshapeSeriesRowMajor(
        sourceSnapshot, rows, columns);
    // A rejected proposal is not a commit. Keep the last valid Matrix and its
    // confirmed dimensions; a real upstream invalidation is handled by the
    // evaluator and still clears stale runtime output.
    if (!reshaped.IsValid())
    {
        if (sourceChanged)
        {
            state->reshape.builtSourceRevision.reset();
            ++state->revision;
            state->dirty = state->dirty | InstanceDirty::Editor |
                InstanceDirty::Execution;
            (void)runtime_->MarkNodeDirty(nodeId_);
        }
        return false;
    }
    state->mode = MatrixSourceMode::ConnectedData;
    state->importedOneDimensional = false;
    state->reshape.rows = rows;
    state->reshape.columns = columns;
    state->reshape.builtSourceRevision = sourceRevision;
    state->reshape.validation = reshaped.validation;
    state->matrix = reshaped.matrix;
    ++state->revision;
    state->dirty = state->dirty | InstanceDirty::Editor | InstanceDirty::Execution;
    // Keep the runtime input cache aligned with the exact store snapshot used
    // above, even when a caller updated the Data store before explicitly
    // notifying WorkflowRuntime.
    (void)runtime_->MarkResourceDirty(connected->resourceId);
    (void)runtime_->MarkNodeDirty(nodeId_);
    return true;
}

bool MatrixSourceController::Import(MatrixData matrix,
    bool oneDimensionalSource)
{
    if (!runtime_ || HasConnectedMatrixSource(nodeId_, *runtime_)) return false;
    if (!Commit(std::move(matrix), MatrixSourceMode::Imported)) return false;
    auto* state = store_ ? store_->FindMatrixSource(nodeId_) : nullptr;
    if (!state) return false;
    state->importedOneDimensional = oneDimensionalSource;
    state->reshape.rows = state->matrix.Rows();
    state->reshape.columns = state->matrix.Columns();
    state->reshape.sourceResourceId.reset();
    state->reshape.builtSourceRevision.reset();
    return true;
}

bool MatrixSourceController::BindDataSource(const ResourceId& resourceId)
{
    auto* state = store_ ? store_->FindMatrixSource(nodeId_) : nullptr;
    if (!state || !runtime_) return false;
    const auto connected = ResolveConnectedMatrixSource(nodeId_, *store_, *runtime_);
    if (!connected || connected->resourceId != resourceId) return false;
    state->mode = MatrixSourceMode::ConnectedData;
    state->importedOneDimensional = false;
    state->reshape.sourceResourceId = connected->resourceId;
    state->reshape.builtSourceRevision.reset();
    state->matrix = {};
    state->reshape.validation = MatrixSourceValidationCode::SourceMissing;
    ++state->revision;
    state->dirty = state->dirty | InstanceDirty::Editor | InstanceDirty::Execution;
    return runtime_->MarkNodeDirty(nodeId_);
}

bool MatrixSourceController::ClearDataSource()
{
    auto* state = store_ ? store_->FindMatrixSource(nodeId_) : nullptr;
    if (!state || !runtime_) return false;
    state->reshape.sourceResourceId.reset();
    state->reshape.builtSourceRevision.reset();
    if (state->mode == MatrixSourceMode::ConnectedData)
    {
        state->matrix = {};
        state->reshape.validation = MatrixSourceValidationCode::SourceMissing;
    }
    ++state->revision;
    state->dirty = state->dirty | InstanceDirty::Editor | InstanceDirty::Execution;
    return runtime_->MarkNodeDirty(nodeId_);
}

bool MatrixSourceController::ActivateConnectedData()
{
    auto* state = store_ ? store_->FindMatrixSource(nodeId_) : nullptr;
    if (!state || !runtime_) return false;
    const auto connected = ResolveConnectedMatrixSource(nodeId_, *store_, *runtime_);
    state->mode = MatrixSourceMode::ConnectedData;
    state->importedOneDimensional = false;
    state->matrix = {};
    state->reshape.sourceResourceId = connected
        ? std::optional<ResourceId>{connected->resourceId} : std::nullopt;
    state->reshape.builtSourceRevision.reset();
    state->reshape.validation = MatrixSourceValidationCode::SourceMissing;
    ++state->revision;
    state->dirty = state->dirty | InstanceDirty::Editor | InstanceDirty::Execution;
    return runtime_->MarkNodeDirty(nodeId_);
}

bool MatrixSourceController::SwitchToManual(std::size_t rows,
    std::size_t columns)
{
    if (rows == 0 || columns == 0 || rows > 256 || columns > 256 ||
        rows > 65536 / columns) return false;
    const bool committed = Commit(MatrixData(rows, columns,
        std::vector<double>(rows * columns, 0.0)), MatrixSourceMode::Manual);
    if (committed)
    {
        auto* state = store_->FindMatrixSource(nodeId_);
        state->reshape.builtSourceRevision.reset();
    }
    return committed;
}
}
