#include "DatasetRelationalTransform.h"

#include <algorithm>
#include <charconv>
#include <chrono>
#include <cmath>
#include <limits>
#include <map>
#include <set>
#include <sstream>

namespace DataModel
{
namespace
{
std::optional<std::size_t> ColumnIndex(const TypedDataset& dataset,
    const std::string& id)
{
    const auto found = std::find_if(dataset.columns.begin(),
        dataset.columns.end(), [&](const auto& column) { return column.id == id; });
    if (found == dataset.columns.end()) return std::nullopt;
    return static_cast<std::size_t>(found - dataset.columns.begin());
}

std::string CellKey(const DatasetCell& cell)
{
    if (cell.status != DatasetCellStatus::Finite) return {};
    if (cell.HasFiniteValue())
    {
        char buffer[64]{};
        const auto converted = std::to_chars(buffer, buffer + sizeof(buffer),
            cell.value, std::chars_format::general, 17);
        return "n:" + std::string(buffer, converted.ptr);
    }
    if (cell.HasTemporalValue()) return "t:" + std::to_string(cell.temporalValue);
    if (const auto value=cell.IntegerValue()) return "i:" + std::to_string(*value);
    if (const auto value=cell.BooleanValue()) return *value?"b:true":"b:false";
    if (cell.HasCategoryValue()) return "c:" + cell.textValue;
    if (cell.HasTextValue()) return "s:" + cell.textValue;
    return {};
}

std::optional<std::string> RowKey(const DatasetRow& row,
    const std::vector<std::size_t>& columns)
{
    std::string result;
    for (const auto column : columns)
    {
        if (column >= row.cells.size() ||
            row.cells[column].status != DatasetCellStatus::Finite) return std::nullopt;
        const auto component = CellKey(row.cells[column]);
        if (component.empty()) return std::nullopt;
        result += std::to_string(component.size()) + ":" + component + "|";
    }
    return result;
}

std::uint64_t StableHash(std::string_view value) noexcept
{
    std::uint64_t hash = 1469598103934665603ull;
    for (const unsigned char byte : value)
    {
        hash ^= byte;
        hash *= 1099511628211ull;
    }
    return hash == 0 ? 1 : hash;
}

std::uint64_t UniqueRowId(std::string value, std::set<std::uint64_t>& used)
{
    auto candidate = StableHash(value);
    while (candidate == 0 || used.contains(candidate)) ++candidate;
    used.insert(candidate);
    return candidate;
}

void AppendLineage(TypedDataset& output, const TypedDataset& source,
    const std::string& transformationId)
{
    for (const auto& entry : source.lineage)
        if (std::find(output.lineage.begin(), output.lineage.end(), entry) ==
            output.lineage.end()) output.lineage.push_back(entry);
    const DatasetLineageEntry direct{source.sourceId, transformationId};
    if (!direct.sourceDatasetId.empty() &&
        std::find(output.lineage.begin(), output.lineage.end(), direct) ==
            output.lineage.end()) output.lineage.push_back(direct);
}

bool CompatibleJoinColumns(const DatasetColumn& left,
    const DatasetColumn& right) noexcept
{
    if (left.valueType != right.valueType || left.unit != right.unit) return false;
    return left.valueType != DatasetValueType::Temporal ||
        left.temporalKind == right.temporalKind;
}

const char* ValueTypeName(DatasetValueType value) noexcept
{
    switch (value)
    {
    case DatasetValueType::Numeric: return "Numeric";
    case DatasetValueType::Categorical: return "Categorical";
    case DatasetValueType::Ordinal: return "Ordinal";
    case DatasetValueType::Temporal: return "Temporal";
    case DatasetValueType::Textual: return "Textual";
    }
    return "Unknown";
}

const char* TemporalKindName(DatasetTemporalKind value) noexcept
{
    switch (value)
    {
    case DatasetTemporalKind::InstantUnixNanoseconds:
        return "InstantUnixNanoseconds";
    case DatasetTemporalKind::DateDaysSinceUnixEpoch:
        return "DateDaysSinceUnixEpoch";
    case DatasetTemporalKind::DurationNanoseconds:
        return "DurationNanoseconds";
    case DatasetTemporalKind::LocalDateTimeNanoseconds:
        return "LocalDateTimeNanoseconds";
    }
    return "Unknown";
}

std::string JoinColumnDescription(std::string_view side,
    const TypedDataset& dataset, const DatasetColumn& column)
{
    std::string result(side);
    result += " dataset '" + (dataset.sourceId.empty() ? std::string{"<unnamed>"} :
        dataset.sourceId) + "', column '" + column.displayName + "' [" +
        column.id + "]: type=" + ValueTypeName(column.valueType) +
        ", temporal=";
    result += column.valueType == DatasetValueType::Temporal
        ? TemporalKindName(column.temporalKind) : "n/a";
    result += ", unit=" + column.unit.value_or("<none>");
    return result;
}

std::string JoinColumnMismatch(const TypedDataset& left,
    const DatasetColumn& leftColumn, const TypedDataset& right,
    const DatasetColumn& rightColumn)
{
    std::string reason;
    if (leftColumn.valueType != rightColumn.valueType)
        reason = "physical types differ (" +
            std::string(ValueTypeName(leftColumn.valueType)) + " vs " +
            ValueTypeName(rightColumn.valueType) + ")";
    else if (leftColumn.valueType == DatasetValueType::Temporal &&
        leftColumn.temporalKind != rightColumn.temporalKind)
        reason = "temporal kinds differ (" +
            std::string(TemporalKindName(leftColumn.temporalKind)) + " vs " +
            TemporalKindName(rightColumn.temporalKind) + ")";
    else
        reason = "units differ (" + leftColumn.unit.value_or("<none>") +
            " vs " + rightColumn.unit.value_or("<none>") + ")";
    return "Join key mismatch: " + JoinColumnDescription("left", left,
        leftColumn) + "; " + JoinColumnDescription("right", right,
        rightColumn) + "; reason: " + reason + ".";
}

DatasetRelationalStatus ValidateDatasets(const TypedDataset& left,
    const TypedDataset* right, std::string& diagnostic)
{
    if (!left.IsValid() || (right && !right->IsValid()))
    {
        diagnostic = "The relational transformation input Dataset is invalid.";
        return DatasetRelationalStatus::InvalidDataset;
    }
    return DatasetRelationalStatus::Ready;
}

std::optional<int> ParseFixedInt(std::string_view text, std::size_t offset,
    std::size_t length)
{
    if (offset + length > text.size()) return std::nullopt;
    int value = 0;
    const auto first = text.data() + offset;
    const auto parsed = std::from_chars(first, first + length, value);
    if (parsed.ec != std::errc{} || parsed.ptr != first + length) return std::nullopt;
    return value;
}

struct ParsedDateTime
{
    std::chrono::year_month_day date;
    int hour = 0;
    int minute = 0;
    int second = 0;
    std::int64_t fractionNanoseconds = 0;
};

std::optional<ParsedDateTime> ParseIso(std::string_view text, bool dateOnly,
    bool utc)
{
    const std::size_t minimum = dateOnly ? 10 : (utc ? 20 : 19);
    if (text.size() < minimum || text[4] != '-' || text[7] != '-') return std::nullopt;
    const auto year = ParseFixedInt(text, 0, 4);
    const auto month = ParseFixedInt(text, 5, 2);
    const auto day = ParseFixedInt(text, 8, 2);
    if (!year || !month || !day) return std::nullopt;
    ParsedDateTime result{std::chrono::year{*year} /
        std::chrono::month{static_cast<unsigned>(*month)} /
        std::chrono::day{static_cast<unsigned>(*day)}};
    if (!result.date.ok()) return std::nullopt;
    if (dateOnly) return text.size() == 10 ? std::optional{result} : std::nullopt;
    if (text[10] != 'T' || text[13] != ':' || text[16] != ':') return std::nullopt;
    const auto hour = ParseFixedInt(text, 11, 2);
    const auto minute = ParseFixedInt(text, 14, 2);
    const auto second = ParseFixedInt(text, 17, 2);
    if (!hour || !minute || !second || *hour > 23 || *minute > 59 ||
        *second > 59) return std::nullopt;
    result.hour = *hour;
    result.minute = *minute;
    result.second = *second;
    std::size_t position = 19;
    if (position < text.size() && text[position] == '.')
    {
        ++position;
        const auto start = position;
        std::int64_t fraction = 0;
        while (position < text.size() && text[position] >= '0' &&
            text[position] <= '9' && position - start < 9)
            fraction = fraction * 10 + (text[position++] - '0');
        if (position == start || (position < text.size() && text[position] >= '0' &&
            text[position] <= '9')) return std::nullopt;
        for (std::size_t digits = position - start; digits < 9; ++digits)
            fraction *= 10;
        result.fractionNanoseconds = fraction;
    }
    if (utc)
    {
        if (position + 1 != text.size() || text[position] != 'Z') return std::nullopt;
    }
    else if (position != text.size()) return std::nullopt;
    return result;
}

std::optional<std::int64_t> ToTemporalValue(std::string_view text,
    TemporalInputFormat format)
{
    const bool dateOnly = format == TemporalInputFormat::IsoDate;
    const bool utc = format == TemporalInputFormat::IsoUtcDateTime;
    const auto parsed = ParseIso(text, dateOnly, utc);
    if (!parsed) return std::nullopt;
    const auto days = std::chrono::sys_days{parsed->date}.time_since_epoch().count();
    if (dateOnly) return static_cast<std::int64_t>(days);
    constexpr std::int64_t nanosPerSecond = 1'000'000'000ll;
    constexpr std::int64_t secondsPerDay = 86'400ll;
    if (days > (std::numeric_limits<std::int64_t>::max)() /
        (secondsPerDay * nanosPerSecond) ||
        days < (std::numeric_limits<std::int64_t>::min)() /
        (secondsPerDay * nanosPerSecond)) return std::nullopt;
    return static_cast<std::int64_t>(days) * secondsPerDay * nanosPerSecond +
        (parsed->hour * 3600ll + parsed->minute * 60ll + parsed->second) *
            nanosPerSecond + parsed->fractionNanoseconds;
}
}

DatasetJoinResult JoinDatasets(const TypedDataset& left,
    const TypedDataset& right, const DatasetJoinSpecification& specification,
    std::string outputDatasetId, std::string transformationId)
{
    DatasetJoinResult result;
    if (ValidateDatasets(left, &right, result.diagnostic) !=
        DatasetRelationalStatus::Ready) return result;
    if (outputDatasetId.empty() || transformationId.empty() ||
        specification.leftKeyColumnIds.empty() ||
        specification.leftKeyColumnIds.size() !=
            specification.rightKeyColumnIds.size() ||
        specification.matchMissingKeys || specification.rightColumnIdSuffix.empty())
    {
        result.status = DatasetRelationalStatus::InvalidParameter;
        result.diagnostic = "Join keys, output identity, and a right-column suffix are required; missing keys cannot match.";
        return result;
    }
    std::vector<std::size_t> leftKeys, rightKeys;
    for (std::size_t index = 0; index < specification.leftKeyColumnIds.size(); ++index)
    {
        const auto leftIndex = ColumnIndex(left, specification.leftKeyColumnIds[index]);
        const auto rightIndex = ColumnIndex(right, specification.rightKeyColumnIds[index]);
        if (!leftIndex || !rightIndex)
        {
            result.status = DatasetRelationalStatus::MissingColumn;
            result.diagnostic = "A selected join key does not exist.";
            return result;
        }
        if (!CompatibleJoinColumns(left.columns[*leftIndex], right.columns[*rightIndex]))
        {
            result.status = DatasetRelationalStatus::IncompatibleType;
            result.diagnostic = JoinColumnMismatch(left,
                left.columns[*leftIndex], right, right.columns[*rightIndex]);
            return result;
        }
        leftKeys.push_back(*leftIndex);
        rightKeys.push_back(*rightIndex);
    }

    result.dataset.schemaVersion = kTypedDatasetSchemaVersion;
    result.dataset.sourceId = std::move(outputDatasetId);
    result.dataset.origin = DatasetOrigin::Derived;
    result.dataset.columns = left.columns;
    std::set<std::string> outputColumnIds;
    for (const auto& column : result.dataset.columns) outputColumnIds.insert(column.id);
    for (auto column : right.columns)
    {
        if (outputColumnIds.contains(column.id))
        {
            const auto base = column.id + specification.rightColumnIdSuffix;
            column.id = base;
            for (std::size_t serial = 2; outputColumnIds.contains(column.id); ++serial)
                column.id = base + std::to_string(serial);
            column.displayName += specification.rightDisplayNameSuffix;
        }
        outputColumnIds.insert(column.id);
        result.dataset.columns.push_back(std::move(column));
    }
    std::map<std::string, std::vector<std::size_t>> rightIndex;
    for (std::size_t index = 0; index < right.rows.size(); ++index)
        if (const auto key = RowKey(right.rows[index], rightKeys))
            rightIndex[*key].push_back(index);
    std::set<std::uint64_t> usedIds;
    for (const auto& leftRow : left.rows)
    {
        const auto key = RowKey(leftRow, leftKeys);
        const auto found = key ? rightIndex.find(*key) : rightIndex.end();
        if (found == rightIndex.end())
        {
            if (specification.mode != DatasetJoinMode::Left) continue;
            DatasetRow output;
            output.stableId = UniqueRowId("join:" + transformationId + ":" +
                std::to_string(leftRow.stableId) + ":none", usedIds);
            output.cells = leftRow.cells;
            output.cells.resize(left.columns.size() + right.columns.size(),
                DatasetCell::Missing());
            output.provenance = {left.sourceId, "left-unmatched", transformationId};
            result.dataset.rows.push_back(std::move(output));
            ++result.unmatchedLeftRows;
            continue;
        }
        for (const auto rightRowIndex : found->second)
        {
            const auto& rightRow = right.rows[rightRowIndex];
            DatasetRow output;
            output.stableId = UniqueRowId("join:" + transformationId + ":" +
                std::to_string(leftRow.stableId) + ":" +
                std::to_string(rightRow.stableId), usedIds);
            output.cells = leftRow.cells;
            output.cells.insert(output.cells.end(), rightRow.cells.begin(),
                rightRow.cells.end());
            output.provenance = {left.sourceId + "+" + right.sourceId,
                "matched", transformationId};
            result.dataset.rows.push_back(std::move(output));
            ++result.matchedRows;
        }
    }
    AppendLineage(result.dataset, left, transformationId);
    AppendLineage(result.dataset, right, transformationId);
    result.dataset.originalObservationCount.reset();
    if (!result.dataset.IsValid())
    {
        result.status = DatasetRelationalStatus::EvaluationFailed;
        result.diagnostic = "The joined Dataset failed validation.";
        result.dataset = {};
        return result;
    }
    result.status = DatasetRelationalStatus::Ready;
    return result;
}

DatasetGroupedAggregationResult AggregateDatasetGroups(
    const TypedDataset& source,
    const DatasetGroupedAggregationSpecification& specification,
    std::string outputDatasetId, std::string transformationId)
{
    DatasetGroupedAggregationResult result;
    if (ValidateDatasets(source, nullptr, result.diagnostic) !=
        DatasetRelationalStatus::Ready) return result;
    if (specification.groupColumnIds.empty() || specification.aggregations.empty() ||
        outputDatasetId.empty() || transformationId.empty())
    {
        result.status = DatasetRelationalStatus::InvalidParameter;
        result.diagnostic = "Grouping keys, aggregations, and output identity are required.";
        return result;
    }
    std::vector<std::size_t> groupColumns;
    std::set<std::string> outputIds;
    for (const auto& id : specification.groupColumnIds)
    {
        const auto index = ColumnIndex(source, id);
        if (!index)
        {
            result.status = DatasetRelationalStatus::MissingColumn;
            result.diagnostic = "A grouping column is missing.";
            return result;
        }
        if (!outputIds.insert(id).second)
        {
            result.status = DatasetRelationalStatus::InvalidParameter;
            result.diagnostic = "Grouping column identities must be unique.";
            return result;
        }
        groupColumns.push_back(*index);
    }
    struct ResolvedAggregation
    {
        GroupAggregationSpecification specification;
        std::optional<std::size_t> valueColumn;
    };
    std::vector<ResolvedAggregation> aggregations;
    for (const auto& aggregation : specification.aggregations)
    {
        if (aggregation.outputColumnId.empty() ||
            aggregation.outputDisplayName.empty() ||
            !outputIds.insert(aggregation.outputColumnId).second)
        {
            result.status = DatasetRelationalStatus::InvalidParameter;
            result.diagnostic = "Aggregation output identities must be non-empty and unique.";
            return result;
        }
        std::optional<std::size_t> valueColumn;
        if (aggregation.kind != GroupAggregationKind::CountRows)
        {
            valueColumn = ColumnIndex(source, aggregation.valueColumnId);
            if (!valueColumn)
            {
                result.status = DatasetRelationalStatus::MissingColumn;
                result.diagnostic = "An aggregation value column is missing.";
                return result;
            }
            if (source.columns[*valueColumn].valueType != DatasetValueType::Numeric &&
                source.columns[*valueColumn].valueType != DatasetValueType::Int64)
            {
                result.status = DatasetRelationalStatus::IncompatibleType;
                result.diagnostic = "Numeric aggregations require numeric value columns.";
                return result;
            }
        }
        aggregations.push_back({aggregation, valueColumn});
    }

    std::map<std::string, std::size_t> groupLookup;
    struct Group { std::vector<DatasetCell> keys; std::vector<std::size_t> rows; };
    std::vector<Group> groups;
    for (std::size_t rowIndex = 0; rowIndex < source.rows.size(); ++rowIndex)
    {
        const auto& row = source.rows[rowIndex];
        bool missing = false;
        std::string key;
        std::vector<DatasetCell> keyCells;
        for (const auto column : groupColumns)
        {
            const auto& cell = row.cells[column];
            if (cell.status != DatasetCellStatus::Finite) missing = true;
            const auto component = cell.status == DatasetCellStatus::Finite
                ? CellKey(cell) : "missing:" + std::to_string(static_cast<int>(cell.status));
            key += std::to_string(component.size()) + ":" + component + "|";
            keyCells.push_back(cell);
        }
        if (missing && !specification.includeMissingGroups) continue;
        const auto [found, inserted] = groupLookup.emplace(key, groups.size());
        if (inserted) groups.push_back({std::move(keyCells), {}});
        groups[found->second].rows.push_back(rowIndex);
    }

    result.dataset.schemaVersion = kTypedDatasetSchemaVersion;
    result.dataset.sourceId = std::move(outputDatasetId);
    result.dataset.origin = DatasetOrigin::Derived;
    for (const auto column : groupColumns) result.dataset.columns.push_back(source.columns[column]);
    for (const auto& aggregation : aggregations)
    {
        DatasetColumn column{aggregation.specification.outputColumnId,
            aggregation.specification.outputDisplayName, DatasetColumnRole::Value,
            DatasetValueType::Numeric};
        if (aggregation.valueColumn &&
            aggregation.specification.kind != GroupAggregationKind::CountValid)
            column.unit = source.columns[*aggregation.valueColumn].unit;
        result.dataset.columns.push_back(std::move(column));
    }
    std::set<std::uint64_t> usedIds;
    for (std::size_t groupIndex = 0; groupIndex < groups.size(); ++groupIndex)
    {
        const auto& group = groups[groupIndex];
        DatasetRow output;
        std::string identity;
        for (const auto& key : group.keys) identity += CellKey(key) + "|";
        output.stableId = UniqueRowId("group:" + transformationId + ":" + identity,
            usedIds);
        output.cells = group.keys;
        output.provenance = {source.sourceId, "group:" + identity,
            "rows:" + std::to_string(group.rows.size())};
        for (const auto& aggregation : aggregations)
        {
            if (aggregation.specification.kind == GroupAggregationKind::CountRows)
            {
                output.cells.push_back(DatasetCell::Finite(
                    static_cast<double>(group.rows.size())));
                continue;
            }
            TypedDataset sample;
            sample.columns = {{"value", "Value", DatasetColumnRole::Value,
                source.columns[*aggregation.valueColumn].valueType}};
            sample.sourceId = source.sourceId;
            for (const auto rowIndex : group.rows)
                sample.rows.push_back({source.rows[rowIndex].stableId,
                    {source.rows[rowIndex].cells[*aggregation.valueColumn]}});
            const auto validCount=static_cast<std::size_t>(std::count_if(
                sample.rows.begin(),sample.rows.end(),[](const auto& row)
                {return row.cells.front().HasFiniteValue() || row.cells.front().IntegerValue().has_value();}));
            const auto missingCount=sample.rows.size()-validCount;
            if(aggregation.specification.missingPolicy==MissingValuePolicy::Fail&&
                missingCount!=0)
            {
                result.status=DatasetRelationalStatus::EvaluationFailed;
                result.diagnostic="A grouped aggregation rejected missing observations.";
                return result;
            }
            if(aggregation.specification.kind==GroupAggregationKind::CountValid)
            {
                output.cells.push_back(DatasetCell::Finite(
                    static_cast<double>(validCount)));
                continue;
            }
            if(validCount==0)
            {
                output.cells.push_back(DatasetCell::Missing());
                continue;
            }
            const auto statistics = ComputeDescriptiveStatistics(sample, "value",
                {0.5}, aggregation.specification.missingPolicy);
            if (!statistics.IsReady())
            {
                result.status = DatasetRelationalStatus::EvaluationFailed;
                result.diagnostic = statistics.diagnostic;
                return result;
            }
            if (statistics.validCount != 0)
            {
                double value = 0.0;
                switch (aggregation.specification.kind)
                {
                case GroupAggregationKind::Sum: value = statistics.sum; break;
                case GroupAggregationKind::Mean: value = statistics.mean; break;
                case GroupAggregationKind::Minimum: value = statistics.minimum; break;
                case GroupAggregationKind::Maximum: value = statistics.maximum; break;
                case GroupAggregationKind::Median: value = statistics.median; break;
                default: break;
                }
                output.cells.push_back(DatasetCell::Finite(value));
            }
        }
        result.dataset.rows.push_back(std::move(output));
    }
    AppendLineage(result.dataset, source, transformationId);
    result.dataset.originalObservationCount = source.originalObservationCount;
    if (!result.dataset.IsValid())
    {
        result.status = DatasetRelationalStatus::EvaluationFailed;
        result.diagnostic = "The grouped Dataset failed validation.";
        result.dataset = {};
        return result;
    }
    result.status = DatasetRelationalStatus::Ready;
    return result;
}

DatasetTemporalParseResult ParseDatasetTemporalColumn(
    const TypedDataset& source,
    const DatasetTemporalParseSpecification& specification,
    std::string outputDatasetId, std::string transformationId)
{
    DatasetTemporalParseResult result;
    if (ValidateDatasets(source, nullptr, result.diagnostic) !=
        DatasetRelationalStatus::Ready) return result;
    const auto sourceIndex = ColumnIndex(source, specification.sourceColumnId);
    if (!sourceIndex)
    {
        result.status = DatasetRelationalStatus::MissingColumn;
        result.diagnostic = "The temporal source column is missing.";
        return result;
    }
    if (source.columns[*sourceIndex].valueType != DatasetValueType::Textual ||
        specification.outputColumnId.empty() ||
        specification.outputDisplayName.empty() ||
        ColumnIndex(source, specification.outputColumnId) ||
        outputDatasetId.empty() || transformationId.empty())
    {
        result.status = DatasetRelationalStatus::InvalidParameter;
        result.diagnostic = "Temporal parsing requires a textual source and a unique output column.";
        return result;
    }
    result.dataset = source;
    DatasetColumn output{specification.outputColumnId,
        specification.outputDisplayName, DatasetColumnRole::IndependentVariable,
        DatasetValueType::Temporal};
    output.temporalKind = specification.format == TemporalInputFormat::IsoDate
        ? DatasetTemporalKind::DateDaysSinceUnixEpoch
        : specification.format == TemporalInputFormat::IsoLocalDateTime
            ? DatasetTemporalKind::LocalDateTimeNanoseconds
            : DatasetTemporalKind::InstantUnixNanoseconds;
    result.dataset.columns.push_back(std::move(output));
    for (auto& row : result.dataset.rows)
    {
        const auto& cell = row.cells[*sourceIndex];
        if (cell.status != DatasetCellStatus::Finite)
        {
            if (specification.missingPolicy == MissingValuePolicy::Fail)
            {
                result.status = DatasetRelationalStatus::EvaluationFailed;
                result.diagnostic = "A missing timestamp was rejected by the selected policy.";
                result.dataset = {};
                return result;
            }
            row.cells.push_back(DatasetCell::Missing());
            continue;
        }
        if (!cell.HasTextValue())
        {
            result.status = DatasetRelationalStatus::IncompatibleType;
            result.diagnostic = "Temporal parsing accepts textual input only.";
            result.dataset = {};
            return result;
        }
        const auto parsed = ToTemporalValue(cell.textValue, specification.format);
        if (!parsed)
        {
            result.status = DatasetRelationalStatus::EvaluationFailed;
            result.diagnostic = "A timestamp does not match the explicitly selected ISO format.";
            result.dataset = {};
            return result;
        }
        row.cells.push_back(DatasetCell::Temporal(*parsed));
    }
    result.dataset.schemaVersion = kTypedDatasetSchemaVersion;
    result.dataset.sourceId = std::move(outputDatasetId);
    result.dataset.origin = DatasetOrigin::Derived;
    AppendLineage(result.dataset, source, transformationId);
    if (!result.dataset.IsValid())
    {
        result.status = DatasetRelationalStatus::EvaluationFailed;
        result.diagnostic = "The temporal Dataset failed validation.";
        result.dataset = {};
        return result;
    }
    result.status = DatasetRelationalStatus::Ready;
    return result;
}

DatasetTemporalAnalysis AnalyzeDatasetTemporalColumn(const TypedDataset& source,
    const std::string& columnId, std::optional<std::int64_t> expectedInterval)
{
    DatasetTemporalAnalysis result;
    if (ValidateDatasets(source, nullptr, result.diagnostic) !=
        DatasetRelationalStatus::Ready) return result;
    const auto column = ColumnIndex(source, columnId);
    if (!column)
    {
        result.status = DatasetRelationalStatus::MissingColumn;
        result.diagnostic = "The temporal analysis column is missing.";
        return result;
    }
    if (source.columns[*column].valueType != DatasetValueType::Temporal ||
        (expectedInterval && *expectedInterval <= 0))
    {
        result.status = DatasetRelationalStatus::InvalidParameter;
        result.diagnostic = "Temporal analysis requires a temporal column and a positive expected interval.";
        return result;
    }
    std::vector<std::pair<std::int64_t, std::uint64_t>> values;
    for (const auto& row : source.rows)
    {
        const auto& cell = row.cells[*column];
        if (cell.status != DatasetCellStatus::Finite)
        {
            ++result.missingCount;
            continue;
        }
        if (!cell.HasTemporalValue())
        {
            result.status = DatasetRelationalStatus::IncompatibleType;
            result.diagnostic = "A temporal column contains an incompatible payload.";
            return result;
        }
        values.emplace_back(cell.temporalValue, row.stableId);
    }
    std::stable_sort(values.begin(), values.end());
    for (std::size_t index = 0; index < values.size(); ++index)
    {
        result.orderedRowIds.push_back(values[index].second);
        if (index == 0) continue;
        const auto interval = values[index].first - values[index - 1].first;
        result.intervals.push_back(interval);
        if (interval == 0) result.duplicateRowIds.push_back(values[index].second);
        if (expectedInterval && interval > *expectedInterval)
            result.gapAfterRowIds.push_back(values[index - 1].second);
    }
    result.status = DatasetRelationalStatus::Ready;
    return result;
}
}
