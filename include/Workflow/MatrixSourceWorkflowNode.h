#pragma once

#include "WorkflowInstanceState.h"
#include "WorkflowRuntime.h"

#include <string>

namespace Workflow
{
inline const PortId kMatrixSourceOutputPortId{"matrix.out"};
inline const PortId kMatrixSourceDataInputPortId{"series.in"};

struct MatrixReshapeResult
{
    MatrixData matrix;
    MatrixSourceValidationCode validation = MatrixSourceValidationCode::Valid;
    [[nodiscard]] bool IsValid() const noexcept
    {
        return validation == MatrixSourceValidationCode::Valid && matrix.IsValid();
    }
};

// A non-owning view resolved from the live Workflow connection. The Graph is
// the identity authority; the resource and its revision come from the
// instance store owned by that connected Data node.
struct ConnectedMatrixSourceView
{
    NodeId sourceNodeId;
    PortId sourcePortId;
    ResourceId resourceId;
    const DataResourceState* resource = nullptr;
};

[[nodiscard]] std::optional<ConnectedMatrixSourceView>
ResolveConnectedMatrixSource(const NodeId& matrixSourceNodeId,
    const WorkflowInstanceStore& store,
    const WorkflowRuntime& runtime) noexcept;
[[nodiscard]] bool HasConnectedMatrixSource(const NodeId& matrixSourceNodeId,
    const WorkflowRuntime& runtime) noexcept;

[[nodiscard]] MatrixReshapeResult ReshapeSeriesRowMajor(
    const DataModel::DataSeries& series, std::size_t rows,
    std::size_t columns) noexcept;

[[nodiscard]] bool RegisterMatrixSourceWorkflowNode(
    WorkflowRuntime& runtime, WorkflowInstanceStore& store,
    NodeId nodeId, ResourceId outputResourceId, MatrixData initial,
    std::string label = "Matrix Source", std::string name = "Matrix Source");

class MatrixSourceController
{
public:
    MatrixSourceController(NodeId nodeId, WorkflowInstanceStore& store,
        WorkflowRuntime& runtime) noexcept;
    [[nodiscard]] const MatrixSourceNodeState* State() const noexcept;
    [[nodiscard]] bool SetCell(std::size_t row, std::size_t column, double value);
    [[nodiscard]] bool Resize(std::size_t rows, std::size_t columns);
    [[nodiscard]] bool MoveRow(std::size_t from, std::size_t to);
    [[nodiscard]] bool MoveColumn(std::size_t from, std::size_t to);
    [[nodiscard]] bool BuildConnected(std::size_t rows, std::size_t columns);
    [[nodiscard]] bool Import(MatrixData matrix,
        bool oneDimensionalSource = false);
    [[nodiscard]] bool BindDataSource(const ResourceId& resourceId);
    [[nodiscard]] bool ClearDataSource();
    [[nodiscard]] bool ActivateConnectedData();
    [[nodiscard]] bool SwitchToManual(std::size_t rows, std::size_t columns);

private:
    [[nodiscard]] bool Commit(MatrixData matrix,
        std::optional<MatrixSourceMode> mode = std::nullopt);
    NodeId nodeId_;
    WorkflowInstanceStore* store_ = nullptr;
    WorkflowRuntime* runtime_ = nullptr;
};
}
