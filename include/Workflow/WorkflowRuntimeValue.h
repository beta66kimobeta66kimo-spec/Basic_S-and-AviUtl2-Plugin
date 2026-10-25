#pragma once

#include "WorkflowValue.h"

#include <memory>
#include <optional>
#include <variant>

namespace DataModel { struct DataSeries; }
namespace DataModel { struct TypedDataset; }
class MatrixData;
struct StatisticsSummary;
namespace Mathematics { struct MathematicalRelation; }

namespace Workflow
{
// Runtime values are immutable snapshots. Copying a value may share a const
// payload, so branching consumers cannot mutate an upstream result in place.
class RuntimeValue
{
public:
    static std::optional<RuntimeValue> Scalar(double value);
    static std::optional<RuntimeValue> Relation(
        Mathematics::MathematicalRelation value);
    static std::optional<RuntimeValue> Series(DataModel::DataSeries value);
    static std::optional<RuntimeValue> Matrix(MatrixData value);
    static std::optional<RuntimeValue> Dataset(DataModel::TypedDataset value);
    static std::optional<RuntimeValue> Statistics(StatisticsSummary value);
    static std::optional<RuntimeValue> Reference(DataReference value);

    [[nodiscard]] ValueType Type() const noexcept;
    [[nodiscard]] bool IsValid() const noexcept;
    [[nodiscard]] const double* AsScalar() const noexcept;
    [[nodiscard]] const Mathematics::MathematicalRelation* AsRelation() const noexcept;
    [[nodiscard]] const DataModel::DataSeries* AsSeries() const noexcept;
    [[nodiscard]] const MatrixData* AsMatrix() const noexcept;
    [[nodiscard]] const DataModel::TypedDataset* AsDataset() const noexcept;
    [[nodiscard]] const StatisticsSummary* AsStatistics() const noexcept;
    [[nodiscard]] const DataReference* AsReference() const noexcept;

private:
    using Payload = std::variant<std::monostate, double,
        std::shared_ptr<const Mathematics::MathematicalRelation>,
        std::shared_ptr<const DataModel::DataSeries>,
        std::shared_ptr<const MatrixData>,
        std::shared_ptr<const DataModel::TypedDataset>,
        std::shared_ptr<const StatisticsSummary>, DataReference>;

    RuntimeValue(ValueType type, Payload payload);

    ValueType type_ = ValueType::Scalar;
    Payload payload_;
};
}
