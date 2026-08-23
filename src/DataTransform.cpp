#include "DataTransform.h"

#include "Statistics.h"

#include <cmath>
#include <limits>

namespace DataTransform
{
namespace
{
bool IsKnownMode(ValueMode mode) noexcept
{
    const int value = static_cast<int>(mode);
    return value >= static_cast<int>(ValueMode::RawValue) &&
        value <= static_cast<int>(ValueMode::DifferenceFromMean);
}

void Append(DataTransformResult& result, const DataModel::DataPoint& source,
    double transformedY, std::size_t sourceIndex)
{
    if (!std::isfinite(transformedY)) return;
    result.series.points.push_back({source.x, transformedY});
    result.sourceIndices.push_back(sourceIndex);
}

bool TryCalculateSharedMean(const DataModel::DataSeries& source, double& mean)
{
    const std::vector<float> values = DataModel::ProjectYValuesToFloat(source);
    for (const float value : values)
        if (!std::isfinite(value)) return false;
    const StatisticsSummary summary = CalculateStatisticsSummary(values);
    if (summary.count != source.points.size() || !std::isfinite(summary.mean))
        return false;
    mean = summary.mean;
    return true;
}
}

DataTransformResult TransformDataSeries(const DataModel::DataSeries& source,
    ValueMode mode)
{
    DataTransformResult result;
    result.mode = mode;
    if (!IsKnownMode(mode) || !DataModel::ValidateDataSeries(source)) return result;

    result.series.points.reserve(source.points.size());
    result.sourceIndices.reserve(source.points.size());

    if (mode == ValueMode::RawValue)
    {
        result.series = source;
        for (std::size_t index = 0; index < source.points.size(); ++index)
            result.sourceIndices.push_back(index);
        result.valid = true;
        return result;
    }

    if (mode == ValueMode::DifferenceFromMean)
    {
        double mean = 0.0;
        if (!TryCalculateSharedMean(source, mean)) return result;
        for (std::size_t index = 0; index < source.points.size(); ++index)
        {
            const double transformed = source.points[index].y - mean;
            if (!std::isfinite(transformed)) return {};
            Append(result, source.points[index], transformed, index);
        }
        result.valid = true;
        return result;
    }

    for (std::size_t index = 1; index < source.points.size(); ++index)
    {
        const double previous = source.points[index - 1].y;
        const double current = source.points[index].y;
        if (mode == ValueMode::Difference)
        {
            Append(result, source.points[index], current - previous, index);
        }
        else if (previous != 0.0)
        {
            Append(result, source.points[index],
                ((current - previous) / previous) * 100.0, index);
        }
    }
    result.valid = true;
    return result;
}

ValueMode ValueModeFromHostValue(int value) noexcept
{
    switch (value)
    {
    case 1: return ValueMode::Difference;
    case 2: return ValueMode::ChangeRate;
    case 3: return ValueMode::DifferenceFromMean;
    default: return ValueMode::RawValue;
    }
}

int ValueModeToHostValue(ValueMode mode) noexcept
{
    switch (mode)
    {
    case ValueMode::Difference: return 1;
    case ValueMode::ChangeRate: return 2;
    case ValueMode::DifferenceFromMean: return 3;
    default: return 0;
    }
}

bool SupportsValueTransform(int chartType) noexcept
{
    return (chartType >= 0 && chartType <= 2) || chartType == 6;
}

DataTransformResult BuildDisplayDataSeries(const DataModel::DataSeries& source,
    ValueMode requestedMode, int chartType)
{
    return TransformDataSeries(source,
        SupportsValueTransform(chartType) ? requestedMode : ValueMode::RawValue);
}
}
