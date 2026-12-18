#pragma once

#include "WorkflowGraph.h"
#include "WorkflowRuntime.h"

#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <string_view>

namespace Workflow
{
enum class NodeKind
{
    Unknown,
    Data,
    Matrix,
    Chart,
    Function,
    Visual,
    Style,
    Animation,
    Output,
    Composite,
    Statistics,
    RelationSampling,
    Transition,
    DatasetTransformation,
    DatasetStatistics
};

enum class EditorTarget
{
    None,
    Data,
    Chart,
    Function,
    Style,
    Animation,
    Analysis,
    Matrix,
    Composite,
    Inspector,
    RelationSampling,
    Transition
};

[[nodiscard]] constexpr bool IsWorkflowProjectionEditorTarget(
    EditorTarget target) noexcept
{
    return target == EditorTarget::Data || target == EditorTarget::Chart ||
        target == EditorTarget::Function || target == EditorTarget::Style ||
        target == EditorTarget::Animation || target == EditorTarget::Analysis ||
        target == EditorTarget::RelationSampling ||
        target == EditorTarget::Transition;
}

enum class EditorContextStatus
{
    Empty,
    Active,
    InvalidWorkflow,
    MalformedNodeId,
    NodeMissing,
    UnsupportedNode,
    MissingRequiredResource,
    InvalidResource,
    NodeRemoved,
    InvalidEditorTarget
};

struct WorkflowEditorContext
{
    WorkflowId workflowId;
    std::optional<NodeId> activeNodeId;
    NodeKind activeNodeKind = NodeKind::Unknown;
    std::optional<ResourceId> activeResourceId;
    EditorTarget editorTarget = EditorTarget::None;
    EditorContextStatus status = EditorContextStatus::Empty;

    [[nodiscard]] bool IsActive() const noexcept
    {
        return status == EditorContextStatus::Active && activeNodeId.has_value();
    }
};

struct WorkflowDisplayContext
{
    std::string name;
    std::string label;
    std::string targetTitle;
};

struct NavigationResult
{
    EditorContextStatus status = EditorContextStatus::Empty;
    std::optional<NodeId> activeNodeId;
    std::optional<ResourceId> activeResourceId;
    EditorTarget editorTarget = EditorTarget::None;

    [[nodiscard]] bool IsSuccess() const noexcept
    {
        return status == EditorContextStatus::Active;
    }
};

using ResourceAvailability = std::function<bool(const DataReference&)>;

[[nodiscard]] NodeKind ResolveNodeKind(std::string_view typeIdentity) noexcept;
[[nodiscard]] EditorTarget DefaultEditorTarget(NodeKind kind) noexcept;
[[nodiscard]] std::string_view EditorTargetTitle(EditorTarget target) noexcept;

class WorkflowEditorSession
{
public:
    WorkflowEditorSession(WorkflowId workflowId, const WorkflowGraph& graph,
        ResourceAvailability resourceAvailability = {});

    [[nodiscard]] const WorkflowEditorContext& Current() const noexcept;
    [[nodiscard]] std::uint64_t Revision() const noexcept;
    [[nodiscard]] NavigationResult SetActiveNode(const NodeId& nodeId);
    [[nodiscard]] NavigationResult SetEditorTarget(EditorTarget target);
    void Clear() noexcept;
    void Reconcile();

    [[nodiscard]] const WorkflowNode* ActiveNode() const noexcept;
    [[nodiscard]] std::optional<ResourceId> ActiveResource() const noexcept;
    [[nodiscard]] WorkflowDisplayContext Display() const;
    [[nodiscard]] const NodeExecutionStatus* ActiveNodeStatus(
        const WorkflowRuntime& runtime) const noexcept;

private:
    [[nodiscard]] NavigationResult Failure(EditorContextStatus status) const;
    [[nodiscard]] bool IsResourceAvailable(
        const DataReference& reference) const;
    [[nodiscard]] static bool RequiresResource(NodeKind kind) noexcept;
    [[nodiscard]] static bool SupportsTarget(
        NodeKind kind, EditorTarget target) noexcept;
    void Commit(WorkflowEditorContext next) noexcept;

    const WorkflowGraph* graph_ = nullptr;
    ResourceAvailability resourceAvailability_;
    WorkflowEditorContext context_;
    std::uint64_t revision_ = 0;
};
}
