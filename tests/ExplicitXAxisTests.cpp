#include "ExplicitXAxis.h"
#include "ExplicitXAxisLabels.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <string_view>
#include <vector>

namespace
{
void Require(bool condition, std::string_view message)
{
    if (!condition)
    {
        std::cerr << "FAILED: " << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

bool Near(double left, double right, double epsilon = 1.0e-9)
{
    const double scale = (std::max)({1.0, std::abs(left), std::abs(right)});
    return std::abs(left - right) <= epsilon * scale;
}

DataModel::NumericXDomain Domain(std::initializer_list<double> values)
{
    DataModel::DataSeries series;
    for (const double x : values) series.points.push_back({x, 0.0});
    return DataModel::CalculateNumericXDomain(series);
}

void RequireOrderedAligned(const ExplicitXAxisLayout& layout)
{
    Require(layout.valid && !layout.visibleTicks.empty(),
        "formal explicit-X layout is valid and visible");
    double previousValue = -(std::numeric_limits<double>::infinity)();
    double previousPosition = -1.0;
    for (const ExplicitXAxisTick& tick : layout.visibleTicks)
    {
        Require(tick.value >= layout.dataDomain.minimum &&
            tick.value <= layout.dataDomain.maximum && tick.value > previousValue,
            "visible candidates are ordered and filtered to the actual data domain");
        const auto mapped = DataModel::MapNumericXToNormalizedPosition(
            layout.dataDomain, tick.value);
        Require(mapped && Near(*mapped, tick.normalizedPosition) && !tick.label.empty(),
            "tick, grid, and Auto label share the actual-X mapping result");
        Require(tick.normalizedPosition > previousPosition,
            "tick pixel positions remain numerically ordered");
        previousValue = tick.value;
        previousPosition = tick.normalizedPosition;
    }
}

void TestApplicabilityAndOrdinalCompatibility()
{
    Require(!UsesExplicitNumericXAxis(false, DataModel::XLayoutMode::Numeric) &&
        !UsesExplicitNumericXAxis(true, DataModel::XLayoutMode::Ordinal) &&
        UsesExplicitNumericXAxis(true, DataModel::XLayoutMode::Numeric),
        "only a real Numeric DataSeries activates the formal numeric X axis");
}

void TestExplicitContracts()
{
    const auto proportional = BuildVisibleExplicitXTicks(Domain({0, 1, 2, 10}), 6);
    RequireOrderedAligned(proportional);
    Require(proportional.visibleTicks.size() == 6,
        "0..10 target six yields 0,2,4,6,8,10");
    for (std::size_t index = 0; index < proportional.visibleTicks.size(); ++index)
    {
        Require(Near(proportional.visibleTicks[index].value, static_cast<double>(index * 2)) &&
            Near(proportional.visibleTicks[index].normalizedPosition,
                static_cast<double>(index) / 5.0),
            "numeric tick values map proportionally over the actual data domain");
    }

    const auto expanded = BuildVisibleExplicitXTicks(Domain({3, 97}), 6);
    RequireOrderedAligned(expanded);
    Require(expanded.candidateTicks.axisDomain.minimum < expanded.dataDomain.minimum &&
        expanded.candidateTicks.axisDomain.maximum > expanded.dataDomain.maximum &&
        expanded.visibleTicks.front().value == 20.0 &&
        expanded.visibleTicks.back().value == 80.0,
        "expanded nice candidates are filtered rather than changing point geometry");

    const auto unsorted = BuildVisibleExplicitXTicks(Domain({0, 10, 5}), 6);
    const auto reordered = BuildVisibleExplicitXTicks(Domain({10, 5, 0}), 6);
    const auto duplicate = BuildVisibleExplicitXTicks(Domain({0, 0, 5, 10}), 6);
    RequireOrderedAligned(unsorted);
    Require(unsorted.visibleTicks.size() == reordered.visibleTicks.size() &&
        unsorted.visibleTicks.size() == duplicate.visibleTicks.size(),
        "unsorted and duplicate observations have one domain-derived axis");
    for (std::size_t index = 0; index < unsorted.visibleTicks.size(); ++index)
        Require(unsorted.visibleTicks[index].value == reordered.visibleTicks[index].value &&
            unsorted.visibleTicks[index].value == duplicate.visibleTicks[index].value,
            "axis order is numeric and independent of Line row order");
}

void TestRangeVariantsAndLabels()
{
    for (const auto& layout : {
        BuildVisibleExplicitXTicks(Domain({-10, 0, 10}), 6),
        BuildVisibleExplicitXTicks(Domain({-12, 8}), 6),
        BuildVisibleExplicitXTicks(Domain({0.0001, 0.0009}), 6),
        BuildVisibleExplicitXTicks(Domain({1.0e8, 9.0e8}), 6)})
        RequireOrderedAligned(layout);

    const auto small = BuildVisibleExplicitXTicks(Domain({0.000001, 0.000009}), 6);
    RequireOrderedAligned(small);
    Require(small.visibleTicks.front().label.find('e') != std::string::npos,
        "formal layout integrates Auto scientific formatting for small ticks");
    const auto large = BuildVisibleExplicitXTicks(Domain({1.0e8, 9.0e8}), 6);
    Require(large.visibleTicks.front().label.find('e') != std::string::npos,
        "formal layout integrates Auto scientific formatting for large ticks");
}

void TestAllEqualFallback()
{
    const auto equal = BuildVisibleExplicitXTicks(Domain({5, 5, 5}), 6);
    Require(equal.valid && equal.candidateTicks.valid && equal.visibleTicks.size() == 1 &&
        equal.visibleTicks.front().value == 5.0 &&
        equal.visibleTicks.front().normalizedPosition == 0.5 &&
        equal.visibleTicks.front().label == "5",
        "all-equal X exposes one center tick while point geometry remains centered");
}

void TestFormalLabelPlacementAndApplicability()
{
    Require(!ShouldDrawExplicitXAxisLabels(ExplicitXAxisChartKind::Line, true,
        DataModel::XLayoutMode::Ordinal, true, true, 1.0f),
        "Ordinal axes never enter the formal Explicit-X label path");
    Require(ShouldDrawExplicitXAxisLabels(ExplicitXAxisChartKind::Line, true,
        DataModel::XLayoutMode::Numeric, true, true, 1.0f) &&
        ShouldDrawExplicitXAxisLabels(ExplicitXAxisChartKind::Scatter, true,
        DataModel::XLayoutMode::Numeric, true, true, 1.0f),
        "Explicit Line and Scatter share the formal label path");
    Require(!ShouldDrawExplicitXAxisLabels(ExplicitXAxisChartKind::Other, true,
        DataModel::XLayoutMode::Numeric, true, true, 1.0f) &&
        !ShouldDrawExplicitXAxisLabels(ExplicitXAxisChartKind::Line, true,
        DataModel::XLayoutMode::Numeric, true, true, 0.0f),
        "unsupported charts and zero render alpha produce no labels");

    const PlotArea plot{10.0f, 20.0f, 200.0f, 100.0f};
    const TextRect clip{-50.0f, -40.0f, 250.0f, 160.0f};
    const auto layout = BuildVisibleExplicitXTicks(Domain({0, 10}), 6);
    const auto commands = BuildExplicitXAxisLabelCommands(layout, plot,
        120.0f, 10.0f, Colors::White, 0.75f, 0.5f, clip);
    Require(commands.size() == layout.visibleTicks.size(),
        "each authoritative visible tick produces one label command");
    for (std::size_t index = 0; index < commands.size(); ++index)
    {
        const float sharedX = plot.x + plot.width *
            static_cast<float>(layout.visibleTicks[index].normalizedPosition);
        Require(Near(commands[index].position.x, sharedX) &&
            Near(commands[index].normalizedPosition,
                layout.visibleTicks[index].normalizedPosition),
            "grid, tick mark, and label center use one normalized position");
        Require(Near(commands[index].position.y,
            120.0 + 10.0 + kAxisTickLabelGap),
            "label Y is baseline plus tick length plus shared gap");
        Require(commands[index].style.horizontalAlignment ==
            TextHorizontalAlignment::Center &&
            commands[index].style.verticalAlignment == TextVerticalAlignment::Top,
            "tick labels use Center/Top alignment");
        Require(commands[index].style.clipRect.has_value() &&
            Near(commands[index].style.opacity, 0.75f) &&
            Near(commands[index].style.renderAlpha, 0.5f),
            "label commands preserve object clipping and composed alpha inputs");
    }
    const auto topCommands = BuildExplicitXAxisLabelCommands(layout, plot,
        20.0f, -10.0f, Colors::White, 1.0f, 1.0f, clip);
    Require(!topCommands.empty() && Near(topCommands.front().position.y,
            20.0f - 10.0f - kAxisTickLabelGap) &&
        topCommands.front().style.verticalAlignment ==
            TextVerticalAlignment::Bottom,
        "Top X axis places labels above the axis with Bottom alignment");

    ExplicitXAxisLayout empty;
    Require(BuildExplicitXAxisLabelCommands(empty, plot, 120.0f, 10.0f,
        Colors::White, 1.0f, 1.0f, clip).empty(),
        "empty tick sets produce no draws");
}

void TestFormalLabelSourceVariants()
{
    const PlotArea plot{0.0f, 0.0f, 100.0f, 100.0f};
    const TextRect clip{-10.0f, -10.0f, 120.0f, 140.0f};
    const auto build = [&](const ExplicitXAxisLayout& layout)
    {
        return BuildExplicitXAxisLabelCommands(layout, plot, 100.0f, 10.0f,
            Colors::White, 1.0f, 1.0f, clip);
    };

    const auto equal = build(BuildVisibleExplicitXTicks(Domain({5, 5, 5}), 6));
    Require(equal.size() == 1 && equal.front().text == L"5" &&
        Near(equal.front().position.x, 50.0f),
        "all-equal X draws one authoritative centered label");

    const auto negative = build(BuildVisibleExplicitXTicks(Domain({-10, 0, 10}), 6));
    Require(std::any_of(negative.begin(), negative.end(), [](const auto& command)
        { return command.text.find(L'-') != std::wstring::npos; }),
        "negative Auto labels pass unchanged through the UTF-16 adapter");

    const auto scientific = build(BuildVisibleExplicitXTicks(
        Domain({0.000001, 0.000009}), 6));
    Require(std::any_of(scientific.begin(), scientific.end(), [](const auto& command)
        { return command.text.find(L'e') != std::wstring::npos; }),
        "scientific Auto labels pass unchanged through the UTF-16 adapter");
}
}

int main()
{
    TestApplicabilityAndOrdinalCompatibility();
    TestExplicitContracts();
    TestRangeVariantsAndLabels();
    TestAllEqualFallback();
    TestFormalLabelPlacementAndApplicability();
    TestFormalLabelSourceVariants();
    std::cout << "ExplicitXAxisTests: PASS\n";
    return EXIT_SUCCESS;
}
