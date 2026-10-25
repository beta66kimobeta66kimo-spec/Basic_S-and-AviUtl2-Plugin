#pragma once

#include <array>
#include <string_view>

enum class ChartType
{
    Bar = 0,
    Line = 1,
    Scatter = 2,
    Polar = 3,
    BoxPlot = 4,
    Heatmap = 5,
    NormalDistribution = 6,
    Area = 7,
    StackedArea = 8,
    Violin = 9,
    CorrelationMatrix = 10,
    Residual = 11,
    ErrorBar = 12
};

struct ChartTypeDescriptor
{
    ChartType type;
    std::wstring_view hostName;
    std::wstring_view shortName;
};

inline constexpr std::array kSupportedChartTypes{
    ChartTypeDescriptor{ChartType::Bar, L"Bar Chart", L"Bar"},
    ChartTypeDescriptor{ChartType::Line, L"Line Chart", L"Line"},
    ChartTypeDescriptor{ChartType::Scatter, L"Scatter Chart", L"Scatter"},
    ChartTypeDescriptor{ChartType::Polar, L"Polar Chart", L"Polar"},
    ChartTypeDescriptor{ChartType::BoxPlot, L"Box Plot", L"Box Plot"},
    ChartTypeDescriptor{ChartType::Heatmap, L"Heatmap", L"Heatmap"},
    ChartTypeDescriptor{ChartType::NormalDistribution,
        L"Normal Distribution", L"Normal Distribution"},
    ChartTypeDescriptor{ChartType::Area, L"Area Chart", L"Area"},
    ChartTypeDescriptor{ChartType::StackedArea,
        L"Stacked Area Chart", L"Stacked Area"},
    ChartTypeDescriptor{ChartType::Violin, L"Violin Plot", L"Violin"},
    ChartTypeDescriptor{ChartType::CorrelationMatrix,
        L"Correlation Matrix", L"Correlation"},
    ChartTypeDescriptor{ChartType::Residual, L"Residual Plot", L"Residual"},
    ChartTypeDescriptor{ChartType::ErrorBar, L"Error Bar Chart", L"Error Bar"}
};

[[nodiscard]] constexpr bool TryGetSupportedChartType(
    int value, ChartType& result) noexcept
{
    for (const ChartTypeDescriptor& descriptor : kSupportedChartTypes)
    {
        if (static_cast<int>(descriptor.type) == value)
        {
            result = descriptor.type;
            return true;
        }
    }
    return false;
}

[[nodiscard]] constexpr bool IsSupportedChartTypeValue(int value) noexcept
{
    ChartType ignored = ChartType::Bar;
    return TryGetSupportedChartType(value, ignored);
}

[[nodiscard]] constexpr bool TryParseChartTypeHostLabel(
    std::wstring_view text, int& result) noexcept
{
    for (const ChartTypeDescriptor& descriptor : kSupportedChartTypes)
    {
        if (text == descriptor.hostName || text == descriptor.shortName)
        {
            result = static_cast<int>(descriptor.type);
            return true;
        }
    }
    return false;
}
