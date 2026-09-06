#pragma once

#include <algorithm>
#include <cstdint>

namespace Workflow
{
enum class WindowClientRole : std::uint8_t
{
    LegacyEditor,
    WorkflowLauncher
};

struct WindowClientChildPolicy
{
    bool createLegacyControls{};
    bool createOpenWorkflowButton{};
};

constexpr WindowClientChildPolicy ChildPolicyFor(WindowClientRole role) noexcept
{
    return role == WindowClientRole::LegacyEditor
        ? WindowClientChildPolicy{ true, false }
        : WindowClientChildPolicy{ false, true };
}

struct WorkflowLauncherLayout
{
    int x{};
    int y{};
    int width{};
    int height{};
    bool visible{};
};

constexpr int ScaleLauncherMetric(int logicalPixels, unsigned int dpi) noexcept
{
    if (logicalPixels <= 0 || dpi == 0) return 0;
    const std::int64_t scaled =
        static_cast<std::int64_t>(logicalPixels) * dpi + 48;
    return static_cast<int>(scaled / 96);
}

constexpr WorkflowLauncherLayout CalculateWorkflowLauncherLayout(
    int clientWidth, int clientHeight, unsigned int dpi) noexcept
{
    if (clientWidth <= 0 || clientHeight <= 0 || dpi == 0) return {};

    const int desiredMargin = ScaleLauncherMetric(12, dpi);
    const int margin = (std::min)(desiredMargin,
        (std::min)(clientWidth - 1, clientHeight - 1) / 2);
    const int width = (std::max)(clientWidth - margin * 2, 1);
    const int availableHeight = (std::max)(clientHeight - margin * 2, 1);
    const int height = (std::min)(ScaleLauncherMetric(32, dpi),
        availableHeight);
    return { margin, margin, width, height, true };
}

constexpr bool IsOpenWorkflowCommand(WindowClientRole role, int controlId,
    int notificationCode, int openWorkflowButtonId,
    int clickedNotificationCode) noexcept
{
    return role == WindowClientRole::WorkflowLauncher &&
        controlId == openWorkflowButtonId &&
        notificationCode == clickedNotificationCode;
}
}
