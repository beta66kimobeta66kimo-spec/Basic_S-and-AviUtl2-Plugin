#pragma once

#include "WorkflowIdentity.h"

#include <algorithm>
#include <vector>

namespace Workflow
{
// Editor-local selection for a modifier's resolved candidate target set.
// Graph connections remain the candidate authority; this state only narrows
// the current editor operation and never becomes canonical visual state.
class VisualTargetSelection
{
public:
    void Reconcile(std::vector<NodeId> candidates)
    {
        Normalize(candidates);
        std::vector<NodeId> nextSelected;
        for (const NodeId& candidate : candidates)
        {
            const bool known = std::binary_search(
                candidates_.begin(), candidates_.end(), candidate);
            const bool selected = std::binary_search(
                selected_.begin(), selected_.end(), candidate);
            // Newly-connected targets are selected to preserve Gate B's
            // established all-target default. Existing explicit deselection
            // remains stable while the connection stays present.
            if (!known || selected) nextSelected.push_back(candidate);
        }
        candidates_ = std::move(candidates);
        selected_ = std::move(nextSelected);
    }

    [[nodiscard]] bool SetSelected(const NodeId& target, bool selected)
    {
        if (!std::binary_search(candidates_.begin(), candidates_.end(), target))
            return false;
        const auto found = std::lower_bound(selected_.begin(), selected_.end(),
            target);
        if (selected)
        {
            if (found == selected_.end() || *found != target)
                selected_.insert(found, target);
        }
        else if (found != selected_.end() && *found == target)
            selected_.erase(found);
        return true;
    }

    void SelectAll() { selected_ = candidates_; }
    void DeselectAll() { selected_.clear(); }

    [[nodiscard]] bool IsSelected(const NodeId& target) const noexcept
    {
        return std::binary_search(selected_.begin(), selected_.end(), target);
    }

    [[nodiscard]] const std::vector<NodeId>& Candidates() const noexcept
    {
        return candidates_;
    }

    [[nodiscard]] const std::vector<NodeId>& Selected() const noexcept
    {
        return selected_;
    }

private:
    static void Normalize(std::vector<NodeId>& values)
    {
        std::sort(values.begin(), values.end());
        values.erase(std::unique(values.begin(), values.end()), values.end());
    }

    std::vector<NodeId> candidates_;
    std::vector<NodeId> selected_;
};
}
