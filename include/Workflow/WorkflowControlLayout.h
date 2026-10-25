#pragma once

#include <algorithm>
#include <cstddef>

namespace Workflow
{

inline constexpr int kWorkflowComboMinimumVisibleRows = 3;
inline constexpr int kWorkflowComboMaximumVisibleRows = 8;

// A Win32 ComboBox uses its window height for the dropped-list capacity even
// though the closed selector still paints as one native row.  Keep that
// implementation height separate from the logical editor-row height.
[[nodiscard]] inline constexpr int CalculateComboBoxWindowHeight(
    int closedRowHeight, int itemHeight, std::size_t itemCount) noexcept
{
    const int safeClosed = (std::max)(closedRowHeight, 1);
    const int safeItem = (std::max)(itemHeight, 1);
    const int requestedRows = itemCount == 0
        ? kWorkflowComboMinimumVisibleRows
        : static_cast<int>((std::min)(itemCount,
            static_cast<std::size_t>(kWorkflowComboMaximumVisibleRows)));
    const int visibleRows = (std::clamp)(requestedRows, 1,
        kWorkflowComboMaximumVisibleRows);
    return safeClosed + safeItem * visibleRows + 2;
}

} // namespace Workflow
