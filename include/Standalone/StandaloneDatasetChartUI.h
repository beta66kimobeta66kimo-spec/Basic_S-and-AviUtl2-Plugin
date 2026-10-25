#pragma once

#include "Application/EditorApplicationServices.h"
#include "UIStrings.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>

namespace StandaloneDatasetChartUI
{
enum class Page : std::size_t
{
    Mapping,
    Series,
    DataViews,
    ChartOptions
};

inline constexpr std::array<Page, 4> kPages{
    Page::Mapping, Page::Series, Page::DataViews, Page::ChartOptions};

[[nodiscard]] inline constexpr std::array<const wchar_t*, 4> TabLabels(
    UILanguage language) noexcept
{
    return language == UILanguage::TraditionalChinese
        ? std::array<const wchar_t*, 4>{
            L"\u8cc7\u6599\u4f86\u6e90\u8207\u5c0d\u61c9",
            L"\u6578\u5217\u8207\u5448\u73fe",
            L"\u8cc7\u6599\u6aa2\u8996\u8207\u8f49\u5834",
            L"\u5716\u8868\u7279\u5b9a\u9078\u9805"}
        : std::array<const wchar_t*, 4>{L"Data Source & Mapping",
            L"Series & Presentation", L"Data Views & Transitions",
            L"Chart-Specific Options"};
}

[[nodiscard]] inline constexpr bool IsPageControlVisible(
    Page active, Page owner) noexcept
{
    return active == owner;
}

struct ControlRectangle
{
    int x = 0, y = 0, width = 0, height = 0;
    [[nodiscard]] constexpr int Right() const noexcept { return x + width; }
    [[nodiscard]] constexpr int Bottom() const noexcept { return y + height; }
    [[nodiscard]] constexpr bool HasPositiveArea() const noexcept
    { return width > 0 && height > 0; }
};

[[nodiscard]] inline constexpr bool Overlaps(
    const ControlRectangle& left, const ControlRectangle& right) noexcept
{
    return left.x < right.Right() && right.x < left.Right() &&
        left.y < right.Bottom() && right.y < left.Bottom();
}

struct FieldRowGeometry
{
    ControlRectangle label;
    ControlRectangle control;
    int nextY = 0;
};

// A ComboBox HWND includes popup capacity in its window height. EDIT fields
// must remain one row; conflating these values caused the PR #102 dialog's
// large white overlap below Duration and Histogram bins.
[[nodiscard]] inline constexpr FieldRowGeometry CalculateFieldRow(
    int left, int right, int y, int labelWidth, int rowHeight, int gap,
    int dropdownCapacity, bool comboBox) noexcept
{
    return {{left, y, labelWidth - gap, rowHeight},
        {left + labelWidth, y, right - left - labelWidth,
            comboBox ? rowHeight + dropdownCapacity : rowHeight},
        y + rowHeight + gap};
}

struct PipelineActivity
{
    bool derived = false;
    bool filtered = false;
    bool grouped = false;
};

[[nodiscard]] inline constexpr PipelineActivity ActivePipelineStages(
    DataModel::DatasetChartSource source) noexcept
{
    using Source = DataModel::DatasetChartSource;
    switch (source)
    {
    case Source::Original: return {};
    case Source::Derived: return {true, false, false};
    case Source::Filtered: return {true, true, false};
    case Source::GroupedAggregated: return {true, true, true};
    }
    return {};
}

struct DialogModel
{
    Application::EditorStateSession::DatasetChartState candidate;
    Page activePage = Page::Mapping;
    void SelectPage(Page page) noexcept { activePage = page; }
};

// Native ComboBox item data carries this non-zero token, never a display
// string or an implicit dataset-column position.  Resolving the token through
// the dialog's immutable choice-ID table keeps the visible label and the
// stable Dataset column identity bound together across source rebuilds.
[[nodiscard]] inline constexpr std::intptr_t EncodeColumnChoiceToken(
    std::size_t index) noexcept
{
    return static_cast<std::intptr_t>(index + 1);
}

[[nodiscard]] inline constexpr std::optional<std::size_t>
DecodeColumnChoiceToken(std::intptr_t token, std::size_t choiceCount) noexcept
{
    if (token <= 0) return std::nullopt;
    const auto index = static_cast<std::size_t>(token - 1);
    if (index >= choiceCount) return std::nullopt;
    return index;
}

[[nodiscard]] inline std::optional<std::string_view> ResolveColumnChoiceId(
    std::span<const std::string> choiceIds, std::intptr_t token) noexcept
{
    const auto index = DecodeColumnChoiceToken(token, choiceIds.size());
    if (!index || choiceIds[*index].empty()) return std::nullopt;
    return choiceIds[*index];
}

// Report-view columns use measured Unicode content, then add DPI-scaled
// padding. The upper bound keeps a single long label from consuming the
// viewport; the ListView's horizontal scrollbar exposes remaining columns.
[[nodiscard]] inline constexpr int CalculatePreviewColumnWidth(
    int measuredTextWidth, int dpi) noexcept
{
    const int safeDpi = dpi > 0 ? dpi : 96;
    const int minimum = 88 * safeDpi / 96;
    const int maximum = 280 * safeDpi / 96;
    const int padded = measuredTextWidth + 28 * safeDpi / 96;
    return (std::max)(minimum, (std::min)(maximum, padded));
}
}
