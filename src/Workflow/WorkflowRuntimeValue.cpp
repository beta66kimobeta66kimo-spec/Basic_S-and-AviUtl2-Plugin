#include "Workflow/WorkflowRuntimeValue.h"

#include "MatrixData.h"
#include "MathematicalRelation.h"
#include "Statistics.h"
#include "TypedDataset.h"
#include "XYDataModel.h"

#include <cmath>
#include <utility>

namespace Workflow
{
RuntimeValue::RuntimeValue(ValueType type, Payload payload)
    : type_(type), payload_(std::move(payload))
{
}

std::optional<RuntimeValue> RuntimeValue::Scalar(double value)
{
    if (!std::isfinite(value)) return std::nullopt;
    return RuntimeValue(ValueType::Scalar, value);
}

std::optional<RuntimeValue> RuntimeValue::Relation(
    Mathematics::MathematicalRelation value)
{
    if (value.schemaVersion != 1 || (value.clauses.empty() &&
        value.branches.empty())) return std::nullopt;
    return RuntimeValue(ValueType::MathematicalRelation,
        std::make_shared<const Mathematics::MathematicalRelation>(std::move(value)));
}

std::optional<RuntimeValue> RuntimeValue::Series(DataModel::DataSeries value)
{
    if (!DataModel::ValidateDataSeries(value)) return std::nullopt;
    return RuntimeValue(ValueType::Series,
        std::make_shared<const DataModel::DataSeries>(std::move(value)));
}

std::optional<RuntimeValue> RuntimeValue::Matrix(MatrixData value)
{
    if (!value.IsValid()) return std::nullopt;
    return RuntimeValue(ValueType::Matrix,
        std::make_shared<const MatrixData>(std::move(value)));
}

std::optional<RuntimeValue> RuntimeValue::Dataset(DataModel::TypedDataset value)
{
    if (!value.IsValid()) return std::nullopt;
    return RuntimeValue(ValueType::Dataset,
        std::make_shared<const DataModel::TypedDataset>(std::move(value)));
}

std::optional<RuntimeValue> RuntimeValue::Statistics(StatisticsSummary value)
{
    if (value.count == 0 || !std::isfinite(value.mean) ||
        !std::isfinite(value.median) || !std::isfinite(value.variance) ||
        !std::isfinite(value.standardDeviation)) return std::nullopt;
    return RuntimeValue(ValueType::StatisticsResult,
        std::make_shared<const StatisticsSummary>(std::move(value)));
}

std::optional<RuntimeValue> RuntimeValue::Reference(DataReference value)
{
    if (!value.IsValid() || value.type == ValueType::Scalar ||
        value.type == ValueType::MathematicalRelation ||
        value.type == ValueType::Series || value.type == ValueType::Matrix ||
        value.type == ValueType::Dataset ||
        value.type == ValueType::StatisticsResult) return std::nullopt;
    const ValueType type = value.type;
    return RuntimeValue(type, std::move(value));
}

ValueType RuntimeValue::Type() const noexcept { return type_; }

bool RuntimeValue::IsValid() const noexcept
{
    switch (type_)
    {
    case ValueType::Scalar:
        return AsScalar() && std::isfinite(*AsScalar());
    case ValueType::MathematicalRelation:
        return AsRelation() != nullptr;
    case ValueType::Series:
        return AsSeries() && DataModel::ValidateDataSeries(*AsSeries());
    case ValueType::Matrix:
        return AsMatrix() && AsMatrix()->IsValid();
    case ValueType::StatisticsResult:
        return AsStatistics() && AsStatistics()->count > 0;
    case ValueType::Dataset:
        return AsDataset() && AsDataset()->IsValid();
    case ValueType::VisualOutput:
        return AsReference() && AsReference()->IsValid() &&
            AsReference()->type == type_;
    }
    return false;
}

const double* RuntimeValue::AsScalar() const noexcept
{
    return std::get_if<double>(&payload_);
}

const Mathematics::MathematicalRelation* RuntimeValue::AsRelation() const noexcept
{
    const auto value = std::get_if<
        std::shared_ptr<const Mathematics::MathematicalRelation>>(&payload_);
    return value && *value ? value->get() : nullptr;
}

const DataModel::DataSeries* RuntimeValue::AsSeries() const noexcept
{
    const auto value = std::get_if<std::shared_ptr<const DataModel::DataSeries>>(
        &payload_);
    return value && *value ? value->get() : nullptr;
}

const MatrixData* RuntimeValue::AsMatrix() const noexcept
{
    const auto value = std::get_if<std::shared_ptr<const MatrixData>>(&payload_);
    return value && *value ? value->get() : nullptr;
}

const DataModel::TypedDataset* RuntimeValue::AsDataset() const noexcept
{
    const auto value = std::get_if<std::shared_ptr<const DataModel::TypedDataset>>(
        &payload_);
    return value && *value ? value->get() : nullptr;
}

const StatisticsSummary* RuntimeValue::AsStatistics() const noexcept
{
    const auto value = std::get_if<std::shared_ptr<const StatisticsSummary>>(
        &payload_);
    return value && *value ? value->get() : nullptr;
}

const DataReference* RuntimeValue::AsReference() const noexcept
{
    return std::get_if<DataReference>(&payload_);
}

}
