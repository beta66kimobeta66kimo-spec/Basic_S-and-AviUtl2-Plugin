#include "AxisPresentationStyle.h"
#include "AxisTextLayout.h"

#include <cassert>
#include <cmath>
#include <limits>

namespace
{
bool Near(float left, float right) { return std::abs(left - right) < 1.0e-5f; }
}

int main()
{
    const AxisPresentationStyle defaults;
    assert(IsValidAxisPresentationStyle(defaults));
    assert(defaults.showXAxis && defaults.showYAxis);
    assert(defaults.showXTicks && defaults.showYTicks);
    assert(defaults.showXLabels && defaults.showYLabels);
    assert(Near(defaults.labelSize, 13.0f) && Near(defaults.titleSize, 15.0f));
    assert(ResolveAxisLabelColor(defaults) == defaults.axisColor);
    assert(ResolveAxisTitleColor(defaults) == defaults.axisColor);
    assert(defaults.xPosition == XAxisPosition::Bottom);
    assert(defaults.yPosition == YAxisPosition::Left);
    assert(defaults.titlePosition == AxisTitlePosition::PlotEdge);

    const float plotTop = 20.0f, plotBottom = 360.0f;
    const float plotLeft = 96.0f, plotRight = 580.0f;
    auto placement = ResolveXAxisPlacement(XAxisPosition::Bottom, 0.0,
        -10.0, 10.0, plotTop, plotBottom);
    assert(placement.valid && Near(placement.coordinate, plotBottom) &&
        Near(placement.annotationDirection, 1.0f));
    placement = ResolveXAxisPlacement(XAxisPosition::Top, 0.0,
        -10.0, 10.0, plotTop, plotBottom);
    assert(placement.valid && Near(placement.coordinate, plotTop) &&
        Near(placement.annotationDirection, -1.0f));
    placement = ResolveXAxisPlacement(XAxisPosition::Zero, 0.0,
        -10.0, 10.0, plotTop, plotBottom);
    assert(placement.valid && Near(placement.coordinate, 190.0f));
    placement = ResolveXAxisPlacement(XAxisPosition::Zero, 0.0,
        2.0, 12.0, plotTop, plotBottom);
    assert(placement.valid && placement.clampedToDomain &&
        Near(placement.coordinate, plotBottom));
    placement = ResolveXAxisPlacement(XAxisPosition::Zero, 0.0,
        -12.0, -2.0, plotTop, plotBottom);
    assert(placement.valid && placement.clampedToDomain &&
        Near(placement.coordinate, plotTop));
    placement = ResolveXAxisPlacement(XAxisPosition::Custom, 4.0,
        -10.0, 10.0, plotTop, plotBottom);
    assert(placement.valid && Near(placement.coordinate, 122.0f));

    auto yPlacement = ResolveYAxisPlacement(YAxisPosition::Left, 0.0,
        -5.0, 5.0, plotLeft, plotRight);
    assert(yPlacement.valid && Near(yPlacement.coordinate, plotLeft) &&
        Near(yPlacement.annotationDirection, -1.0f));
    yPlacement = ResolveYAxisPlacement(YAxisPosition::Right, 0.0,
        -5.0, 5.0, plotLeft, plotRight);
    assert(yPlacement.valid && Near(yPlacement.coordinate, plotRight) &&
        Near(yPlacement.annotationDirection, 1.0f));
    yPlacement = ResolveYAxisPlacement(YAxisPosition::Zero, 0.0,
        -5.0, 5.0, plotLeft, plotRight);
    assert(yPlacement.valid && Near(yPlacement.coordinate, 338.0f));
    yPlacement = ResolveYAxisPlacement(YAxisPosition::Custom, 7.0,
        -5.0, 5.0, plotLeft, plotRight);
    assert(yPlacement.valid && yPlacement.clampedToDomain &&
        Near(yPlacement.coordinate, plotRight));

    auto visibility = ResolveAxisPresentationVisibility(false, true, true, true, true);
    assert(!visibility.baseline && !visibility.ticks && !visibility.labels && !visibility.title);
    visibility = ResolveAxisPresentationVisibility(true, false, true, true, true);
    assert(visibility.baseline && !visibility.ticks && visibility.labels && visibility.title);
    visibility = ResolveAxisPresentationVisibility(true, true, false, true, true);
    assert(visibility.baseline && visibility.ticks && !visibility.labels && visibility.title);

    AxisPresentationStyle custom = defaults;
    custom.axisColor = 0x00112233;
    custom.followAxisColorForLabels = false;
    custom.labelColor = 0x00445566;
    custom.followAxisColorForTitles = false;
    custom.titleColor = 0x00778899;
    assert(ResolveAxisLabelColor(custom) == 0x00445566);
    assert(ResolveAxisTitleColor(custom) == 0x00778899);
    custom.followAxisColorForLabels = true;
    custom.followAxisColorForTitles = true;
    const auto preservedCustomColors = SanitizeAxisPresentationStyle(custom);
    assert(preservedCustomColors.labelColor == 0x00445566);
    assert(preservedCustomColors.titleColor == 0x00778899);
    assert(ResolveAxisLabelColor(preservedCustomColors) == custom.axisColor);
    assert(ResolveAxisTitleColor(preservedCustomColors) == custom.axisColor);
    custom.followAxisColorForLabels = false;
    custom.followAxisColorForTitles = false;
    assert(ResolveAxisLabelColor(custom) == 0x00445566);
    assert(ResolveAxisTitleColor(custom) == 0x00778899);

    assert(Near(ComposeAxisAlpha(1.0f, 0.0f, 1.0f), 0.0f));
    assert(Near(ComposeAxisAlpha(0.5f, 100.0f, 1.0f), 0.5f));
    assert(Near(ComposeAxisAlpha(1.0f, 50.0f, 0.5f), 0.25f));
    assert(Near(ComposeAxisAlpha(1.0f, 100.0f, 0.5f), 0.5f));
    assert(Near(ComposeAxisAlpha(1.0f, 100.0f, 1.0f), 1.0f));
    assert(SupportsAxisPresentationStyle(0) && SupportsAxisPresentationStyle(1) &&
        SupportsAxisPresentationStyle(2) && SupportsAxisPresentationStyle(7) &&
        SupportsAxisPresentationStyle(8));
    assert(!SupportsAxisPresentationStyle(3) && !SupportsAxisPresentationStyle(4));

    const TextRect object{0, 0, 600, 400};
    const PlotArea plot{96, 20, 484, 340};
    const AxisTitleState titles{true, L"X", true, L"Y"};
    const auto base = BuildCartesianAxisTextLayout(object, plot, 10, 42, 13,
        {10, 15, 12}, {10, 15, 12}, titles, defaults);
    AxisPresentationStyle large = defaults;
    large.labelSize = 26;
    large.titleSize = 30;
    const auto enlarged = BuildCartesianAxisTextLayout(object, plot, 15, 84, 26,
        {20, 30, 24}, {20, 30, 24}, titles, large);
    assert(enlarged.leftMargin > base.leftMargin);
    assert(enlarged.bottomMargin > base.bottomMargin);
    assert(enlarged.xTitleAnchor.y > base.xTitleAnchor.y);

    const auto topRight = BuildCartesianAxisTextLayout(object, plot, 10, 42,
        13, {10, 15, 12}, {10, 15, 12}, titles, defaults, -1.0f, -1.0f);
    assert(topRight.topMargin > base.topMargin);
    assert(topRight.rightMargin > base.rightMargin);
    assert(topRight.xTitleAnchor.y < plot.y);
    assert(topRight.yTitleAnchor.x > plot.x + plot.width);
    assert(!topRight.xTitleBelow && !topRight.yTitleLeft);

    const auto longerTicks = BuildCartesianAxisTextLayout(object, plot, 15, 42, 13,
        {10, 15, 12}, {10, 15, 12}, titles, defaults);
    assert(Near(longerTicks.xTitleAnchor.y - base.xTitleAnchor.y, 5.0f));

    AxisPresentationStyle ticksOff = defaults;
    ticksOff.showXTicks = false;
    ticksOff.showYTicks = false;
    const auto withoutTicks = BuildCartesianAxisTextLayout(object, plot, 10, 42, 13,
        {10, 15, 12}, {10, 15, 12}, titles, ticksOff);
    assert(withoutTicks.xTitleAnchor.y < base.xTitleAnchor.y);
    assert(withoutTicks.leftMargin <= base.leftMargin);

    AxisPresentationStyle hiddenLabels = defaults;
    hiddenLabels.showXLabels = false;
    hiddenLabels.showYLabels = false;
    const auto hidden = BuildCartesianAxisTextLayout(object, plot, 10, 42, 13,
        {10, 15, 12}, {10, 15, 12}, {}, hiddenLabels);
    assert(hidden.leftMargin < base.leftMargin);
    assert(!hidden.drawXLabels && !hidden.drawYLabels);

    AxisPresentationStyle axisOff = defaults;
    axisOff.showXAxis = false;
    axisOff.showYAxis = false;
    const auto noAxes = BuildCartesianAxisTextLayout(object, plot, 10, 42, 13,
        {10, 15, 12}, {10, 15, 12}, titles, axisOff);
    assert(!noAxes.drawXLabels && !noAxes.drawYLabels &&
        !noAxes.drawXTitle && !noAxes.drawYTitle);
    assert(Near(ComposeAxisAlpha(1.0f, 0.0f, 0.5f), 0.0f));

    AxisPresentationStyle invalid = defaults;
    invalid.tickLength = std::numeric_limits<float>::quiet_NaN();
    assert(!IsValidAxisPresentationStyle(invalid));
    assert(IsValidAxisPresentationStyle(SanitizeAxisPresentationStyle(invalid)));
    invalid = defaults;
    invalid.axisColor = 0x01000000u;
    assert(!IsValidAxisPresentationStyle(invalid));
    AxisPresentationStyle overrides = defaults;
    overrides.useXAxisOverride = overrides.useYAxisOverride =
        overrides.useTickOverride = true;
    overrides.xAxisColor = 0x00112233u;
    overrides.yAxisColor = 0x00445566u;
    overrides.tickColor = 0x00778899u;
    overrides.xAxisWidth = 1.5f; overrides.yAxisWidth = 4.0f;
    overrides.tickWidth = 2.0f;
    assert(IsValidAxisPresentationStyle(overrides));
    return 0;
}
