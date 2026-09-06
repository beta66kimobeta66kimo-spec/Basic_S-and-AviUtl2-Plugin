#pragma once

#include "WorkflowEditorContext.h"

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace Workflow
{
using WorkflowWorkspaceTabId = std::uint64_t;

struct WorkflowWorkspaceTab
{
    WorkflowWorkspaceTabId id = 0;
    std::optional<NodeId> nodeId;
    EditorTarget pageKind = EditorTarget::None;
    std::string title;
    bool closable = true;

    auto operator<=>(const WorkflowWorkspaceTab&) const = default;
};

class WorkflowWorkspaceTabs
{
public:
    static constexpr WorkflowWorkspaceTabId kWorkflowTabId = 1;

    explicit WorkflowWorkspaceTabs(std::string workflowTitle = "Workflow");

    [[nodiscard]] const std::vector<WorkflowWorkspaceTab>& Tabs() const noexcept;
    [[nodiscard]] WorkflowWorkspaceTabId ActiveId() const noexcept;
    [[nodiscard]] const WorkflowWorkspaceTab* ActiveTab() const noexcept;
    [[nodiscard]] bool IsWorkflowActive() const noexcept;

    [[nodiscard]] WorkflowWorkspaceTabId OpenOrActivate(const NodeId& nodeId,
        EditorTarget pageKind, std::string title);
    [[nodiscard]] bool Activate(WorkflowWorkspaceTabId tabId) noexcept;
    [[nodiscard]] bool Close(WorkflowWorkspaceTabId tabId) noexcept;
    [[nodiscard]] bool ActivateNext(bool reverse = false) noexcept;
    void SetWorkflowTitle(std::string title);
    [[nodiscard]] std::size_t RenameNode(
        const NodeId& nodeId, std::string title);
    [[nodiscard]] std::size_t RemoveNode(const NodeId& nodeId) noexcept;

private:
    [[nodiscard]] std::size_t FindIndex(WorkflowWorkspaceTabId tabId) const noexcept;

    std::vector<WorkflowWorkspaceTab> tabs_;
    WorkflowWorkspaceTabId activeId_ = kWorkflowTabId;
    WorkflowWorkspaceTabId nextId_ = kWorkflowTabId + 1;
};
}
