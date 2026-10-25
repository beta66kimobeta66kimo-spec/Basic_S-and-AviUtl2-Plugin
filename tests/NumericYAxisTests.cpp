#include "NumericYAxis.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <string_view>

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

bool Near(double left, double right, double epsilon = 1.0e-6)
{
    const double scale = (std::max)({1.0, std::abs(left), std::abs(right)});
    return std::abs(left - right) <= epsilon * scale;
}

NumericYAxisLayout Layout(float minimum, float maximum,
    PlotArea plot = {96.0f, 20.0f, 300.0f, 200.0f})
{
    Scale scale;
    scale.SetRange(minimum, maximum);
    scale.SetArea(plot.y, plot.height);
    return BuildNumericYAxisTicks(scale, plot, 6);
}

void RequireMapped(const NumericYAxisLayout& layout, const PlotArea& plot)
{
    Require(layout.valid && !layout.visibleTicks.empty(),
        "numeric Y layout is valid and visible");
    double previousValue = -(std::numeric_limits<double>::infinity)();
    float previousY = (std::numeric_limits<float>::infinity)();
    for (const auto& tick : layout.visibleTicks)
    {
        Require(tick.value > previousValue && tick.pixelY < previousY,
            "higher numeric values map upward in ordered tick output");
        Require(Near(tick.pixelY,
            plot.y + plot.height * tick.normalizedAxisPosition),
            "grid, axis tick, and label share the exact mapped Y");
        Require(tick.normalizedAxisPosition >= 0.0f &&
            tick.normalizedAxisPosition <= 1.0f && !tick.label.empty(),
            "visible ticks remain within the actual scale and have Auto labels");
        previousValue = tick.value;
        previousY = tick.pixelY;
    }
}

void TestRangeVariantsAndZeroInclusion()
{
    const PlotArea plot{96.0f, 20.0f, 300.0f, 200.0f};
    for (const auto& layout : {
        Layout(0.0f, 30.0f, plot),
        Layout(-30.0f, 0.0f, plot),
        Layout(-10.0f, 20.0f, plot),
        Layout(0.0f, 0.001f, plot),
        Layout(0.0f, 9.0e8f, plot)})
        RequireMapped(layout, plot);

    const auto positive = Layout(0.0f, 30.0f, plot);
    const auto negative = Layout(-30.0f, 0.0f, plot);
    const auto crossing = Layout(-10.0f, 20.0f, plot);
    Require(positive.scaleDomain.minimum == 0.0 &&
        negative.scaleDomain.maximum == 0.0,
        "positive and negative chart scales preserve the existing zero-inclusive contract");
    const auto zero = std::find_if(crossing.visibleTicks.begin(),
        crossing.visibleTicks.end(), [](const auto& tick) { return tick.value == 0.0; });
    Require(zero != crossing.visibleTicks.end() && Near(zero->pixelY, 153.333333),
        "cross-zero layout maps the zero tick through the chart Scale authority");

    const auto scientific = Layout(0.0f, 9.0e8f, plot);
    Require(std::any_of(scientific.visibleTicks.begin(), scientific.visibleTicks.end(),
        [](const auto& tick) { return tick.label.find('e') != std::string::npos; }),
        "Y labels reuse NumericAxis Auto scientific formatting");
}

void TestGridTickLabelParity()
{
    const PlotArea plot{96.0f, 20.0f, 300.0f, 200.0f};
    const auto layout = Layout(3.0f, 97.0f, plot);
    RequireMapped(layout, plot);

    Grid grid;
    Axis axis;
    ApplyNumericYAxisGeometry(layout, grid, axis);
    const auto& lines = grid.GetHorizontalLines();
    const auto& positions = axis.GetNormalizedTickPositions();
    Require(lines.size() == layout.visibleTicks.size() &&
        positions.size() == layout.visibleTicks.size(),
        "one authoritative tick set populates grid and Y axis");
    for (std::size_t index = 0; index < layout.visibleTicks.size(); ++index)
    {
        Require(Near(lines[index], layout.visibleTicks[index].pixelY) &&
            Near(positions[index], layout.visibleTicks[index].normalizedAxisPosition),
            "grid line and axis tick preserve the label tick position exactly");
    }

    const TextRect clip{0.0f, 0.0f, 500.0f, 300.0f};
    const auto commands = BuildNumericYAxisLabelCommands(layout,
        96.0f, 10.0f, Colors::Green, 0.75f, 0.5f, clip);
    Require(commands.size() == layout.visibleTicks.size(),
        "each authoritative Y tick produces one formal label command");
    for (std::size_t index = 0; index < commands.size(); ++index)
    {
        Require(Near(commands[index].position.x,
            96.0f - 10.0f - kAxisTickLabelGap) &&
            Near(commands[index].position.y, layout.visibleTicks[index].pixelY),
            "Y label is right-aligned at baseline minus tick length and shared gap");
        Require(commands[index].style.horizontalAlignment ==
            TextHorizontalAlignment::Right &&
            commands[index].style.verticalAlignment ==
            TextVerticalAlignment::Middle,
            "Y labels use Right/Middle alignment");
        Require(Near(commands[index].style.opacity, 0.75) &&
            Near(commands[index].style.renderAlpha, 0.5) &&
            commands[index].style.clipRect.has_value(),
            "axis opacity, global alpha, and object clip are preserved");
    }
    const auto rightCommands = BuildNumericYAxisLabelCommands(layout,
        396.0f, -10.0f, Colors::Green, 1.0f, 1.0f, clip);
    Require(!rightCommands.empty() && Near(rightCommands.front().position.x,
            396.0f + 10.0f + kAxisTickLabelGap) &&
        rightCommands.front().style.horizontalAlignment ==
            TextHorizontalAlignment::Left,
        "Right Y axis places labels outside right with Left alignment");
}

void TestApplicabilityMarginAndDegenerateInputs()
{
    Require(UsesNumericYAxisLabels(NumericYAxisChartKind::Bar) &&
        UsesNumericYAxisLabels(NumericYAxisChartKind::Line) &&
        UsesNumericYAxisLabels(NumericYAxisChartKind::Scatter) &&
        !UsesNumericYAxisLabels(NumericYAxisChartKind::BoxPlot) &&
        !UsesNumericYAxisLabels(NumericYAxisChartKind::Polar),
        "only Bar, Line, and Scatter opt into numeric Y labels");
    Require(ShouldDrawNumericYAxisLabels(NumericYAxisChartKind::Line,
        true, true, 1.0f) &&
        !ShouldDrawNumericYAxisLabels(NumericYAxisChartKind::Line,
            true, true, 0.0f),
        "zero render alpha suppresses Y labels");

    ChartPadding padding;
    padding.left = 20.0f;
    Require(WithNumericYAxisLabelMargin(padding).left ==
        kCartesianYAxisLabelMargin,
        "shared Cartesian left margin reserves numeric label space");

    const auto equal = Layout(5.0f, 5.0f);
    Require(equal.valid && equal.visibleTicks.size() == 1 &&
        equal.visibleTicks.front().value == 5.0 &&
        equal.visibleTicks.front().label == "5",
        "all-equal scale has a deterministic safe label fallback");

    Scale invalidScale;
    invalidScale.SetRange(0.0f, 10.0f);
    invalidScale.SetArea(0.0f, 0.0f);
    Require(!BuildNumericYAxisTicks(invalidScale,
        {0.0f, 0.0f, 100.0f, 0.0f}).valid,
        "empty plot geometry produces no Y labels");
}
}

int main()
{
    TestRangeVariantsAndZeroInclusion();
    TestGridTickLabelParity();
    TestApplicabilityMarginAndDegenerateInputs();
    std::cout << "NumericYAxisTests: PASS\n";
    return EXIT_SUCCESS;
}
