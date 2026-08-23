#include "NumericYAxis.h"

#include <algorithm>
#include <cmath>

bool UsesNumericYAxisLabels(NumericYAxisChartKind chartKind) noexcept
{
    return chartKind == NumericYAxisChartKind::Bar ||
        chartKind == NumericYAxisChartKind::Line ||
        chartKind == NumericYAxisChartKind::Scatter;
}

bool ShouldDrawNumericYAxisLabels(NumericYAxisChartKind chartKind,
    bool layoutValid, bool axisVisible, float renderAlpha) noexcept
{
    return UsesNumericYAxisLabels(chartKind) && layoutValid && axisVisible &&
        std::isfinite(renderAlpha) && renderAlpha > 0.0f;
}

ChartPadding WithNumericYAxisLabelMargin(ChartPadding padding) noexcept
{
    padding.left = (std::max)(padding.left, kCartesianYAxisLabelMargin);
    return padding;
}

NumericYAxisLayout BuildNumericYAxisTicks(
    const Scale& scale, const PlotArea& plotArea, int targetTickCount)
{
    NumericYAxisLayout result;
    const double minimum = scale.GetMinimum();
    const double maximum = scale.GetMaximum();
    result.scaleDomain = {minimum, maximum,
        std::isfinite(minimum) && std::isfinite(maximum) && maximum >= minimum};
    if (!result.scaleDomain.valid || !std::isfinite(plotArea.y) ||
        !std::isfinite(plotArea.height) || plotArea.height <= 0.0f) return result;
    result.candidateTicks = NumericAxis::BuildNiceTicks(minimum, maximum, targetTickCount);
    if (!result.candidateTicks.valid) return result;
    if (minimum == maximum)
    {
        const std::string label = NumericAxis::FormatTick(minimum);
        const float pixelY = scale.ValueToY(static_cast<float>(minimum));
        if (!label.empty() && std::isfinite(pixelY))
        { result.visibleTicks.push_back({minimum, pixelY, (pixelY - plotArea.y) / plotArea.height, label}); result.valid = true; }
        return result;
    }
    const double tolerance = result.candidateTicks.step * 1.0e-10;
    for (const NumericAxis::Tick& candidate : result.candidateTicks.ticks)
    {
        if (candidate.value < minimum - tolerance || candidate.value > maximum + tolerance) continue;
        const double value = (std::clamp)(candidate.value, minimum, maximum);
        const float pixelY = scale.ValueToY(static_cast<float>(value));
        const std::string label = NumericAxis::FormatTick(value);
        if (!std::isfinite(pixelY) || label.empty()) continue;
        const float normalized = (pixelY - plotArea.y) / plotArea.height;
        if (!std::isfinite(normalized)) continue;
        result.visibleTicks.push_back({value, pixelY, (std::clamp)(normalized, 0.0f, 1.0f), label});
    }
    result.valid = !result.visibleTicks.empty();
    return result;
}
