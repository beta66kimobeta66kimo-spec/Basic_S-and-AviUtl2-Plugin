#include "FunctionViewport.h"

#include <algorithm>
#include <cmath>

namespace
{
FunctionViewportDomain Range(std::vector<double> values, bool robust)
{
    values.erase(std::remove_if(values.begin(), values.end(),
        [](double value) { return !std::isfinite(value); }), values.end());
    if (values.empty()) return {};
    std::sort(values.begin(), values.end());
    std::size_t begin = 0, end = values.size();
    if (robust && values.size() >= 20)
    {
        const std::size_t trim = (std::max<std::size_t>)(1, values.size() / 100);
        begin = trim;
        end -= trim;

        const double median = values[values.size() / 2];
        std::vector<double> deviations;
        deviations.reserve(values.size());
        for (const double value : values) deviations.push_back(std::abs(value - median));
        std::sort(deviations.begin(), deviations.end());
        const double mad = deviations[deviations.size() / 2];
        const double guard = (std::max)(10.0, mad * 12.0);
        while (begin < end && values[begin] < median - guard) ++begin;
        while (end > begin && values[end - 1] > median + guard) --end;
        if (begin == end) begin = 0, end = values.size();
    }
    double minimum = values[begin], maximum = values[end - 1];
    if (robust && !(maximum > minimum))
    {
        const double padding = (std::max)(1.0, std::abs(minimum) * .05);
        minimum -= padding;
        maximum += padding;
    }
    return {true, minimum, maximum};
}

std::vector<double> FunctionValues(
    const FunctionSampling::FunctionCurveGeometry& geometry)
{
    std::vector<double> values;
    for (const auto& segment : geometry.segments)
        for (const auto& point : segment.points)
            if (std::isfinite(point.y)) values.push_back(point.y);
    return values;
}
}

bool IsValidFunctionViewportSettings(const FunctionViewportSettings& settings) noexcept
{
    const int mode = static_cast<int>(settings.mode);
    return mode >= static_cast<int>(FunctionViewportMode::AutoCombined) &&
        mode <= static_cast<int>(FunctionViewportMode::Manual) &&
        std::isfinite(settings.manualMinimum) &&
        std::isfinite(settings.manualMaximum) &&
        settings.manualMinimum < settings.manualMaximum;
}

FunctionViewportDomain BuildFunctionViewportDomain(
    const std::vector<double>& displayDataY,
    const FunctionSampling::FunctionCurveGeometry& functionGeometry,
    const FunctionViewportSettings& settings)
{
    if (!IsValidFunctionViewportSettings(settings)) return {};
    if (settings.mode == FunctionViewportMode::Manual)
        return {true, settings.manualMinimum, settings.manualMaximum};

    auto data = Range(displayDataY, false);
    // Preserve the established Cartesian data-scale contract: data-driven
    // viewports include the zero baseline. Function-only mode intentionally
    // does not, so shifted functions can use the available plot height.
    if (data.valid)
    {
        data.minimum = (std::min)(data.minimum, 0.0);
        data.maximum = (std::max)(data.maximum, 0.0);
        if (!(data.maximum > data.minimum)) data.maximum = data.minimum + 1.0;
    }
    const auto function = Range(FunctionValues(functionGeometry), true);
    if (settings.mode == FunctionViewportMode::DataOnly) return data;
    if (settings.mode == FunctionViewportMode::FunctionOnly) return function;
    if (!data.valid) return function;
    if (!function.valid) return data;
    return {true, (std::min)(data.minimum, function.minimum),
        (std::max)(data.maximum, function.maximum)};
}
