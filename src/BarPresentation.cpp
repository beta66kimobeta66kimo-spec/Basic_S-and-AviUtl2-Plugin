#include "BarPresentation.h"

#include "AboveBelowMean.h"
#include "Statistics.h"

#include <algorithm>
#include <cmath>

namespace BarPresentation
{
namespace
{
bool IsKnownMode(BaselineMode mode) noexcept
{
    return mode >= BaselineMode::Zero && mode <= BaselineMode::Custom;
}
}

BaselineMode BaselineModeFromHostValue(int value) noexcept
{
    switch (value)
    {
    case 1: return BaselineMode::Mean;
    case 2: return BaselineMode::PreviousValue;
    case 3: return BaselineMode::Custom;
    default: return BaselineMode::Zero;
    }
}

int BaselineModeToHostValue(BaselineMode mode) noexcept
{
    switch (mode)
    {
    case BaselineMode::Mean: return 1;
    case BaselineMode::PreviousValue: return 2;
    case BaselineMode::Custom: return 3;
    default: return 0;
    }
}

BarColorMode BarColorModeFromHostValue(int value) noexcept
{
    switch (value)
    {
    case 1: return BarColorMode::BaselineSign;
    case 2: return BarColorMode::ChangeDirection;
    default: return BarColorMode::Series;
    }
}

int BarColorModeToHostValue(BarColorMode mode) noexcept
{
    switch (mode)
    {
    case BarColorMode::BaselineSign: return 1;
    case BarColorMode::ChangeDirection: return 2;
    default: return 0;
    }
}

BaselineResult BuildBarBaseline(const DataModel::DataSeries& displaySeries,
    BaselineMode mode, double customBaseline)
{
    BaselineResult result;
    result.mode = mode;
    if (!IsKnownMode(mode)) return result;
    if (displaySeries.points.empty())
    {
        result.valid = true;
        return result;
    }
    if (!DataModel::ValidateDataSeries(displaySeries)) return result;
    if (mode == BaselineMode::Custom && !std::isfinite(customBaseline))
        return result;

    result.baselineValues.resize(displaySeries.points.size());
    if (mode == BaselineMode::Zero)
    {
        std::fill(result.baselineValues.begin(),
            result.baselineValues.end(), 0.0);
    }
    else if (mode == BaselineMode::Mean)
    {
        const StatisticsSummary summary = CalculateStatisticsSummary(
            DataModel::ProjectYValuesToFloat(displaySeries));
        if (summary.count != displaySeries.points.size() ||
            !std::isfinite(summary.mean)) return {};
        std::fill(result.baselineValues.begin(),
            result.baselineValues.end(), summary.mean);
    }
    else if (mode == BaselineMode::PreviousValue)
    {
        result.baselineValues[0] = displaySeries.points[0].y;
        for (size_t index = 1; index < displaySeries.points.size(); ++index)
            result.baselineValues[index] = displaySeries.points[index - 1].y;
    }
    else
    {
        std::fill(result.baselineValues.begin(),
            result.baselineValues.end(), customBaseline);
    }
    result.valid = true;
    return result;
}

BarValueGeometry BuildBarValueGeometry(double value,
    double baseline) noexcept
{
    BarValueGeometry result;
    if (!std::isfinite(value) || !std::isfinite(baseline)) return result;
    result.valid = true;
    result.value = value;
    result.baseline = baseline;
    result.delta = value - baseline;
    result.lowValue = (std::min)(value, baseline);
    result.highValue = (std::max)(value, baseline);
    result.aboveBaseline = result.delta > 0.0;
    result.belowBaseline = result.delta < 0.0;
    result.zeroHeight = result.delta == 0.0;
    return result;
}

ScaleDomain BuildBarScaleDomain(const std::vector<float>& values,
    const std::vector<double>& baselineValues) noexcept
{
    ScaleDomain result;
    if (values.empty() && baselineValues.empty()) return result;
    if (values.size() != baselineValues.size()) return result;

    double minimum = values.front();
    double maximum = values.front();
    for (size_t index = 0; index < values.size(); ++index)
    {
        const double value = values[index];
        const double baseline = baselineValues[index];
        if (!std::isfinite(value) || !std::isfinite(baseline)) return result;
        minimum = (std::min)(minimum, (std::min)(value, baseline));
        maximum = (std::max)(maximum, (std::max)(value, baseline));
    }
    if (maximum <= minimum) maximum = minimum + 1.0;
    if (!std::isfinite(minimum) || !std::isfinite(maximum)) return result;
    result.valid = true;
    result.minimum = minimum;
    result.maximum = maximum;
    return result;
}

double InterpolateBarValue(const BarValueGeometry& geometry,
    double progress) noexcept
{
    if (!geometry.valid || !std::isfinite(progress)) return geometry.baseline;
    progress = (std::clamp)(progress, 0.0, 1.0);
    return geometry.baseline + geometry.delta * progress;
}

BarDirection ClassifyBarDelta(double delta) noexcept
{
    if (!std::isfinite(delta)) return BarDirection::Neutral;
    if (delta > static_cast<double>(kMeanComparisonEpsilon))
        return BarDirection::Positive;
    if (delta < -static_cast<double>(kMeanComparisonEpsilon))
        return BarDirection::Negative;
    return BarDirection::Neutral;
}

BarDirection ClassifyBarBaselineDirection(
    const BarValueGeometry& geometry) noexcept
{
    return geometry.valid ? ClassifyBarDelta(geometry.delta)
        : BarDirection::Neutral;
}

DirectionResult BuildBarBaselineDirections(
    const DataModel::DataSeries& displaySeries,
    const BaselineResult& baselines)
{
    DirectionResult result;
    if (!baselines.valid ||
        baselines.baselineValues.size() != displaySeries.points.size())
        return result;
    if (displaySeries.points.empty())
    {
        result.valid = true;
        return result;
    }
    if (!DataModel::ValidateDataSeries(displaySeries)) return result;

    result.directions.reserve(displaySeries.points.size());
    for (size_t index = 0; index < displaySeries.points.size(); ++index)
    {
        const auto geometry = BuildBarValueGeometry(
            displaySeries.points[index].y, baselines.baselineValues[index]);
        if (!geometry.valid) return {};
        result.directions.push_back(ClassifyBarBaselineDirection(geometry));
    }
    result.valid = true;
    return result;
}

DirectionResult BuildBarChangeDirections(
    const DataModel::DataSeries& displaySeries)
{
    DirectionResult result;
    if (displaySeries.points.empty())
    {
        result.valid = true;
        return result;
    }
    if (!DataModel::ValidateDataSeries(displaySeries)) return result;

    result.directions.resize(displaySeries.points.size(),
        BarDirection::Neutral);
    for (size_t index = 1; index < displaySeries.points.size(); ++index)
        result.directions[index] = ClassifyBarDelta(
            displaySeries.points[index].y - displaySeries.points[index - 1].y);
    result.valid = true;
    return result;
}

ResolvedBarStyle ResolveBarPresentationStyle(BarColorMode mode,
    BarDirection direction, uint32_t sourceColor, int sourceOpacity,
    uint32_t positiveColor, uint32_t negativeColor) noexcept
{
    ResolvedBarStyle result{sourceColor, sourceOpacity};
    if ((mode != BarColorMode::BaselineSign &&
            mode != BarColorMode::ChangeDirection) ||
        direction == BarDirection::Neutral)
        return result;
    if (direction == BarDirection::Positive)
        result.color = positiveColor;
    else if (direction == BarDirection::Negative)
        result.color = negativeColor;
    return result;
}

std::vector<ResolvedBarStyle> BuildResolvedBarStyles(
    const DataModel::DataSeries& displaySeries,
    const BaselineResult& baselines, BarColorMode mode,
    std::span<const ResolvedBarStyle> sourceStyles,
    uint32_t positiveColor, uint32_t negativeColor)
{
    if (sourceStyles.size() != displaySeries.points.size()) return {};
    const DirectionResult directions = mode == BarColorMode::ChangeDirection
        ? BuildBarChangeDirections(displaySeries)
        : BuildBarBaselineDirections(displaySeries, baselines);
    if (!directions.valid || directions.directions.size() != sourceStyles.size())
        return {};
    std::vector<ResolvedBarStyle> result;
    result.reserve(sourceStyles.size());
    for (size_t index = 0; index < sourceStyles.size(); ++index)
        result.push_back(ResolveBarPresentationStyle(mode,
            directions.directions[index], sourceStyles[index].color,
            sourceStyles[index].opacity, positiveColor, negativeColor));
    return result;
}

}
