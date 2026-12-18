#include "Workflow/WorkflowEditorContext.h"

#include <utility>

namespace Workflow
{
NodeKind ResolveNodeKind(std::string_view typeIdentity) noexcept
{
    if (typeIdentity == "data") return NodeKind::Data;
    if (typeIdentity == "matrix" || typeIdentity == "matrix-source")
        return NodeKind::Matrix;
    if (typeIdentity == "chart") return NodeKind::Chart;
    if (typeIdentity == "function") return NodeKind::Function;
    if (typeIdentity == "heatmap") return NodeKind::Chart;
    if (typeIdentity == "visual" || typeIdentity == "visual-element")
        return NodeKind::Visual;
    if (typeIdentity == "style") return NodeKind::Style;
    if (typeIdentity == "animation") return NodeKind::Animation;
    if (typeIdentity == "output") return NodeKind::Output;
    if (typeIdentity == "composite") return NodeKind::Composite;
    if (typeIdentity == "statistics") return NodeKind::Statistics;
    if (typeIdentity == "relation-sampling") return NodeKind::RelationSampling;
    if (typeIdentity == "transition") return NodeKind::Transition;
    if (typeIdentity == "dataset-transform")
        return NodeKind::DatasetTransformation;
    if (typeIdentity == "dataset-statistics")
        return NodeKind::DatasetStatistics;
    return NodeKind::Unknown;
}

EditorTarget DefaultEditorTarget(NodeKind kind) noexcept
{
    switch (kind)
    {
    case NodeKind::Data: return EditorTarget::Data;
    case NodeKind::Matrix: return EditorTarget::Matrix;
    case NodeKind::Chart: return EditorTarget::Chart;
    case NodeKind::Function: return EditorTarget::Function;
    case NodeKind::Visual: return EditorTarget::Style;
    case NodeKind::Style: return EditorTarget::Style;
    case NodeKind::Animation: return EditorTarget::Animation;
    case NodeKind::Output: return EditorTarget::Inspector;
    case NodeKind::Composite: return EditorTarget::Composite;
    case NodeKind::Statistics: return EditorTarget::Analysis;
    case NodeKind::RelationSampling: return EditorTarget::RelationSampling;
    case NodeKind::Transition: return EditorTarget::Transition;
    case NodeKind::DatasetTransformation:
    case NodeKind::DatasetStatistics:
        return EditorTarget::Inspector;
    default: return EditorTarget::None;
    }
}

std::string_view EditorTargetTitle(EditorTarget target) noexcept
{
    switch (target)
    {
    case EditorTarget::Data: return "Data";
    case EditorTarget::Chart: return "Chart";
    case EditorTarget::Function: return "Function";
    case EditorTarget::Style: return "Style";
    case EditorTarget::Animation: return "Animation";
    case EditorTarget::Analysis: return "Analysis";
    case EditorTarget::Matrix: return "Matrix";
    case EditorTarget::Composite: return "Composite";
    case EditorTarget::Inspector: return "Inspector";
    case EditorTarget::RelationSampling: return "Relation Sampling";
    case EditorTarget::Transition: return "Transition";
    default: return {};
    }
}

WorkflowEditorSession::WorkflowEditorSession(WorkflowId workflowId,
    const WorkflowGraph& graph, ResourceAvailability resourceAvailability)
    : graph_(&graph), resourceAvailability_(std::move(resourceAvailability))
{
    context_.workflowId = std::move(workflowId);
    if (!context_.workflowId.IsValid())
        context_.status = EditorContextStatus::InvalidWorkflow;
}

const WorkflowEditorContext& WorkflowEditorSession::Current() const noexcept
{
    return context_;
}

std::uint64_t WorkflowEditorSession::Revision() const noexcept
{
    return revision_;
}

NavigationResult WorkflowEditorSession::SetActiveNode(const NodeId& nodeId)
{
    if (!context_.workflowId.IsValid() || !graph_)
        return Failure(EditorContextStatus::InvalidWorkflow);
    if (!nodeId.IsValid()) return Failure(EditorContextStatus::MalformedNodeId);

    const WorkflowNode* node = graph_->FindNode(nodeId);
    if (!node) return Failure(EditorContextStatus::NodeMissing);
    const NodeKind kind = ResolveNodeKind(node->TypeIdentity());
    const EditorTarget target = DefaultEditorTarget(kind);
    if (kind == NodeKind::Unknown || target == EditorTarget::None)
        return Failure(EditorContextStatus::UnsupportedNode);
    if (RequiresResource(kind) && !node->Data())
        return Failure(EditorContextStatus::MissingRequiredResource);
    if (node->Data() && !IsResourceAvailable(*node->Data()))
        return Failure(EditorContextStatus::InvalidResource);

    WorkflowEditorContext next;
    next.workflowId = context_.workflowId;
    next.activeNodeId = node->Id();
    next.activeNodeKind = kind;
    if (node->Data()) next.activeResourceId = node->Data()->resourceId;
    next.editorTarget = target;
    next.status = EditorContextStatus::Active;
    Commit(std::move(next));
    return {context_.status, context_.activeNodeId,
        context_.activeResourceId, context_.editorTarget};
}

NavigationResult WorkflowEditorSession::SetEditorTarget(EditorTarget target)
{
    if (!context_.IsActive()) return Failure(context_.status);
    if (!SupportsTarget(context_.activeNodeKind, target))
        return Failure(EditorContextStatus::InvalidEditorTarget);
    if (target != context_.editorTarget)
    {
        WorkflowEditorContext next = context_;
        next.editorTarget = target;
        Commit(std::move(next));
    }
    return {context_.status, context_.activeNodeId,
        context_.activeResourceId, context_.editorTarget};
}

void WorkflowEditorSession::Clear() noexcept
{
    WorkflowEditorContext next;
    next.workflowId = context_.workflowId;
    next.status = context_.workflowId.IsValid()
        ? EditorContextStatus::Empty : EditorContextStatus::InvalidWorkflow;
    Commit(std::move(next));
}

void WorkflowEditorSession::Reconcile()
{
    if (!context_.activeNodeId || !graph_) return;
    const WorkflowNode* node = graph_->FindNode(*context_.activeNodeId);
    if (!node)
    {
        WorkflowEditorContext next;
        next.workflowId = context_.workflowId;
        next.status = EditorContextStatus::NodeRemoved;
        Commit(std::move(next));
        return;
    }

    if (node->Data() && !IsResourceAvailable(*node->Data()))
    {
        if (context_.status != EditorContextStatus::InvalidResource)
        {
            WorkflowEditorContext next = context_;
            next.activeResourceId = node->Data()->resourceId;
            next.status = EditorContextStatus::InvalidResource;
            Commit(std::move(next));
        }
        return;
    }
    if (RequiresResource(context_.activeNodeKind) && !node->Data())
    {
        if (context_.status != EditorContextStatus::MissingRequiredResource)
        {
            WorkflowEditorContext next = context_;
            next.activeResourceId.reset();
            next.status = EditorContextStatus::MissingRequiredResource;
            Commit(std::move(next));
        }
        return;
    }

    if (context_.status != EditorContextStatus::Active ||
        (node->Data() && context_.activeResourceId !=
            std::optional<ResourceId>{node->Data()->resourceId}))
    {
        WorkflowEditorContext next = context_;
        next.activeResourceId = node->Data()
            ? std::optional<ResourceId>{node->Data()->resourceId} : std::nullopt;
        next.status = EditorContextStatus::Active;
        Commit(std::move(next));
    }
}

const WorkflowNode* WorkflowEditorSession::ActiveNode() const noexcept
{
    return graph_ && context_.activeNodeId
        ? graph_->FindNode(*context_.activeNodeId) : nullptr;
}

std::optional<ResourceId> WorkflowEditorSession::ActiveResource() const noexcept
{
    return context_.activeResourceId;
}

WorkflowDisplayContext WorkflowEditorSession::Display() const
{
    const WorkflowNode* node = ActiveNode();
    if (!node) return {};
    return {node->Name(), node->Label(),
        std::string(EditorTargetTitle(context_.editorTarget))};
}

const NodeExecutionStatus* WorkflowEditorSession::ActiveNodeStatus(
    const WorkflowRuntime& runtime) const noexcept
{
    if (&runtime.Graph() != graph_ || !context_.activeNodeId ||
        !runtime.Graph().FindNode(*context_.activeNodeId)) return nullptr;
    return runtime.Status(*context_.activeNodeId);
}

NavigationResult WorkflowEditorSession::Failure(EditorContextStatus status) const
{
    return {status, context_.activeNodeId,
        context_.activeResourceId, context_.editorTarget};
}

bool WorkflowEditorSession::IsResourceAvailable(
    const DataReference& reference) const
{
    return reference.IsValid() &&
        (!resourceAvailability_ || resourceAvailability_(reference));
}

bool WorkflowEditorSession::RequiresResource(NodeKind kind) noexcept
{
    return kind == NodeKind::Data || kind == NodeKind::Matrix;
}

bool WorkflowEditorSession::SupportsTarget(
    NodeKind kind, EditorTarget target) noexcept
{
    if (target == DefaultEditorTarget(kind)) return true;
    return (kind == NodeKind::Chart || kind == NodeKind::Function ||
        kind == NodeKind::Visual) &&
        (target == EditorTarget::Style || target == EditorTarget::Animation ||
            target == EditorTarget::Analysis ||
            target == EditorTarget::Inspector);
}

void WorkflowEditorSession::Commit(WorkflowEditorContext next) noexcept
{
    context_ = std::move(next);
    ++revision_;
}
}
