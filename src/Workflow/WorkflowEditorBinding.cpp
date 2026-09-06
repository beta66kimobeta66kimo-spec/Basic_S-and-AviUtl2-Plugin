#include "Workflow/WorkflowEditorBinding.h"
#include "Workflow/VisualProjectionContextResolver.h"
#include "Workflow/OutputWorkflowNode.h"

#include <utility>

namespace Workflow
{
bool WorkflowLegacySeedPolicy::TryClaimDataSeed() noexcept
{
    if (dataSeeded_) return false;
    dataSeeded_ = true;
    return true;
}

bool WorkflowLegacySeedPolicy::TryClaimVisualSeed() noexcept
{
    if (visualSeeded_) return false;
    visualSeeded_ = true;
    return true;
}

void WorkflowLegacySeedPolicy::Reset() noexcept
{
    dataSeeded_ = false;
    visualSeeded_ = false;
}

void WorkflowEditorBinding::Activate(WorkflowEditorContext context,
    WorkflowInstanceStore& store, WorkflowRuntime* runtime) noexcept
{
    store_ = &store;
    runtime_ = runtime;
    context_ = std::move(context);
}

void WorkflowEditorBinding::Clear() noexcept
{
    store_ = nullptr;
    runtime_ = nullptr;
    context_ = {};
}

EditorStateSource WorkflowEditorBinding::Source() const noexcept
{
    if (!store_) return EditorStateSource::LegacyHost;
    if (!context_.IsActive()) return EditorStateSource::InvalidWorkflow;
    if (context_.editorTarget == EditorTarget::Data &&
        context_.activeResourceId)
        return store_->ResolveActiveData(context_)
            ? EditorStateSource::WorkflowData
            : EditorStateSource::InvalidWorkflow;
    if (context_.activeNodeId &&
        (context_.activeNodeKind == NodeKind::Chart ||
         context_.activeNodeKind == NodeKind::Function ||
         context_.activeNodeKind == NodeKind::Visual ||
         context_.activeNodeKind == NodeKind::Style ||
         context_.activeNodeKind == NodeKind::Animation ||
         context_.activeNodeKind == NodeKind::Statistics))
    {
        if (!runtime_) return EditorStateSource::InvalidWorkflow;
        const auto targets = ResolveVisualTargetSet(
            runtime_->Graph(), *context_.activeNodeId);
        if (!targets.IsResolved()) return EditorStateSource::InvalidWorkflow;
        for (const NodeId& target : targets.ownerNodeIds)
            if (!store_->FindVisual(target))
                return EditorStateSource::InvalidWorkflow;
        return EditorStateSource::WorkflowVisual;
    }
    return EditorStateSource::InvalidWorkflow;
}

bool WorkflowEditorBinding::IsWorkflowBound() const noexcept
{
    return Source() == EditorStateSource::WorkflowData ||
        Source() == EditorStateSource::WorkflowVisual;
}

const WorkflowEditorContext& WorkflowEditorBinding::Context() const noexcept
{
    return context_;
}

WorkflowInstanceStore* WorkflowEditorBinding::Store() const noexcept
{
    return store_;
}

const DataResourceState* WorkflowEditorBinding::ActiveData() const noexcept
{
    return Source() == EditorStateSource::WorkflowData
        ? store_->ResolveActiveData(context_) : nullptr;
}

const VisualNodeState* WorkflowEditorBinding::ActiveVisual() const noexcept
{
    if (Source() != EditorStateSource::WorkflowVisual || !runtime_)
        return nullptr;
    const auto projection = ResolveVisualProjectionContext(
        runtime_->Graph(), *context_.activeNodeId);
    return projection.IsResolved()
        ? store_->FindVisual(*projection.ownerNodeId) : nullptr;
}

const DataResourceState* WorkflowEditorBinding::PreviewData() const noexcept
{
    const VisualNodeState* visual = ActiveVisual();
    return visual && visual->dataBinding
        ? store_->FindData(visual->dataBinding->resourceId) : nullptr;
}

namespace
{
const MatrixData* ResolveMatrix(const WorkflowRuntime* runtime,
    const NodeId& visualNode) noexcept
{
    if (!runtime) return nullptr;
    for (const auto& [id, connection] : runtime->Graph().Connections())
    {
        (void)id;
        if (connection.targetNodeId == visualNode &&
            connection.targetPortId.Value() == "matrix.in")
        {
            const RuntimeValue* value = runtime->Output(
                connection.sourceNodeId, connection.sourcePortId);
            return value ? value->AsMatrix() : nullptr;
        }
    }
    return nullptr;
}
}

const MatrixData* WorkflowEditorBinding::PreviewMatrix() const noexcept
{
    const VisualNodeState* visual = ActiveVisual();
    return visual && visual->matrixBinding
        ? ResolveMatrix(runtime_, visual->nodeId) : nullptr;
}

bool WorkflowEditorBinding::BindFormalVisual(const NodeId& nodeId) noexcept
{
    return nodeId.IsValid() && FormalVisualId() ==
        std::optional<NodeId>{nodeId};
}

void WorkflowEditorBinding::ClearFormalVisual() noexcept
{
}

bool WorkflowEditorBinding::ReconcileFormalVisual() noexcept
{
    return FormalVisual() != nullptr;
}

std::optional<NodeId> WorkflowEditorBinding::FormalVisualId() const noexcept
{
    if (!store_ || !runtime_) return std::nullopt;
    const FormalOutputResolution resolved =
        ResolveFormalOutput(runtime_->Graph());
    if (!resolved.IsResolved()) return std::nullopt;
    if (store_->FindComposite(*resolved.producerNodeId))
        return resolved.producerNodeId;
    const auto projection = ResolveVisualProjectionContext(
        runtime_->Graph(), *resolved.producerNodeId);
    if (!projection.IsResolved() ||
        !store_->FindVisual(*projection.ownerNodeId)) return std::nullopt;
    return projection.ownerNodeId;
}

const VisualNodeState* WorkflowEditorBinding::FormalVisual() const noexcept
{
    const auto nodeId = FormalVisualId();
    return store_ && nodeId ? store_->FindVisual(*nodeId) : nullptr;
}

const DataResourceState* WorkflowEditorBinding::FormalData() const noexcept
{
    const VisualNodeState* visual = FormalVisual();
    return visual && visual->dataBinding
        ? store_->FindData(visual->dataBinding->resourceId) : nullptr;
}

const MatrixData* WorkflowEditorBinding::FormalMatrix() const noexcept
{
    const VisualNodeState* visual = FormalVisual();
    return visual && visual->matrixBinding
        ? ResolveMatrix(runtime_, visual->nodeId) : nullptr;
}

const CompositeNodeState* WorkflowEditorBinding::FormalComposite() const noexcept
{
    const auto nodeId = FormalVisualId();
    return store_ && nodeId ? store_->FindComposite(*nodeId) : nullptr;
}
}
