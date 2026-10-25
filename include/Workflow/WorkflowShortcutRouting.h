#pragma once

#include <cstdint>

namespace Workflow
{
enum class WorkflowShortcutCommand : std::uint8_t
{
    None,
    ActivateNextTab,
    ActivatePreviousTab,
    CloseTab,
    Undo,
    Redo
};

// Pure focus/routing policy shared by the Workflow window and focused tests.
// Key values use the Win32 virtual-key numeric contract without importing the
// Host or Win32 headers into Core-facing tests.
[[nodiscard]] constexpr WorkflowShortcutCommand ResolveWorkflowShortcut(
    bool control, bool shift, std::uint32_t virtualKey,
    bool nativeTextInputFocused) noexcept
{
    if (!control) return WorkflowShortcutCommand::None;
    if (virtualKey == 0x09u) return shift
        ? WorkflowShortcutCommand::ActivatePreviousTab
        : WorkflowShortcutCommand::ActivateNextTab;
    if (virtualKey == static_cast<std::uint32_t>('W'))
        return WorkflowShortcutCommand::CloseTab;
    if (nativeTextInputFocused) return WorkflowShortcutCommand::None;
    if (virtualKey == static_cast<std::uint32_t>('Z'))
        return shift ? WorkflowShortcutCommand::Redo
            : WorkflowShortcutCommand::Undo;
    if (virtualKey == static_cast<std::uint32_t>('Y'))
        return WorkflowShortcutCommand::Redo;
    return WorkflowShortcutCommand::None;
}
}
