#pragma once

#include "EditorState.h"
#include "InspectorLayoutState.h"
#include "UIStrings.h"
#include "Workflow/WorkflowControlLayout.h"
#include "Workflow/WorkflowWorkspaceUI.h"

#include <algorithm>
#include <array>
#include <string_view>

enum class StandaloneInspectorPage
{
    Data,
    Chart,
    Analysis,
    Animation,
    Presentation
};

enum class StandaloneDarkTextRole
{
    InspectorLabel,
    Edit,
    Button,
    ComboItem,
    AxisTitleColorControl
};

// All Standalone Win32 controls consume the existing WorkspaceUI palette.
// The role is explicit so native-control additions cannot silently fall back
// to the operating-system light-theme text color.
[[nodiscard]] inline Workflow::WorkspaceUI::Color
ResolveStandaloneDarkTextColor(StandaloneDarkTextRole,
    bool enabled = true, bool error = false) noexcept
{
    if (error) return Workflow::WorkspaceUI::Current::Error;
    return enabled ? Workflow::WorkspaceUI::Current::Text :
        Workflow::WorkspaceUI::Current::DisabledText;
}

// Common Controls v6 themed checkboxes may paint their own system-theme text
// and ignore WM_CTLCOLORBTN.  They retain native check semantics, but opt out
// of system visual theming so the parent dark-palette paint contract wins.
[[nodiscard]] inline constexpr bool ShouldDisableSystemButtonTheme(
    bool semanticCheckbox, bool ownerDraw) noexcept
{
    return semanticCheckbox && !ownerDraw;
}

// UI choices are views over the existing EditorState chart/polar fields. No
// standalone chart enum or chart state is introduced.
struct StandaloneChartChoice
{
    UIStringKey label = UIStringKey::Bar;
    int chartType = 0;
    int polarStyle = 0;
    std::wstring_view explicitLabel{};
};

inline constexpr std::array kStandaloneChartChoices{
    StandaloneChartChoice{UIStringKey::Bar, 0, 0},
    StandaloneChartChoice{UIStringKey::Line, 1, 0},
    StandaloneChartChoice{UIStringKey::Scatter, 2, 0},
    StandaloneChartChoice{UIStringKey::Pie, 3, 0},
    StandaloneChartChoice{UIStringKey::Rose, 3, 1},
    StandaloneChartChoice{UIStringKey::BoxPlot, 4, 0},
    StandaloneChartChoice{UIStringKey::Heatmap, 5, 0},
    StandaloneChartChoice{UIStringKey::NormalDistribution, 6, 0},
    StandaloneChartChoice{UIStringKey::Line, 7, 0, L"Area"},
    StandaloneChartChoice{UIStringKey::Line, 8, 0, L"Stacked Area"},
    StandaloneChartChoice{UIStringKey::BoxPlot, 9, 0, L"Violin"},
    StandaloneChartChoice{UIStringKey::Heatmap, 10, 0, L"Correlation Matrix"},
    StandaloneChartChoice{UIStringKey::Scatter, 11, 0, L"Residual"},
    StandaloneChartChoice{UIStringKey::Scatter, 12, 0, L"Error Bar"},
};

[[nodiscard]] inline std::wstring_view StandaloneChartChoiceLabel(
    const StandaloneChartChoice& choice) noexcept
{
    return choice.explicitLabel.empty() ? GetString(choice.label) :
        choice.explicitLabel;
}

[[nodiscard]] inline constexpr bool ApplyStandaloneChartChoice(
    EditorState& state, std::size_t choiceIndex) noexcept
{
    if (choiceIndex >= kStandaloneChartChoices.size()) return false;
    const auto& choice = kStandaloneChartChoices[choiceIndex];
    state.chartType = choice.chartType;
    state.polarStyle = choice.polarStyle;
    return true;
}

[[nodiscard]] inline constexpr std::size_t StandaloneChartChoiceIndex(
    const EditorState& state) noexcept
{
    for (std::size_t index = 0; index < kStandaloneChartChoices.size(); ++index)
    {
        const auto& choice = kStandaloneChartChoices[index];
        if (choice.chartType == state.chartType &&
            (state.chartType != 3 || choice.polarStyle == state.polarStyle))
            return index;
    }
    return 0;
}

inline constexpr int kStandaloneComboItemHeight = 24;
// Active playback asks Windows for bounded presentation opportunities at up
// to roughly 120 Hz.  This is not an animation clock; progress comes from the
// monotonic elapsed-time controller and idle has no timer.
inline constexpr int kStandaloneActiveRefreshIntervalMs = 8;

struct StandaloneDashboardChromeVisibility
{
    bool showTimelineToggle = false;
    bool showTimelinePanel = false;
    bool requiresLayoutCommit = false;
};

// Dashboard availability is candidate-derived presentation state.  Native
// control visibility is sampled only to decide whether the existing Main
// Window layout must be committed again; it is never a second state authority.
[[nodiscard]] inline constexpr StandaloneDashboardChromeVisibility
ResolveStandaloneDashboardChromeVisibility(bool dashboardAvailable,
    bool timelineExpanded, bool timelineToggleVisible,
    bool timelinePanelVisible) noexcept
{
    const bool showPanel = dashboardAvailable && timelineExpanded;
    return {dashboardAvailable, showPanel,
        timelineToggleVisible != dashboardAvailable ||
        timelinePanelVisible != showPanel};
}

[[nodiscard]] inline constexpr int StandaloneComboDropHeight(
    std::size_t itemCount) noexcept
{
    return Workflow::CalculateComboBoxWindowHeight(
        kStandaloneComboItemHeight, kStandaloneComboItemHeight, itemCount);
}

struct StandaloneRect
{
    int left = 0, top = 0, right = 0, bottom = 0;
    [[nodiscard]] constexpr int Width() const noexcept { return right - left; }
    [[nodiscard]] constexpr int Height() const noexcept { return bottom - top; }
};

struct MindMapWorkspaceLayout
{
    StandaloneRect toolbar;
    StandaloneRect canvasViewport;
    StandaloneRect inspectorPanel;
    StandaloneRect inspectorContentViewport;
};

// One geometry authority for Mind Map paint, child HWND layout, scrolling and
// hit testing.  On narrow windows the Inspector yields width to a bounded
// canvas instead of extending controls beyond its painted surface.
[[nodiscard]] inline constexpr MindMapWorkspaceLayout
CalculateMindMapWorkspaceLayout(StandaloneRect client, int toolbarHeight,
    double inspectorReveal, int dpi = 96) noexcept
{
    const int safeDpi = dpi > 0 ? dpi : 96;
    const auto scaled = [safeDpi](int value) noexcept
        { return (value * safeDpi + 48) / 96; };
    const int contentTop = (std::clamp)(toolbarHeight, client.top, client.bottom);
    const int availableWidth = (std::max)(0, client.Width());
    const int minimumCanvas = scaled(240);
    const int desiredPanel = scaled(320);
    const int fullPanel=(std::min)(desiredPanel,
        (std::max)(0,availableWidth-minimumCanvas));
    const int panelWidth=static_cast<int>(fullPanel*
        std::clamp(inspectorReveal,0.0,1.0)+0.5);
    MindMapWorkspaceLayout result;
    result.toolbar = {client.left, client.top, client.right, contentTop};
    result.canvasViewport = {client.left, contentTop,
        client.right - panelWidth, client.bottom};
    result.inspectorPanel = {client.right - panelWidth, contentTop,
        client.right, client.bottom};
    const int padding = (std::min)(scaled(12), panelWidth / 4);
    result.inspectorContentViewport = {
        result.inspectorPanel.left + padding,
        (std::min)(result.inspectorPanel.bottom,
            result.inspectorPanel.top + padding),
        (std::max)(result.inspectorPanel.left + padding,
            result.inspectorPanel.right - padding),
        (std::max)(result.inspectorPanel.top + padding,
            result.inspectorPanel.bottom - padding)};
    return result;
}

[[nodiscard]] inline constexpr bool IsMindMapRectContained(
    StandaloneRect inner, StandaloneRect outer) noexcept
{
    return inner.left >= outer.left && inner.top >= outer.top &&
        inner.right <= outer.right && inner.bottom <= outer.bottom;
}

struct StandaloneInspectorChromeLayout
{
    StandaloneRect header;
    StandaloneRect contentViewport;
    StandaloneRect status;
    StandaloneRect footer;
};

// Main Inspector contract: the title/header and Apply footer remain fixed;
// only page content scrolls. Status is fixed immediately above the footer so
// content can never occupy either reserved region.
[[nodiscard]] inline StandaloneInspectorChromeLayout
CalculateStandaloneInspectorChromeLayout(StandaloneRect inspector,
    StandaloneRect footer, int scalePercent = 100) noexcept
{
    const auto scaled = [scalePercent](int value) noexcept
        { return value * scalePercent / 100; };
    StandaloneInspectorChromeLayout result;
    result.header = {inspector.left, inspector.top, inspector.right,
        (std::min)(inspector.bottom, inspector.top + scaled(46))};
    result.footer = footer;
    const int statusBottom = (std::max)(result.header.bottom,
        footer.top - scaled(8));
    result.status = {inspector.left + scaled(14),
        (std::max)(result.header.bottom, statusBottom - scaled(44)),
        inspector.right - scaled(14), statusBottom};
    result.contentViewport = {inspector.left + scaled(8),
        (std::min)(inspector.bottom, inspector.top + scaled(50)),
        inspector.right - scaled(8),
        (std::max)(inspector.top + scaled(50),
            result.status.top - scaled(8))};
    return result;
}

[[nodiscard]] inline InspectorScrollState ResolveStandaloneInspectorScroll(
    int contentTop, int contentBottom, const StandaloneRect& viewport,
    int requestedPosition) noexcept
{
    return ResolveInspectorScrollState(
        (std::max)(contentBottom - contentTop, 0), viewport.Height(),
        requestedPosition);
}

[[nodiscard]] inline constexpr bool IsFullyInside(
    const StandaloneRect& inner, const StandaloneRect& outer) noexcept
{
    return inner.left >= outer.left && inner.right <= outer.right &&
        inner.top >= outer.top && inner.bottom <= outer.bottom;
}

struct StandaloneDataPageLayout
{
    StandaloneRect label;
    StandaloneRect editor;
    StandaloneRect importButton;
    StandaloneRect workflowImportButton;
};

[[nodiscard]] inline StandaloneDataPageLayout CalculateStandaloneDataPageLayout(
    StandaloneRect inspector, int scalePercent = 100) noexcept
{
    const auto scaled = [scalePercent](int value) noexcept
        { return value * scalePercent / 100; };
    const int x = inspector.left + scaled(14);
    const int width = (std::max)(0, inspector.Width() - scaled(28));
    int y = inspector.top + scaled(54);
    StandaloneDataPageLayout result;
    result.label = {x, y, x + width, y + scaled(18)};
    y = result.label.bottom + scaled(3);
    const int reservedBelow = scaled(27 + 7 + 27 + 9 + 44 + 14);
    const int available = (std::max)(scaled(80), inspector.bottom - y - reservedBelow);
    const int editorHeight = (std::min)(scaled(180), available);
    result.editor = {x, y, x + width, y + editorHeight};
    y = result.editor.bottom + scaled(9);
    result.importButton = {x, y, x + width, y + scaled(27)};
    y = result.importButton.bottom + scaled(7);
    result.workflowImportButton = {x, y, x + width, y + scaled(27)};
    return result;
}
