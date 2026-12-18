#pragma once

#include "Application/DatasetRegistry.h"
#include "Workflow/WorkflowWorkspaceUI.h"

#include <algorithm>
#include <cwctype>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace Standalone::DatasetManagerPresentation
{
[[nodiscard]] inline std::wstring SuggestedDisplayName(
    const std::filesystem::path& sourcePath)
{
    auto result = sourcePath.stem().wstring();
    return result.empty() ? L"Imported Dataset" : result;
}

struct Rect
{
    int left = 0;
    int top = 0;
    int right = 0;
    int bottom = 0;
    [[nodiscard]] int Width() const noexcept { return right - left; }
    [[nodiscard]] int Height() const noexcept { return bottom - top; }
};

struct Layout
{
    Rect list;
    Rect name;
    std::vector<Rect> actions;
    Rect status;
    Rect apply;
    Rect cancel;
};

[[nodiscard]] inline int ScalePixel(int value, unsigned dpi) noexcept
{
    return static_cast<int>((static_cast<long long>(value) *
        static_cast<long long>(dpi ? dpi : 96) + 48) / 96);
}

// The footer owns its space first; the list consumes the remaining height.
// This prevents wrapped action rows from covering status or Apply/Cancel.
[[nodiscard]] inline Layout ComputeLayout(int width, int height, unsigned dpi,
    std::size_t actionCount)
{
    const int margin = ScalePixel(14, dpi);
    const int gap = ScalePixel(8, dpi);
    const int row = ScalePixel(Workflow::WorkspaceUI::Current::metrics.controlHeight, dpi);
    const int button = ScalePixel(104, dpi);
    const int minimumList = ScalePixel(120, dpi);
    const int usableWidth = (std::max)(0, width - margin * 2);
    const int columns = (std::max)(1, (usableWidth + gap) /
        ((std::max)(button, 1) + gap));
    const int actionRows = static_cast<int>((actionCount + columns - 1) /
        static_cast<std::size_t>(columns));
    const int actionHeight = actionRows > 0 ? actionRows * row +
        (actionRows - 1) * gap : 0;

    Layout result;
    const int footerTop = height - margin - row;
    result.cancel = {width - margin - button, footerTop,
        width - margin, footerTop + row};
    result.apply = {result.cancel.left - gap - button, footerTop,
        result.cancel.left - gap, footerTop + row};
    result.status = {margin, footerTop - gap - row * 2,
        width - margin, footerTop - gap};
    const int actionTop = result.status.top - gap - actionHeight;
    result.actions.reserve(actionCount);
    for (std::size_t index = 0; index < actionCount; ++index)
    {
        const int column = static_cast<int>(index) % columns;
        const int actionRow = static_cast<int>(index) / columns;
        const int left = margin + column * (button + gap);
        result.actions.push_back({left, actionTop + actionRow * (row + gap),
            (std::min)(left + button, width - margin),
            actionTop + actionRow * (row + gap) + row});
    }
    result.name = {margin, actionTop - gap - row, width - margin,
        actionTop - gap};
    result.list = {margin, margin, width - margin,
        (std::max)(margin + minimumList, result.name.top - gap)};
    return result;
}

[[nodiscard]] inline std::optional<Application::DatasetId> ResolveSelection(
    const std::vector<Application::DatasetId>& orderedIds,
    const std::optional<Application::DatasetId>& preferred,
    const std::optional<Application::DatasetId>& active)
{
    const auto contains = [&](const Application::DatasetId& id)
    { return std::find(orderedIds.begin(), orderedIds.end(), id) !=
        orderedIds.end(); };
    if (preferred && contains(*preferred)) return preferred;
    if (active && contains(*active)) return active;
    if (!orderedIds.empty()) return orderedIds.front();
    return std::nullopt;
}

[[nodiscard]] inline std::wstring UniqueDisplayName(
    const Application::DatasetRegistry& registry, std::wstring requested)
{
    if (requested.empty()) requested = L"Imported Dataset";
    const auto folded = [](std::wstring_view value)
    {
        std::wstring result(value);
        std::transform(result.begin(), result.end(), result.begin(),
            [](wchar_t ch) { return static_cast<wchar_t>(std::towlower(ch)); });
        return result;
    };
    const auto exists = [&](std::wstring_view candidate)
    {
        const auto expected = folded(candidate);
        for (const auto& [id, record] : registry.Records())
        {
            (void)id;
            if (folded(record.displayName) == expected) return true;
        }
        return false;
    };
    if (!exists(requested)) return requested;
    for (std::size_t suffix = 2;; ++suffix)
    {
        auto candidate = requested + L" (" + std::to_wstring(suffix) + L")";
        if (!exists(candidate)) return candidate;
    }
}
}
