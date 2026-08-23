#include "HeatmapValueMapping.h"

#include <algorithm>
#include <cmath>

HeatmapRange CalculateHeatmapRange(const MatrixData& matrix) noexcept
{
    HeatmapRange result;
    if (!matrix.IsValid())
    {
        return result;
    }

    for (const double value : matrix.Values())
    {
        if (!std::isfinite(value))
        {
            continue;
        }
        if (!result.valid)
        {
            result.minimum = value;
            result.maximum = value;
            result.valid = true;
        }
        else
        {
            result.minimum = (std::min)(result.minimum, value);
            result.maximum = (std::max)(result.maximum, value);
        }
    }
    result.hasSpan = result.valid && result.maximum > result.minimum;
    return result;
}

std::optional<double> NormalizeHeatmapValue(
    const HeatmapRange& range, double value) noexcept
{
    if (!range.valid || !std::isfinite(range.minimum) ||
        !std::isfinite(range.maximum) || !std::isfinite(value) ||
        range.maximum < range.minimum)
    {
        return std::nullopt;
    }
    if (!range.hasSpan || range.maximum == range.minimum)
    {
        return 0.5;
    }
    return (std::clamp)(
        (value - range.minimum) / (range.maximum - range.minimum),
        0.0, 1.0);
}

Color InterpolateHeatmapColor(const Color& low, const Color& high,
    double normalizedValue) noexcept
{
    const float t = static_cast<float>((std::clamp)(normalizedValue, 0.0, 1.0));
    const auto channel = [t](float first, float second)
    {
        first = (std::clamp)(first, 0.0f, 1.0f);
        second = (std::clamp)(second, 0.0f, 1.0f);
        return (std::clamp)(first + (second - first) * t, 0.0f, 1.0f);
    };
    return {
        channel(low.r, high.r),
        channel(low.g, high.g),
        channel(low.b, high.b),
        channel(low.a, high.a)
    };
}
