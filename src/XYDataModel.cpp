#include "XYDataModel.h"

#include <cmath>
#include <algorithm>

namespace DataModel
{
namespace
{
double NormalizeNumericX(double value, double minimum, double maximum) noexcept
{
    const double span = maximum - minimum;
    if (std::isfinite(span))
        return (value - minimum) / span;

    // A finite domain can still overflow while subtracting opposite-signed
    // near-DBL_MAX endpoints. Scaling all operands equally preserves the ratio.
    const double scaledValue = value * 0.5;
    const double scaledMinimum = minimum * 0.5;
    const double scaledMaximum = maximum * 0.5;
    return (scaledValue - scaledMinimum) / (scaledMaximum - scaledMinimum);
}
}

bool ValidateDataSeries(const DataSeries& series) noexcept
{
    if (series.points.empty()) return false;
    for (const DataPoint& point : series.points)
    {
        if (!std::isfinite(point.x) || !std::isfinite(point.y)) return false;
    }
    return true;
}

std::optional<DataSeries> BuildOrdinalDataSeries(std::span<const double> yValues)
{
    if (yValues.empty()) return std::nullopt;

    DataSeries series;
    series.points.reserve(yValues.size());
    for (size_t index = 0; index < yValues.size(); ++index)
    {
        if (!std::isfinite(yValues[index])) return std::nullopt;
        series.points.push_back({ static_cast<double>(index), yValues[index] });
    }
    return series;
}

std::optional<DataSeries> BuildXYDataSeries(
    std::span<const double> xValues,
    std::span<const double> yValues)
{
    if (xValues.empty() || xValues.size() != yValues.size()) return std::nullopt;

    DataSeries series;
    series.points.reserve(xValues.size());
    for (size_t index = 0; index < xValues.size(); ++index)
    {
        if (!std::isfinite(xValues[index]) || !std::isfinite(yValues[index]))
            return std::nullopt;
        series.points.push_back({ xValues[index], yValues[index] });
    }
    return series;
}

std::vector<float> ProjectYValuesToFloat(const DataSeries& series)
{
    std::vector<float> result;
    result.reserve(series.points.size());
    for (const DataPoint& point : series.points)
        result.push_back(static_cast<float>(point.y));
    return result;
}

std::vector<float> ProjectXValuesToFloat(const DataSeries& series)
{
    std::vector<float> result;
    result.reserve(series.points.size());
    for (const DataPoint& point : series.points)
        result.push_back(static_cast<float>(point.x));
    return result;
}

NumericXDomain CalculateNumericXDomain(const DataSeries& series) noexcept
{
    NumericXDomain domain;
    if (!ValidateDataSeries(series)) return domain;
    domain.minimum = series.points.front().x;
    domain.maximum = series.points.front().x;
    for (const DataPoint& point : series.points)
    {
        domain.minimum = (std::min)(domain.minimum, point.x);
        domain.maximum = (std::max)(domain.maximum, point.x);
    }
    domain.valid = std::isfinite(domain.minimum) && std::isfinite(domain.maximum);
    domain.hasSpan = domain.valid && domain.maximum > domain.minimum;
    return domain;
}

std::optional<double> MapNumericXToNormalizedPosition(
    const NumericXDomain& domain, double value) noexcept
{
    if (!domain.valid || !std::isfinite(domain.minimum) ||
        !std::isfinite(domain.maximum) || !std::isfinite(value) ||
        value < domain.minimum || value > domain.maximum) return std::nullopt;
    if (!domain.hasSpan) return value == domain.minimum
        ? std::optional<double>{0.5} : std::nullopt;
    const double position = NormalizeNumericX(value, domain.minimum, domain.maximum);
    if (!std::isfinite(position)) return std::nullopt;
    return (std::clamp)(position, 0.0, 1.0);
}

XPlotLayout BuildXPlotLayout(const DataSeries& series, XLayoutMode mode,
    double plotLeft, double plotWidth)
{
    XPlotLayout layout;
    if (!ValidateDataSeries(series) || !std::isfinite(plotLeft) ||
        !std::isfinite(plotWidth) || plotWidth <= 0.0) return layout;

    layout.domain = CalculateNumericXDomain(series);
    layout.positions.reserve(series.points.size());
    if (mode == XLayoutMode::Ordinal)
    {
        const double spacing = plotWidth / static_cast<double>(series.points.size() + 1);
        for (size_t index = 0; index < series.points.size(); ++index)
            layout.positions.push_back(plotLeft + spacing * static_cast<double>(index + 1));
    }
    else if (layout.domain.hasSpan)
    {
        for (const DataPoint& point : series.points)
        {
            const std::optional<double> ratio =
                MapNumericXToNormalizedPosition(layout.domain, point.x);
            if (!ratio) return {};
            const double position = plotLeft + *ratio * plotWidth;
            if (!std::isfinite(position)) return {};
            layout.positions.push_back(position);
        }
    }
    else
    {
        const double center = plotLeft + plotWidth * 0.5;
        layout.positions.assign(series.points.size(), center);
    }

    layout.dataLeft = *std::min_element(layout.positions.begin(), layout.positions.end());
    layout.dataRight = *std::max_element(layout.positions.begin(), layout.positions.end());
    layout.valid = true;
    return layout;
}
}
