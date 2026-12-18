#pragma once

#include "Workflow/WorkflowControlLayout.h"

#include <windows.h>
#include <commctrl.h>

#include <algorithm>
#include <cstddef>
#include <vector>

namespace Workflow
{

// IsWindowVisible() includes ancestor visibility. During Main Editor startup
// the top-level window is still hidden, so it cannot tell whether a child has
// its own WS_VISIBLE bit set. Visibility reconciliation must inspect the child
// style directly or inactive-page controls survive until the parent is shown.
[[nodiscard]] inline bool HasExplicitVisibleStyle(HWND control) noexcept
{
    return control &&
        (GetWindowLongPtrW(control,GWL_STYLE)&WS_VISIBLE)!=0;
}

// Hosted projection roots deliberately have no class background brush or
// WM_PAINT authority. After the final HWND placement snapshot is committed,
// their existing WM_ERASEBKGND owner must restore old/new damage before the
// affected children repaint at their final positions.
inline constexpr UINT kHostedProjectionPresentationFlags =
    RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN;

[[nodiscard]] inline bool IsComboBoxControl(HWND control) noexcept
{
    if (!control) return false;
    wchar_t className[32]{};
    return GetClassNameW(control, className,
        static_cast<int>(std::size(className))) > 0 &&
        _wcsicmp(className, WC_COMBOBOXW) == 0;
}

[[nodiscard]] inline int ComboBoxWindowHeight(HWND control,
    int closedRowHeight) noexcept
{
    if (!IsComboBoxControl(control)) return closedRowHeight;
    const LRESULT count = SendMessageW(control, CB_GETCOUNT, 0, 0);
    const LRESULT nativeItemHeight = SendMessageW(control, CB_GETITEMHEIGHT,
        0, 0);
    const UINT dpi = GetDpiForWindow(control);
    const int fallbackItemHeight = MulDiv(20, dpi ? static_cast<int>(dpi) : 96,
        96);
    return CalculateComboBoxWindowHeight(closedRowHeight,
        nativeItemHeight > 0 ? static_cast<int>(nativeItemHeight)
            : fallbackItemHeight,
        count > 0 ? static_cast<std::size_t>(count) : 0u);
}

// Batches child geometry updates without exposing intermediate positions.
// Callers invalidate the final affected area after Commit(); no polling or
// synchronous intermediate painting is introduced.
struct WindowLayoutCommitResult
{
    bool deferStarted = false;
    bool deferFailed = false;
    bool deferCommitted = false;
    bool fallbackApplied = false;
    bool fallbackSucceeded = true;
    DWORD error = ERROR_SUCCESS;

    [[nodiscard]] bool Succeeded() const noexcept
    {
        return deferCommitted || (fallbackApplied && fallbackSucceeded);
    }
};

// A complete final-placement snapshot. DeferWindowPos failure invalidates the
// native batch; replaying only the current/subsequent controls leaves the
// already-deferred prefix at stale geometry. Keep the whole snapshot so every
// control consumes the same layout revision even when Begin/Defer/End fails.
class WindowLayoutTransaction
{
public:
    explicit WindowLayoutTransaction(int expectedMoves)
    {
        placements_.reserve(static_cast<std::size_t>((std::max)(
            expectedMoves, 1)));
    }

    WindowLayoutTransaction(const WindowLayoutTransaction&) = delete;
    WindowLayoutTransaction& operator=(const WindowLayoutTransaction&) = delete;

    void Move(HWND control, int x, int y, int width, int logicalHeight,
        UINT additionalFlags = 0)
    {
        if (!control) return;
        const int actualHeight = ComboBoxWindowHeight(control,
            (std::max)(logicalHeight, 1));
        const UINT flags = SWP_NOACTIVATE | SWP_NOZORDER | SWP_NOOWNERZORDER |
            SWP_NOCOPYBITS | SWP_NOREDRAW | additionalFlags;
        const Placement next{control, x, y, (std::max)(width, 0),
            actualHeight, flags};
        const auto existing = std::find_if(placements_.begin(),
            placements_.end(), [control](const Placement& placement)
            { return placement.control == control; });
        if (existing != placements_.end()) *existing = next;
        else placements_.push_back(next);
    }

    [[nodiscard]] WindowLayoutCommitResult Commit() noexcept
    {
        if (committed_) return result_;
        committed_ = true;
        if (placements_.empty())
        {
            result_.deferCommitted = true;
            return result_;
        }
        SetLastError(ERROR_SUCCESS);
        HDWP positions = BeginDeferWindowPos(static_cast<int>(
            placements_.size()));
        result_.deferStarted = positions != nullptr;
        if (!positions) result_.error = GetLastError();
        if (positions)
        {
            for (const auto& placement : placements_)
            {
                SetLastError(ERROR_SUCCESS);
                HDWP next = DeferWindowPos(positions, placement.control,
                    nullptr, placement.x, placement.y, placement.width,
                    placement.height, placement.flags);
                if (!next)
                {
                    result_.deferFailed = true;
                    result_.error = GetLastError();
                    positions = nullptr;
                    break;
                }
                positions = next;
            }
            if (!result_.deferFailed)
            {
                SetLastError(ERROR_SUCCESS);
                result_.deferCommitted = EndDeferWindowPos(positions) != FALSE;
                if (!result_.deferCommitted) result_.error = GetLastError();
            }
        }
        result_.fallbackApplied = !result_.deferStarted ||
            result_.deferFailed || !result_.deferCommitted;
        if (result_.fallbackApplied)
            for (const auto& placement : placements_)
                if (!SetWindowPos(placement.control, nullptr, placement.x,
                    placement.y, placement.width, placement.height,
                    placement.flags))
                    result_.fallbackSucceeded = false;
        return result_;
    }

    ~WindowLayoutTransaction() noexcept { (void)Commit(); }

private:
    struct Placement
    {
        HWND control = nullptr;
        int x = 0;
        int y = 0;
        int width = 0;
        int height = 0;
        UINT flags = 0;
    };

    std::vector<Placement> placements_;
    bool committed_ = false;
    WindowLayoutCommitResult result_{};
};

} // namespace Workflow
