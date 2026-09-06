#include "Workflow/WorkflowWorkspaceTabs.h"

#include <algorithm>
#include <limits>
#include <utility>

namespace Workflow
{
namespace
{
constexpr std::size_t kMissing = (std::numeric_limits<std::size_t>::max)();
}

WorkflowWorkspaceTabs::WorkflowWorkspaceTabs(std::string workflowTitle)
{
    tabs_.push_back({kWorkflowTabId, std::nullopt, EditorTarget::None,
        std::move(workflowTitle), false});
}

const std::vector<WorkflowWorkspaceTab>& WorkflowWorkspaceTabs::Tabs() const noexcept
{
    return tabs_;
}

WorkflowWorkspaceTabId WorkflowWorkspaceTabs::ActiveId() const noexcept
{
    return activeId_;
}

const WorkflowWorkspaceTab* WorkflowWorkspaceTabs::ActiveTab() const noexcept
{
    const std::size_t index = FindIndex(activeId_);
    return index == kMissing ? nullptr : &tabs_[index];
}

bool WorkflowWorkspaceTabs::IsWorkflowActive() const noexcept
{
    return activeId_ == kWorkflowTabId;
}

WorkflowWorkspaceTabId WorkflowWorkspaceTabs::OpenOrActivate(
    const NodeId& nodeId, EditorTarget pageKind, std::string title)
{
    const auto found = std::find_if(tabs_.begin() + 1, tabs_.end(),
        [&](const WorkflowWorkspaceTab& tab)
        {
            return tab.nodeId == std::optional<NodeId>{nodeId} &&
                tab.pageKind == pageKind;
        });
    if (found != tabs_.end())
    {
        if (!title.empty()) found->title = std::move(title);
        activeId_ = found->id;
        return found->id;
    }
    const WorkflowWorkspaceTabId id = nextId_++;
    tabs_.push_back({id, nodeId, pageKind, std::move(title), true});
    activeId_ = id;
    return id;
}

bool WorkflowWorkspaceTabs::Activate(WorkflowWorkspaceTabId tabId) noexcept
{
    if (FindIndex(tabId) == kMissing) return false;
    activeId_ = tabId;
    return true;
}

bool WorkflowWorkspaceTabs::Close(WorkflowWorkspaceTabId tabId) noexcept
{
    const std::size_t index = FindIndex(tabId);
    if (index == kMissing || !tabs_[index].closable) return false;
    const bool active = activeId_ == tabId;
    tabs_.erase(tabs_.begin() + static_cast<std::ptrdiff_t>(index));
    if (active)
    {
        const std::size_t replacement = (std::min)(index, tabs_.size() - 1);
        activeId_ = tabs_[replacement].id;
    }
    return true;
}

bool WorkflowWorkspaceTabs::ActivateNext(bool reverse) noexcept
{
    if (tabs_.size() < 2) return false;
    const std::size_t current = FindIndex(activeId_);
    if (current == kMissing) return false;
    const std::size_t next = reverse
        ? (current == 0 ? tabs_.size() - 1 : current - 1)
        : (current + 1) % tabs_.size();
    activeId_ = tabs_[next].id;
    return true;
}

void WorkflowWorkspaceTabs::SetWorkflowTitle(std::string title)
{
    tabs_.front().title = std::move(title);
}

std::size_t WorkflowWorkspaceTabs::RenameNode(
    const NodeId& nodeId, std::string title)
{
    std::size_t count = 0;
    for (auto& tab : tabs_)
    {
        if (tab.nodeId != std::optional<NodeId>{nodeId}) continue;
        tab.title = title;
        ++count;
    }
    return count;
}

std::size_t WorkflowWorkspaceTabs::RemoveNode(const NodeId& nodeId) noexcept
{
    std::vector<WorkflowWorkspaceTabId> removed;
    for (const auto& tab : tabs_)
        if (tab.nodeId == std::optional<NodeId>{nodeId}) removed.push_back(tab.id);
    for (const auto id : removed) (void)Close(id);
    return removed.size();
}

std::size_t WorkflowWorkspaceTabs::FindIndex(
    WorkflowWorkspaceTabId tabId) const noexcept
{
    const auto found = std::find_if(tabs_.begin(), tabs_.end(),
        [&](const WorkflowWorkspaceTab& tab) { return tab.id == tabId; });
    return found == tabs_.end() ? kMissing :
        static_cast<std::size_t>(found - tabs_.begin());
}
}
