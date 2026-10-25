#pragma once

#include "Application/EditorApplicationServices.h"
#include "DatasetStatistics.h"
#include "UIStrings.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include <optional>
#include <array>
#include <cmath>
#include <iomanip>
#include <sstream>
#include <string>
#include <vector>

namespace StandaloneDataOperationsUI
{
enum class Page : std::size_t
{
    Statistics,
    Filtering,
    Grouping,
    Derived
};

inline constexpr std::array<Page, 4> kPages{
    Page::Statistics, Page::Filtering, Page::Grouping, Page::Derived};

[[nodiscard]] inline constexpr std::array<const wchar_t*, 4> TabLabels(
    UILanguage language) noexcept
{
    return language == UILanguage::TraditionalChinese
        ? std::array<const wchar_t*, 4>{L"\u6558\u8ff0\u7d71\u8a08", L"\u7be9\u9078",
            L"\u5206\u7d44\u8207\u5f59\u7e3d", L"\u884d\u751f\u6b04\u4f4d"}
        : std::array<const wchar_t*, 4>{L"Descriptive Statistics", L"Filtering",
            L"Grouping & Aggregation", L"Derived Columns"};
}

[[nodiscard]] inline constexpr bool IsPageControlVisible(
    Page activePage, Page controlPage) noexcept
{
    return activePage == controlPage;
}

struct ControlRectangle
{
    int x = 0;
    int y = 0;
    int width = 0;
    int height = 0;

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

// ComboBox HWND height includes popup capacity. A single-line EDIT must remain
// exactly one closed row; sharing the ComboBox height caused Hotfix B's large
// dark rectangle to cover the Derived operation list.
[[nodiscard]] inline constexpr FieldRowGeometry CalculateFieldRow(
    int pageLeft, int pageRight, int y, int labelWidth, int rowHeight,
    int gap, int dropdownCapacity, bool comboBox) noexcept
{
    return {{pageLeft, y, labelWidth - gap, rowHeight},
        {pageLeft + labelWidth, y, pageRight - pageLeft - labelWidth,
            comboBox ? rowHeight + dropdownCapacity : rowHeight},
        y + rowHeight + gap};
}

struct DialogModel
{
    Application::EditorStateSession::DatasetChartState candidate;
    Page activePage = Page::Statistics;

    void SelectPage(Page page) noexcept { activePage = page; }
};

struct StatisticsValue
{
    enum class Field
    {
        Total, Valid, Missing, NonFinite, Sum, Mean, Median, Minimum,
        Maximum, Range, PopulationVariance, SampleVariance,
        PopulationStandardDeviation, SampleStandardDeviation, Q1, Q2, Q3
    } field{};
    std::wstring value;
    bool available = true;
};

[[nodiscard]] inline std::wstring FormatNumber(double value)
{
    if (!std::isfinite(value)) return L"Unavailable";
    std::wostringstream stream;
    stream << std::setprecision(10) << value;
    return stream.str();
}

[[nodiscard]] inline std::wstring FormatOptional(
    const std::optional<double>& value)
{
    return value ? FormatNumber(*value) : L"Unavailable";
}

[[nodiscard]] inline std::vector<StatisticsValue> BuildStatisticsValues(
    const DataModel::DescriptiveStatisticsResult& result)
{
    using Field = StatisticsValue::Field;
    const auto count = [](std::size_t value) { return std::to_wstring(value); };
    const auto quantile = [&](std::size_t index)
    {
        return index < result.quantiles.size()
            ? FormatNumber(result.quantiles[index]) : L"Unavailable";
    };
    return {
        {Field::Total, count(result.count)},
        {Field::Valid, count(result.validCount)},
        {Field::Missing, count(result.missingCount)},
        {Field::NonFinite, count(result.nonFiniteCount)},
        {Field::Sum, FormatNumber(result.sum)},
        {Field::Mean, FormatNumber(result.mean)},
        {Field::Median, FormatNumber(result.median)},
        {Field::Minimum, FormatNumber(result.minimum)},
        {Field::Maximum, FormatNumber(result.maximum)},
        {Field::Range, FormatNumber(result.range)},
        {Field::PopulationVariance, FormatOptional(result.populationVariance),
            result.populationVariance.has_value()},
        {Field::SampleVariance, FormatOptional(result.sampleVariance),
            result.sampleVariance.has_value()},
        {Field::PopulationStandardDeviation,
            FormatOptional(result.populationStandardDeviation),
            result.populationStandardDeviation.has_value()},
        {Field::SampleStandardDeviation,
            FormatOptional(result.sampleStandardDeviation),
            result.sampleStandardDeviation.has_value()},
        {Field::Q1, quantile(0), result.quantiles.size() > 0},
        {Field::Q2, quantile(1), result.quantiles.size() > 1},
        {Field::Q3, quantile(2), result.quantiles.size() > 2}
    };
}

struct DerivedFieldAvailability
{
    bool secondColumn = false;
    bool constant = false;
};

[[nodiscard]] inline constexpr DerivedFieldAvailability
FieldsForDerivedOperation(DataModel::DerivedColumnOperationKind kind) noexcept
{
    using Kind = DataModel::DerivedColumnOperationKind;
    return {
        kind >= Kind::AddColumns && kind <= Kind::DivideColumns,
        kind >= Kind::AddConstant && kind <= Kind::DivideConstant
    };
}

// Editing a pipeline operation must preserve its stable operation/output
// identities so downstream specifications and persisted mappings do not
// become stale merely because parameters changed.
[[nodiscard]] inline bool ReplaceOperationPreservingIdentity(
    std::vector<DataModel::DatasetOperationSpecification>& operations,
    std::size_t index, DataModel::DatasetOperationSpecification replacement)
{
    if (index >= operations.size()) return false;
    replacement.operationId = operations[index].operationId;
    replacement.outputColumnId = operations[index].outputColumnId;
    operations[index] = std::move(replacement);
    return true;
}
}

// Shared DatasetStatistics is the semantic authority; this modal only edits a
// preview candidate and returns it for the caller's existing Apply/history
// transaction.
[[nodiscard]] std::optional<
    Application::EditorStateSession::DatasetChartState>
ShowStandaloneDataOperationsDialog(HWND owner,
    const Application::EditorStateSession::DatasetChartState& current,
    StandaloneDataOperationsUI::Page initialPage =
        StandaloneDataOperationsUI::Page::Statistics);
