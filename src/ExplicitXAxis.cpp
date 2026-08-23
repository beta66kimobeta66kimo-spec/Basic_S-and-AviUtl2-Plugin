#include "ExplicitXAxis.h"

#include <algorithm>
#include <cmath>

bool UsesExplicitNumericXAxis(bool hasDataSeries,
    DataModel::XLayoutMode mode) noexcept
{
    return hasDataSeries && mode == DataModel::XLayoutMode::Numeric;
}

ExplicitXAxisLayout BuildVisibleExplicitXTicks(
    const DataModel::NumericXDomain& dataDomain, int targetTickCount)
{
    ExplicitXAxisLayout result;
    result.dataDomain = dataDomain;
    if (!dataDomain.valid || !std::isfinite(dataDomain.minimum) ||
        !std::isfinite(dataDomain.maximum) || dataDomain.maximum < dataDomain.minimum)
        return result;

    result.candidateTicks = NumericAxis::BuildNiceTicks(dataDomain, targetTickCount);
    if (!result.candidateTicks.valid) return result;

    if (!dataDomain.hasSpan)
    {
        result.visibleTicks.push_back({dataDomain.minimum, 0.5,
            NumericAxis::FormatTick(dataDomain.minimum)});
        result.valid = !result.visibleTicks.front().label.empty();
        return result;
    }

    const double tolerance = result.candidateTicks.step * 1.0e-10;
    for (const NumericAxis::Tick& candidate : result.candidateTicks.ticks)
    {
        if (candidate.value < dataDomain.minimum - tolerance ||
            candidate.value > dataDomain.maximum + tolerance) continue;
        const double value = (std::clamp)(candidate.value,
            dataDomain.minimum, dataDomain.maximum);
        const std::optional<double> normalized =
            DataModel::MapNumericXToNormalizedPosition(dataDomain, value);
        const std::string label = NumericAxis::FormatTick(value);
        if (!normalized || label.empty()) continue;
        result.visibleTicks.push_back({value, *normalized, label});
    }
    result.valid = !result.visibleTicks.empty();
    return result;
}
