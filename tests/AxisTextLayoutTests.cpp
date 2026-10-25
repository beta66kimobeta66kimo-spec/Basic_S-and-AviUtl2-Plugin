#include "AxisTextLayout.h"

#include <cassert>
#include <cmath>
#include <string>

namespace
{
bool Near(float a, float b) { return std::abs(a - b) < 1.0e-4f; }
}

int main()
{
    assert(SupportsCartesianAxisText(0) && SupportsCartesianAxisText(1) &&
        SupportsCartesianAxisText(2));
    assert(!SupportsCartesianAxisText(3) && !SupportsCartesianAxisText(4));
    const TextRect object{0, 0, 600, 400};
    const PlotArea plot{96, 20, 484, 340};
    AxisTitleState none;
    AxisPresentationStyle style;
    const auto base = BuildCartesianAxisTextLayout(object, plot, 10, 42, 16,
        {}, {}, none, style);
    assert(base.leftMargin >= 96 && base.bottomMargin >= 40);
    assert(!base.drawXTitle && !base.drawYTitle);

    AxisTitleState titles{true, L"\u6642\u9593 (\u79d2)", true,
        L"\u6eab\u5ea6 \u03bc \u00b1 \u03c3"};
    const auto titled = BuildCartesianAxisTextLayout(object, plot, 10, 42, 16,
        {80, 18, 14}, {120, 45, 14}, titles, style);
    assert(titled.drawXTitle && titled.drawYTitle);
    assert(titled.leftMargin > base.leftMargin);
    assert(titled.bottomMargin > base.bottomMargin);
    assert(Near(titled.xTitleAnchor.x, plot.x + plot.width * .5f));
    assert(Near(titled.yTitleAnchor.y, plot.y + plot.height * .5f));
    const auto topRight = BuildCartesianAxisTextLayout(object, plot, 10, 42,
        16, {80, 18, 14}, {120, 45, 14}, titles, style, -1.0f, -1.0f);
    assert(topRight.topMargin > base.topMargin);
    assert(topRight.rightMargin > base.rightMargin);
    assert(topRight.xTitleAnchor.y < plot.y);
    assert(topRight.yTitleAnchor.x > plot.x + plot.width);
    assert(!topRight.xTitleBelow && !topRight.yTitleLeft);

    AxisTitleState emptyEnabled{true, L"", true, L"   "};
    const auto empty = BuildCartesianAxisTextLayout(object, plot, 10, 42, 16,
        {80, 18, 14}, {120, 18, 14}, emptyEnabled, style);
    assert(!empty.drawXTitle && !empty.drawYTitle);
    assert(IsValidAxisTitleText(std::wstring(kAxisTitleMaximumLength, L'x')));
    assert(!IsValidAxisTitleText(std::wstring(kAxisTitleMaximumLength + 1, L'x')));
    std::wstring nulText{L'a', L'\0', L'b'};
    assert(!IsValidAxisTitleText(nulText));
    assert(ComputeAxisLabelSkipFactor(30, 40) == 1);
    assert(ComputeAxisLabelSkipFactor(81, 40) == 3);
    assert(ShouldDrawAxisTitle(true, L"\u6e2c\u8a66", true, 1.0f, 0.5f));
    assert(!ShouldDrawAxisTitle(true, L"\u6e2c\u8a66", true, 1.0f, 0.0f));
    assert(!ShouldDrawAxisTitle(true, L"", true, 1.0f, 1.0f));
    return 0;
}
