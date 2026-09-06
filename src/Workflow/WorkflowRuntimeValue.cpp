#include "Workflow/WorkflowRuntimeValue.h"

#include "MatrixData.h"
#include "Statistics.h"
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
        value.type == ValueType::Series || value.type == ValueType::Matrix ||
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
    case ValueType::Series:
        return AsSeries() && DataModel::ValidateDataSeries(*AsSeries());
    case ValueType::Matrix:
        return AsMatrix() && AsMatrix()->IsValid();
    case ValueType::StatisticsResult:
        return AsStatistics() && AsStatistics()->count > 0;
    case ValueType::Dataset:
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
