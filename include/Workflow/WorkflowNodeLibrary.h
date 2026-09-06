#pragma once

#include "WorkflowCanvasModel.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <vector>

namespace Workflow
{
enum class NodeLibraryCategory : std::size_t
{
    Data,
    Visualization,
    Analysis,
    VisualEditing,
    CompositionOutput,
    Count
};

struct NodeLibraryState
{
    std::array<bool, static_cast<std::size_t>(NodeLibraryCategory::Count)>
        expanded{true, true, true, true, true};
    std::array<double, static_cast<std::size_t>(NodeLibraryCategory::Count)>
        expansionProgress{1.0, 1.0, 1.0, 1.0, 1.0};
    std::array<double, static_cast<std::size_t>(NodeLibraryCategory::Count)>
        transitionStart{1.0, 1.0, 1.0, 1.0, 1.0};
    std::array<int, static_cast<std::size_t>(NodeLibraryCategory::Count)>
        transitionElapsedMs{};
};

struct NodeLibraryRow
{
    NodeLibraryCategory category = NodeLibraryCategory::Data;
    bool categoryHeader = true;
    WorkflowNodeFactoryKind nodeKind = WorkflowNodeFactoryKind::Data;
    int top = 0;
    int height = 0;
};

struct NodeLibraryLayout
{
    std::vector<NodeLibraryRow> rows;
    int contentHeight = 0;
    int viewportHeight = 0;
    int scrollOffset = 0;
    int maximumScroll = 0;
};

[[nodiscard]] inline bool NodeLibraryRowIntersectsViewport(
    const NodeLibraryRow& row, const NodeLibraryLayout& layout) noexcept
{
    const int visibleTop = row.top - layout.scrollOffset;
    return row.height > 0 && visibleTop < layout.viewportHeight &&
        visibleTop + row.height > 0;
}

[[nodiscard]] constexpr std::size_t NodeLibraryCategoryIndex(
    NodeLibraryCategory category) noexcept
{
    return static_cast<std::size_t>(category);
}

inline void BeginNodeLibraryCategoryTransition(NodeLibraryState& state,
    NodeLibraryCategory category, bool expanded) noexcept
{
    const std::size_t index = NodeLibraryCategoryIndex(category);
    if (index >= state.expanded.size() || state.expanded[index] == expanded)
        return;
    state.transitionStart[index] = state.expansionProgress[index];
    state.transitionElapsedMs[index] = 0;
    state.expanded[index] = expanded;
}

inline void ToggleNodeLibraryCategory(NodeLibraryState& state,
    NodeLibraryCategory category) noexcept
{
    const std::size_t index = NodeLibraryCategoryIndex(category);
    if (index < state.expanded.size())
        BeginNodeLibraryCategoryTransition(state, category,
            !state.expanded[index]);
}

[[nodiscard]] inline double EaseOutNodeLibraryTransition(double value) noexcept
{
    value = (std::clamp)(value, 0.0, 1.0);
    const double inverse = 1.0 - value;
    return 1.0 - inverse * inverse * inverse;
}

// Returns true while at least one category still needs another presentation
// tick. This is pure view state; category membership and node creation are
// never animated or mutated.
[[nodiscard]] inline bool AdvanceNodeLibraryTransitions(
    NodeLibraryState& state, int elapsedMs, int durationMs = 150) noexcept
{
    const int safeElapsed = (std::max)(elapsedMs, 0);
    const int safeDuration = (std::max)(durationMs, 1);
    bool active = false;
    for (std::size_t index = 0; index < state.expanded.size(); ++index)
    {
        const double target = state.expanded[index] ? 1.0 : 0.0;
        if (state.expansionProgress[index] == target) continue;
        state.transitionElapsedMs[index] = (std::min)(safeDuration,
            state.transitionElapsedMs[index] + safeElapsed);
        const double eased = EaseOutNodeLibraryTransition(
            static_cast<double>(state.transitionElapsedMs[index]) /
            static_cast<double>(safeDuration));
        state.expansionProgress[index] = state.transitionStart[index] +
            (target - state.transitionStart[index]) * eased;
        if (state.transitionElapsedMs[index] >= safeDuration)
            state.expansionProgress[index] = target;
        else active = true;
    }
    return active;
}

[[nodiscard]] inline std::vector<WorkflowNodeFactoryKind>
NodeKindsForLibraryCategory(NodeLibraryCategory category)
{
    switch (category)
    {
    case NodeLibraryCategory::Data:
        return {WorkflowNodeFactoryKind::Data,
            WorkflowNodeFactoryKind::MatrixSource,
            WorkflowNodeFactoryKind::MatrixOperation};
    case NodeLibraryCategory::Visualization:
        return {WorkflowNodeFactoryKind::Chart,
            WorkflowNodeFactoryKind::Function,
            WorkflowNodeFactoryKind::Heatmap};
    case NodeLibraryCategory::Analysis:
        return {WorkflowNodeFactoryKind::StatisticalAnalysis};
    case NodeLibraryCategory::VisualEditing:
        return {WorkflowNodeFactoryKind::Style,
            WorkflowNodeFactoryKind::Animation,
            WorkflowNodeFactoryKind::Transition};
    case NodeLibraryCategory::CompositionOutput:
        return {WorkflowNodeFactoryKind::Composite,
            WorkflowNodeFactoryKind::Output};
    default:
        return {};
    }
}

// Pure layout authority. Empty categories still have a header so the future
// analytical-node architecture can be exposed without inventing placeholder
// nodes or changing node-creation semantics.
[[nodiscard]] inline NodeLibraryLayout CalculateNodeLibraryLayout(
    int viewportHeight, int dpi, const NodeLibraryState& state,
    int requestedScrollOffset)
{
    const int safeDpi = dpi > 0 ? dpi : 96;
    const auto scale = [safeDpi](int value)
    {
        return (value * safeDpi + 48) / 96;
    };
    NodeLibraryLayout result;
    result.viewportHeight = (std::max)(viewportHeight, 0);
    const int headerHeight = scale(28);
    const int nodeHeight = scale(30);
    const int gap = scale(5);
    int cursor = 0;
    for (std::size_t index = 0;
        index < static_cast<std::size_t>(NodeLibraryCategory::Count); ++index)
    {
        const auto category = static_cast<NodeLibraryCategory>(index);
        result.rows.push_back({category, true,
            WorkflowNodeFactoryKind::Data, cursor, headerHeight});
        cursor += headerHeight + gap;
        const auto kinds = NodeKindsForLibraryCategory(category);
        const int fullGroupHeight = kinds.empty() ? 0 :
            static_cast<int>(kinds.size()) * (nodeHeight + gap);
        int visibleGroupHeight = static_cast<int>(std::lround(
            static_cast<double>(fullGroupHeight) *
            (std::clamp)(state.expansionProgress[index], 0.0, 1.0)));
        int groupOffset = 0;
        for (const WorkflowNodeFactoryKind kind : kinds)
        {
            const int visibleHeight = (std::clamp)(
                visibleGroupHeight - groupOffset, 0, nodeHeight);
            if (visibleHeight > 0)
                result.rows.push_back({category, false, kind,
                    cursor + groupOffset, visibleHeight});
            groupOffset += nodeHeight + gap;
        }
        cursor += visibleGroupHeight;
        cursor += gap;
    }
    result.contentHeight = (std::max)(cursor - gap, 0);
    result.maximumScroll = (std::max)(
        result.contentHeight - result.viewportHeight, 0);
    result.scrollOffset = (std::clamp)(requestedScrollOffset,
        0, result.maximumScroll);
    return result;
}
}
