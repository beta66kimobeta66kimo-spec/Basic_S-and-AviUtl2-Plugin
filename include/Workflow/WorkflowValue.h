#pragma once

#include "WorkflowIdentity.h"

#include <optional>

namespace DataModel { struct DataSeries; }
class MatrixData;
struct StatisticsSummary;

namespace Workflow
{
enum class ValueType
{
    Scalar,
    MathematicalRelation,
    Series,
    Matrix,
    Dataset,
    StatisticsResult,
    VisualOutput
};

bool IsKnownValueType(ValueType type) noexcept;

// Workflow owns stable data identity, while existing validated value types
// remain the payload authorities. Gate A intentionally does not duplicate
// DataSeries, MatrixData, statistics, or visual representations.
struct DataReference
{
    ResourceId resourceId;
    ValueType type = ValueType::Scalar;

    [[nodiscard]] bool IsValid() const noexcept;
};

std::optional<DataReference> ReferenceSeries(
    ResourceId resourceId, const DataModel::DataSeries& value);
std::optional<DataReference> ReferenceMatrix(
    ResourceId resourceId, const MatrixData& value);
std::optional<DataReference> ReferenceStatistics(
    ResourceId resourceId, const StatisticsSummary& value);
}
