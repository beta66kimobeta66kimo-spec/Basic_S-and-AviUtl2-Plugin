#include "Workflow/WorkflowValue.h"

#include "MatrixData.h"
#include "Statistics.h"
#include "XYDataModel.h"

#include <cmath>

namespace Workflow
{
bool IsKnownValueType(ValueType type) noexcept
{
    switch (type)
    {
    case ValueType::Scalar:
    case ValueType::MathematicalRelation:
    case ValueType::Series:
    case ValueType::Matrix:
    case ValueType::Dataset:
    case ValueType::StatisticsResult:
    case ValueType::VisualOutput:
        return true;
    }
    return false;
}

bool DataReference::IsValid() const noexcept
{
    return resourceId.IsValid() && IsKnownValueType(type);
}

std::optional<DataReference> ReferenceSeries(
    ResourceId resourceId, const DataModel::DataSeries& value)
{
    if (!resourceId.IsValid() || !DataModel::ValidateDataSeries(value))
        return std::nullopt;
    return DataReference{std::move(resourceId), ValueType::Series};
}

std::optional<DataReference> ReferenceMatrix(
    ResourceId resourceId, const MatrixData& value)
{
    if (!resourceId.IsValid() || !value.IsValid()) return std::nullopt;
    return DataReference{std::move(resourceId), ValueType::Matrix};
}

std::optional<DataReference> ReferenceStatistics(
    ResourceId resourceId, const StatisticsSummary& value)
{
    if (!resourceId.IsValid() || value.count == 0 ||
        !std::isfinite(value.mean) || !std::isfinite(value.median) ||
        !std::isfinite(value.variance) ||
        !std::isfinite(value.standardDeviation)) return std::nullopt;
    return DataReference{std::move(resourceId), ValueType::StatisticsResult};
}
}
