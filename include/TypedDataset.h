#pragma once
#include "DatasetRowStorage.h"

#include <compare>
#include <cstddef>
#include <cstdint>
#include <cmath>
#include <limits>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace DataModel
{
inline constexpr std::uint32_t kTypedDatasetSchemaVersionV1 = 1;
inline constexpr std::uint32_t kTypedDatasetSchemaVersionV2 = 2;
inline constexpr std::uint32_t kTypedDatasetSchemaVersion = 3;

enum class DatasetCellStatus
{
    Finite,
    Valid = Finite,
    Missing,
    Undefined,
    PositiveInfinity,
    NegativeInfinity,
    DoesNotExist,
    Unsupported,
    Indeterminate,
    Invalid
};

enum class DatasetColumnRole
{
    Value,
    IndependentVariable,
    DependentVariable,
    Parameter,
    RelationId,
    BranchId
};

enum class DatasetValueType
{
    Numeric,
    Categorical,
    Ordinal,
    Temporal,
    Textual,
    Int64,
    Boolean
};

// Temporal storage is a signed integer in the unit declared by the column.
// These representations are locale independent and deliberately unrelated to
// presentation/animation time.
enum class DatasetTemporalKind
{
    InstantUnixNanoseconds,
    DateDaysSinceUnixEpoch,
    DurationNanoseconds,
    // Wall-clock civil time with no timezone or UTC-offset semantics.  It is
    // stored on the Unix civil epoch only to retain nanosecond precision and
    // deterministic ordering; it must never be interpreted as an instant.
    LocalDateTimeNanoseconds
};

struct DatasetCategory
{
    std::string id;
    std::string displayName;

    auto operator<=>(const DatasetCategory&) const = default;
};

struct DatasetColumn
{
    // The first four fields retain their v1 order for source compatibility
    // with existing Relation Sampling aggregate initialization.
    std::string id;
    std::string displayName;
    DatasetColumnRole role = DatasetColumnRole::Value;
    DatasetValueType valueType = DatasetValueType::Numeric;

    std::optional<std::string> unit;
    // Vector order is the explicit statistical order for Ordinal columns.
    // Categorical columns also use stable IDs, but vector order has no implied
    // statistical meaning.
    std::vector<DatasetCategory> categories;
    DatasetTemporalKind temporalKind =
        DatasetTemporalKind::InstantUnixNanoseconds;

    auto operator<=>(const DatasetColumn&) const = default;
};

enum class DatasetCellPayloadKind
{
    Numeric,
    Category,
    Temporal,
    Textual,
    Int64,
    Boolean
};

struct DatasetCell
{
    // status/value remain first so legacy {status, double} initialization is
    // still a numeric cell. Non-valid status values never masquerade as data.
    DatasetCellStatus status = DatasetCellStatus::Missing;
    double value = 0.0;

    DatasetCellPayloadKind payloadKind = DatasetCellPayloadKind::Numeric;
    std::string textValue;
    std::int64_t temporalValue = 0;

    // The existing serialized signed slot also carries exact Int64/Boolean
    // payloads in schema 3. Read it through the typed accessors below.
    [[nodiscard]] static DatasetCell Integer(std::int64_t input) noexcept
    {
        DatasetCell result;
        result.status=DatasetCellStatus::Finite;
        result.payloadKind=DatasetCellPayloadKind::Int64;
        result.temporalValue=input;
        return result;
    }
    [[nodiscard]] static DatasetCell Boolean(bool input) noexcept
    {
        auto result=Integer(input?1:0);
        result.payloadKind=DatasetCellPayloadKind::Boolean;
        return result;
    }
    [[nodiscard]] static DatasetCell Invalid(std::string raw)
    {
        DatasetCell result;
        result.status=DatasetCellStatus::Invalid;
        result.textValue=std::move(raw);
        return result;
    }
    [[nodiscard]] std::optional<std::int64_t> IntegerValue() const noexcept
    {
        if(status!=DatasetCellStatus::Finite || payloadKind!=DatasetCellPayloadKind::Int64)
            return std::nullopt;
        return temporalValue;
    }
    [[nodiscard]] std::optional<bool> BooleanValue() const noexcept
    {
        if(status!=DatasetCellStatus::Finite || payloadKind!=DatasetCellPayloadKind::Boolean ||
            (temporalValue!=0 && temporalValue!=1)) return std::nullopt;
        return temporalValue==1;
    }

    [[nodiscard]] static DatasetCell Finite(double input) noexcept;
    [[nodiscard]] static DatasetCell Category(std::string categoryId);
    [[nodiscard]] static DatasetCell Temporal(std::int64_t value) noexcept;
    [[nodiscard]] static DatasetCell Text(std::string text);
    [[nodiscard]] static DatasetCell Missing() noexcept;

    [[nodiscard]] bool HasFiniteValue() const noexcept;
    [[nodiscard]] bool HasCategoryValue() const noexcept;
    [[nodiscard]] bool HasTemporalValue() const noexcept;
    [[nodiscard]] bool HasTextValue() const noexcept;

    auto operator<=>(const DatasetCell&) const = default;
};

struct DatasetRowProvenance
{
    std::string sourceId;
    std::string relationId;
    std::string branchId;

    auto operator<=>(const DatasetRowProvenance&) const = default;
};

struct DatasetRow
{
    std::uint64_t stableId = 0;
    std::vector<DatasetCell> cells;
    DatasetRowProvenance provenance;

    auto operator<=>(const DatasetRow&) const = default;
};

enum class DatasetOrigin
{
    Raw,
    Derived
};

struct DatasetLineageEntry
{
    std::string sourceDatasetId;
    std::string transformationId;

    auto operator<=>(const DatasetLineageEntry&) const = default;
};

struct DatasetCardinality
{
    std::optional<std::uint64_t> originalObservationCount;
    std::uint64_t recordCount = 0;
    std::optional<std::uint64_t> derivedRecordCount;

    auto operator<=>(const DatasetCardinality&) const = default;
};

struct TypedDataset
{
    std::uint32_t schemaVersion = kTypedDatasetSchemaVersion;
    std::vector<DatasetColumn> columns;
    DatasetRowStorage<DatasetRow> rows;
    std::string sourceId;

    DatasetOrigin origin = DatasetOrigin::Raw;
    std::vector<DatasetLineageEntry> lineage;
    // Unknown is represented by nullopt. In particular, a derived record
    // count must never be invented as its original observation count.
    std::optional<std::uint64_t> originalObservationCount;

    [[nodiscard]] bool IsValid() const noexcept;
    [[nodiscard]] std::optional<DatasetCardinality> Cardinality() const noexcept;

    auto operator<=>(const TypedDataset&) const = default;
};

inline DatasetCell DatasetCell::Finite(double input) noexcept
{
    DatasetCell result;
    result.status = std::isfinite(input) ? DatasetCellStatus::Finite :
        std::isnan(input) ? DatasetCellStatus::Undefined :
        std::signbit(input) ? DatasetCellStatus::NegativeInfinity :
        DatasetCellStatus::PositiveInfinity;
    result.value = std::isfinite(input) ? input : 0.0;
    return result;
}

inline DatasetCell DatasetCell::Category(std::string categoryId)
{
    DatasetCell result;
    result.status = DatasetCellStatus::Finite;
    result.payloadKind = DatasetCellPayloadKind::Category;
    result.textValue = std::move(categoryId);
    return result;
}

inline DatasetCell DatasetCell::Temporal(std::int64_t value) noexcept
{
    DatasetCell result;
    result.status = DatasetCellStatus::Finite;
    result.payloadKind = DatasetCellPayloadKind::Temporal;
    result.temporalValue = value;
    return result;
}

inline DatasetCell DatasetCell::Text(std::string text)
{
    DatasetCell result;
    result.status = DatasetCellStatus::Finite;
    result.payloadKind = DatasetCellPayloadKind::Textual;
    result.textValue = std::move(text);
    return result;
}

inline DatasetCell DatasetCell::Missing() noexcept { return {}; }

inline bool DatasetCell::HasFiniteValue() const noexcept
{
    return status == DatasetCellStatus::Finite &&
        payloadKind == DatasetCellPayloadKind::Numeric && std::isfinite(value);
}

inline bool DatasetCell::HasCategoryValue() const noexcept
{
    return status == DatasetCellStatus::Finite &&
        payloadKind == DatasetCellPayloadKind::Category && !textValue.empty();
}

inline bool DatasetCell::HasTemporalValue() const noexcept
{
    return status == DatasetCellStatus::Finite &&
        payloadKind == DatasetCellPayloadKind::Temporal;
}

inline bool DatasetCell::HasTextValue() const noexcept
{
    return status == DatasetCellStatus::Finite &&
        payloadKind == DatasetCellPayloadKind::Textual;
}

namespace DatasetDetail
{
inline bool IsKnown(DatasetColumnRole value) noexcept
{
    switch (value)
    {
    case DatasetColumnRole::Value:
    case DatasetColumnRole::IndependentVariable:
    case DatasetColumnRole::DependentVariable:
    case DatasetColumnRole::Parameter:
    case DatasetColumnRole::RelationId:
    case DatasetColumnRole::BranchId: return true;
    }
    return false;
}

inline bool IsKnown(DatasetOrigin value) noexcept
{
    return value == DatasetOrigin::Raw || value == DatasetOrigin::Derived;
}

inline bool IsKnown(DatasetValueType value) noexcept
{
    switch (value)
    {
    case DatasetValueType::Numeric:
    case DatasetValueType::Categorical:
    case DatasetValueType::Ordinal:
    case DatasetValueType::Temporal:
    case DatasetValueType::Textual:
    case DatasetValueType::Int64:
    case DatasetValueType::Boolean: return true;
    }
    return false;
}

inline bool IsKnown(DatasetTemporalKind value) noexcept
{
    switch (value)
    {
    case DatasetTemporalKind::InstantUnixNanoseconds:
    case DatasetTemporalKind::DateDaysSinceUnixEpoch:
    case DatasetTemporalKind::DurationNanoseconds:
    case DatasetTemporalKind::LocalDateTimeNanoseconds: return true;
    }
    return false;
}

inline bool IsDiagnosticStatus(DatasetCellStatus status) noexcept
{
    return status == DatasetCellStatus::Missing ||
        status == DatasetCellStatus::DoesNotExist ||
        status == DatasetCellStatus::Unsupported ||
        status == DatasetCellStatus::Indeterminate;
}

inline bool HasCleanInactivePayload(const DatasetCell& cell) noexcept
{
    return cell.payloadKind == DatasetCellPayloadKind::Numeric &&
        cell.value == 0.0 && cell.textValue.empty() &&
        cell.temporalValue == 0;
}

inline bool IsCellValidForColumn(const DatasetCell& cell,
    const DatasetColumn& column, const std::set<std::string>& categoryIds)
{
    if (!std::isfinite(cell.value)) return false;
    if(cell.status==DatasetCellStatus::Invalid)
        return cell.payloadKind==DatasetCellPayloadKind::Numeric &&
            cell.value==0.0 && cell.temporalValue==0;
    if (IsDiagnosticStatus(cell.status)) return HasCleanInactivePayload(cell);
    if (cell.status == DatasetCellStatus::Undefined ||
        cell.status == DatasetCellStatus::PositiveInfinity ||
        cell.status == DatasetCellStatus::NegativeInfinity)
        return column.valueType == DatasetValueType::Numeric &&
            cell.payloadKind == DatasetCellPayloadKind::Numeric &&
            cell.textValue.empty() && cell.temporalValue == 0;
    if (cell.status != DatasetCellStatus::Finite) return false;

    switch (column.valueType)
    {
    case DatasetValueType::Int64:
        return cell.payloadKind==DatasetCellPayloadKind::Int64 &&
            cell.value==0.0 && cell.textValue.empty();
    case DatasetValueType::Boolean:
        return cell.payloadKind==DatasetCellPayloadKind::Boolean &&
            cell.value==0.0 && cell.textValue.empty() &&
            (cell.temporalValue==0 || cell.temporalValue==1);
    case DatasetValueType::Numeric:
        return cell.payloadKind == DatasetCellPayloadKind::Numeric &&
            cell.textValue.empty() && cell.temporalValue == 0;
    case DatasetValueType::Categorical:
    case DatasetValueType::Ordinal:
        return cell.payloadKind == DatasetCellPayloadKind::Category &&
            cell.value == 0.0 && !cell.textValue.empty() &&
            cell.temporalValue == 0 && categoryIds.contains(cell.textValue);
    case DatasetValueType::Temporal:
        return cell.payloadKind == DatasetCellPayloadKind::Temporal &&
            cell.value == 0.0 && cell.textValue.empty();
    case DatasetValueType::Textual:
        return cell.payloadKind == DatasetCellPayloadKind::Textual &&
            cell.value == 0.0 && cell.temporalValue == 0;
    }
    return false;
}
}

inline bool TypedDataset::IsValid() const noexcept
{
    if ((schemaVersion != kTypedDatasetSchemaVersionV1 &&
         schemaVersion != kTypedDatasetSchemaVersionV2 &&
         schemaVersion != kTypedDatasetSchemaVersion) || columns.empty())
        return false;
    if (schemaVersion == kTypedDatasetSchemaVersionV1 &&
        (origin != DatasetOrigin::Raw || !lineage.empty() ||
         originalObservationCount.has_value())) return false;

    std::set<std::string> columnIds;
    std::vector<std::set<std::string>> categoryIds(columns.size());
    for (std::size_t index = 0; index < columns.size(); ++index)
    {
        const DatasetColumn& column = columns[index];
        if(schemaVersion<3 && (column.valueType==DatasetValueType::Int64 ||
            column.valueType==DatasetValueType::Boolean)) return false;
        if (column.id.empty() || column.displayName.empty() ||
            !DatasetDetail::IsKnown(column.role) ||
            !DatasetDetail::IsKnown(column.valueType) ||
            !columnIds.insert(column.id).second ||
            (column.unit && column.unit->empty())) return false;
        if (schemaVersion == kTypedDatasetSchemaVersionV1 &&
            (column.valueType != DatasetValueType::Numeric || column.unit ||
             !column.categories.empty())) return false;
        const bool categoryColumn =
            column.valueType == DatasetValueType::Categorical ||
            column.valueType == DatasetValueType::Ordinal;
        if (categoryColumn && column.categories.empty()) return false;
        if (!categoryColumn && !column.categories.empty()) return false;
        if (column.valueType == DatasetValueType::Temporal &&
            !DatasetDetail::IsKnown(column.temporalKind)) return false;
        for (const auto& category : column.categories)
            if (category.id.empty() || category.displayName.empty() ||
                !categoryIds[index].insert(category.id).second) return false;
    }

    if (!DatasetDetail::IsKnown(origin)) return false;
    for (const auto& entry : lineage)
        if (entry.sourceDatasetId.empty() || entry.transformationId.empty())
            return false;
    if (origin == DatasetOrigin::Raw && !lineage.empty()) return false;

    std::set<std::uint64_t> rowIds;
    for (const auto& row : rows)
    {
        if (row.stableId == 0 || !rowIds.insert(row.stableId).second ||
            row.cells.size() != columns.size()) return false;
        for (std::size_t index = 0; index < row.cells.size(); ++index)
            if ((schemaVersion<3 && row.cells[index].status==DatasetCellStatus::Invalid) ||
                !DatasetDetail::IsCellValidForColumn(
                    row.cells[index], columns[index], categoryIds[index]))
                return false;
    }
    return Cardinality().has_value();
}

inline std::optional<DatasetCardinality> TypedDataset::Cardinality() const noexcept
{
    if constexpr (sizeof(std::size_t) > sizeof(std::uint64_t))
        if (rows.size() > (std::numeric_limits<std::uint64_t>::max)())
            return std::nullopt;
    DatasetCardinality result;
    result.originalObservationCount = originalObservationCount;
    result.recordCount = static_cast<std::uint64_t>(rows.size());
    if (origin == DatasetOrigin::Derived)
        result.derivedRecordCount = result.recordCount;
    return result;
}
}
