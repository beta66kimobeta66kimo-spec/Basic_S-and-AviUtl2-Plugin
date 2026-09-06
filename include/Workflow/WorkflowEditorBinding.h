#pragma once

#include "WorkflowInstanceState.h"
#include "WorkflowRuntime.h"

#include <optional>

namespace Workflow
{
enum class EditorStateSource
{
    LegacyHost,
    WorkflowData,
    WorkflowVisual,
    InvalidWorkflow
};

class WorkflowLegacySeedPolicy
{
public:
    [[nodiscard]] bool TryClaimDataSeed() noexcept;
    [[nodiscard]] bool TryClaimVisualSeed() noexcept;
    void Reset() noexcept;

private:
    bool dataSeeded_ = false;
    bool visualSeeded_ = false;
};

// Central context-to-instance resolver. UI-specific projection remains in the
// WindowClient adapter, while source selection and resource resolution stay
// headless and deterministic.
class WorkflowEditorBinding
{
public:
    void Activate(WorkflowEditorContext context,
        WorkflowInstanceStore& store, WorkflowRuntime* runtime = nullptr) noexcept;
    void Clear() noexcept;

    [[nodiscard]] EditorStateSource Source() const noexcept;
    [[nodiscard]] bool IsWorkflowBound() const noexcept;
    [[nodiscard]] const WorkflowEditorContext& Context() const noexcept;
    [[nodiscard]] WorkflowInstanceStore* Store() const noexcept;
    [[nodiscard]] const DataResourceState* ActiveData() const noexcept;
    [[nodiscard]] const VisualNodeState* ActiveVisual() const noexcept;
    [[nodiscard]] const DataResourceState* PreviewData() const noexcept;
    [[nodiscard]] const MatrixData* PreviewMatrix() const noexcept;

    // Compatibility probe: succeeds only when nodeId is the producer selected
    // by the graph's unique Output node. It never mutates formal authority.
    [[nodiscard]] bool BindFormalVisual(const NodeId& nodeId) noexcept;
    void ClearFormalVisual() noexcept;
    [[nodiscard]] bool ReconcileFormalVisual() noexcept;
    [[nodiscard]] std::optional<NodeId> FormalVisualId() const noexcept;
    [[nodiscard]] const VisualNodeState* FormalVisual() const noexcept;
    [[nodiscard]] const DataResourceState* FormalData() const noexcept;
    [[nodiscard]] const MatrixData* FormalMatrix() const noexcept;
    [[nodiscard]] const CompositeNodeState* FormalComposite() const noexcept;

private:
    WorkflowInstanceStore* store_ = nullptr;
    WorkflowRuntime* runtime_ = nullptr;
    WorkflowEditorContext context_{};
};
}
