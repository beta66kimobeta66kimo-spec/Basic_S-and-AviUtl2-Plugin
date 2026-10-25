#include "DatasetStatistics.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <set>
#include <sstream>

namespace DataModel
{
namespace
{
struct CompensatedSum
{
    void Add(double value) noexcept
    {
        const double adjusted = value - correction;
        const double next = sum + adjusted;
        correction = (next - sum) - adjusted;
        sum = next;
    }
    double sum = 0.0;
    double correction = 0.0;
};

std::optional<std::size_t> ColumnIndex(const TypedDataset& dataset,
    const std::string& id)
{
    for (std::size_t index = 0; index < dataset.columns.size(); ++index)
        if (dataset.columns[index].id == id) return index;
    return std::nullopt;
}

bool IsMissing(const DatasetCell& cell) noexcept
{
    return cell.status == DatasetCellStatus::Missing ||
        cell.status == DatasetCellStatus::DoesNotExist ||
        cell.status == DatasetCellStatus::Unsupported ||
        cell.status == DatasetCellStatus::Indeterminate;
}

bool IsNonFinite(const DatasetCell& cell) noexcept
{
    return cell.status == DatasetCellStatus::Undefined ||
        cell.status == DatasetCellStatus::PositiveInfinity ||
        cell.status == DatasetCellStatus::NegativeInfinity;
}

double QuantileType7(const std::vector<double>& sorted, double p)
{
    if (sorted.size() == 1) return sorted.front();
    const double h = static_cast<double>(sorted.size() - 1) * p;
    const auto lower = static_cast<std::size_t>(std::floor(h));
    const auto upper = static_cast<std::size_t>(std::ceil(h));
    const double fraction = h - static_cast<double>(lower);
    return sorted[lower] + fraction * (sorted[upper] - sorted[lower]);
}

std::string StableCellKey(const DatasetCell& cell)
{
    if (IsMissing(cell)) return "missing";
    switch (cell.payloadKind)
    {
    case DatasetCellPayloadKind::Numeric:
    {
        std::ostringstream stream;
        stream.precision(17);
        stream << "n:" << cell.value;
        return stream.str();
    }
    case DatasetCellPayloadKind::Category: return "c:" + cell.textValue;
    case DatasetCellPayloadKind::Temporal:
        return "t:" + std::to_string(cell.temporalValue);
    case DatasetCellPayloadKind::Textual: return "s:" + cell.textValue;
    }
    return "invalid";
}

std::string DisplayCell(const DatasetCell& cell, const DatasetColumn& column)
{
    if (IsMissing(cell)) return "(missing)";
    if (cell.payloadKind == DatasetCellPayloadKind::Category)
    {
        for (const auto& category : column.categories)
            if (category.id == cell.textValue) return category.displayName;
        return cell.textValue;
    }
    if (cell.payloadKind == DatasetCellPayloadKind::Textual)
        return cell.textValue;
    if (cell.payloadKind == DatasetCellPayloadKind::Temporal)
        return std::to_string(cell.temporalValue);
    std::ostringstream stream;
    stream.precision(12);
    stream << cell.value;
    return stream.str();
}

bool EqualCell(const DatasetCell& left, const DatasetCell& right,
    DatasetValueType type)
{
    if (IsMissing(left) || IsMissing(right))
        return IsMissing(left) && IsMissing(right);
    if (left.status != DatasetCellStatus::Finite ||
        right.status != DatasetCellStatus::Finite) return false;
    switch (type)
    {
    case DatasetValueType::Numeric: return left.HasFiniteValue() &&
        right.HasFiniteValue() && left.value == right.value;
    case DatasetValueType::Categorical:
    case DatasetValueType::Ordinal: return left.HasCategoryValue() &&
        right.HasCategoryValue() && left.textValue == right.textValue;
    case DatasetValueType::Temporal: return left.HasTemporalValue() &&
        right.HasTemporalValue() && left.temporalValue == right.temporalValue;
    case DatasetValueType::Textual: return left.HasTextValue() &&
        right.HasTextValue() && left.textValue == right.textValue;
    }
    return false;
}

std::optional<int> CompareCell(const DatasetCell& left,
    const DatasetCell& right, DatasetValueType type)
{
    if (left.status != DatasetCellStatus::Finite ||
        right.status != DatasetCellStatus::Finite) return std::nullopt;
    if (type == DatasetValueType::Numeric && left.HasFiniteValue() &&
        right.HasFiniteValue()) return left.value < right.value ? -1 :
            left.value > right.value ? 1 : 0;
    if (type == DatasetValueType::Temporal && left.HasTemporalValue() &&
        right.HasTemporalValue()) return left.temporalValue < right.temporalValue ? -1 :
            left.temporalValue > right.temporalValue ? 1 : 0;
    if ((type == DatasetValueType::Ordinal ||
         type == DatasetValueType::Categorical) &&
        left.HasCategoryValue() && right.HasCategoryValue())
        return left.textValue < right.textValue ? -1 :
            left.textValue > right.textValue ? 1 : 0;
    if (type == DatasetValueType::Textual && left.HasTextValue() &&
        right.HasTextValue()) return left.textValue < right.textValue ? -1 :
            left.textValue > right.textValue ? 1 : 0;
    return std::nullopt;
}
}

DescriptiveStatisticsResult ComputeDescriptiveStatistics(
    const TypedDataset& dataset, const std::string& columnId,
    const std::vector<double>& percentiles, MissingValuePolicy policy,
    const std::vector<std::uint64_t>* selectedRows)
{
    DescriptiveStatisticsResult result;
    result.sourceDatasetId = dataset.sourceId;
    result.sourceColumnId = columnId;
    result.missingPolicy = policy;
    result.requestedPercentiles = percentiles;
    if (!dataset.IsValid())
    { result.diagnostic = "Dataset is invalid."; return result; }
    const auto columnIndex = ColumnIndex(dataset, columnId);
    if (!columnIndex)
    { result.status = StatisticalStatus::MissingColumn;
      result.diagnostic = "The selected column does not exist."; return result; }
    if (dataset.columns[*columnIndex].valueType != DatasetValueType::Numeric)
    { result.status = StatisticalStatus::IncompatibleType;
      result.diagnostic = "Descriptive statistics require a numeric column."; return result; }
    if (std::any_of(percentiles.begin(), percentiles.end(),
        [](double value) { return !std::isfinite(value) || value < 0.0 || value > 1.0; }))
    { result.status = StatisticalStatus::InvalidParameter;
      result.diagnostic = "Percentiles must be finite values from 0 to 1."; return result; }

    const std::set<std::uint64_t> selected = selectedRows
        ? std::set<std::uint64_t>(selectedRows->begin(), selectedRows->end())
        : std::set<std::uint64_t>{};
    std::vector<double> values;
    CompensatedSum sum;
    double mean = 0.0, m2 = 0.0;
    for (const auto& row : dataset.rows)
    {
        if (selectedRows && !selected.contains(row.stableId)) continue;
        ++result.count;
        const auto& cell = row.cells[*columnIndex];
        if (!cell.HasFiniteValue())
        {
            if (IsNonFinite(cell)) ++result.nonFiniteCount;
            else ++result.missingCount;
            if (policy == MissingValuePolicy::Fail)
            { result.status = StatisticalStatus::InvalidParameter;
              result.diagnostic = "The selection contains missing or non-finite values.";
              return result; }
            continue;
        }
        values.push_back(cell.value);
        sum.Add(cell.value);
        const double n = static_cast<double>(values.size());
        const double delta = cell.value - mean;
        mean += delta / n;
        m2 += delta * (cell.value - mean);
    }
    result.validCount = values.size();
    if (values.empty())
    { result.status = StatisticalStatus::EmptySelection;
      result.diagnostic = "No finite observations are available."; return result; }
    std::sort(values.begin(), values.end());
    result.sum = sum.sum;
    result.mean = mean;
    result.minimum = values.front();
    result.maximum = values.back();
    result.range = result.maximum - result.minimum;
    result.median = QuantileType7(values, 0.5);
    result.firstQuartile = QuantileType7(values, 0.25);
    result.thirdQuartile = QuantileType7(values, 0.75);
    result.interquartileRange = *result.thirdQuartile - *result.firstQuartile;
    result.populationVariance = m2 / static_cast<double>(values.size());
    result.populationStandardDeviation = std::sqrt(*result.populationVariance);
    if (values.size() >= 2)
    {
        result.sampleVariance = m2 / static_cast<double>(values.size() - 1);
        result.sampleStandardDeviation = std::sqrt(*result.sampleVariance);
    }
    if (m2 > 0.0 && values.size() >= 3)
    {
        double m3 = 0.0, m4 = 0.0;
        for (const double value : values)
        {const double deviation=value-mean;const double square=deviation*deviation;
         m3+=square*deviation;m4+=square*square;}
        const double n=static_cast<double>(values.size());
        const double populationM2=m2/n;
        const double g1=(m3/n)/std::pow(populationM2,1.5);
        result.sampleSkewness=std::sqrt(n*(n-1.0))/(n-2.0)*g1;
        if(values.size()>=4)
        {
            const double g2=(m4/n)/(populationM2*populationM2)-3.0;
            result.sampleExcessKurtosis=((n-1.0)/((n-2.0)*(n-3.0)))*
                ((n+1.0)*g2+6.0);
        }
    }
    for (double percentile : percentiles)
        result.quantiles.push_back(QuantileType7(values, percentile));
    result.status = StatisticalStatus::Ready;
    return result;
}

DatasetRowSelection FilterDatasetRows(const TypedDataset& dataset,
    const DatasetFilterSpecification& filter)
{
    DatasetRowSelection result;
    result.sourceDatasetId = dataset.sourceId;
    result.specification = filter;
    if (!dataset.IsValid())
    { result.diagnostic = "Dataset is invalid."; return result; }
    const auto index = ColumnIndex(dataset, filter.columnId);
    if (!index)
    { result.status = StatisticalStatus::MissingColumn;
      result.diagnostic = "The filter column does not exist."; return result; }
    const auto type = dataset.columns[*index].valueType;
    if (filter.comparison != DatasetFilterComparison::IsMissing &&
        filter.comparison != DatasetFilterComparison::IsNotMissing)
    {
        const bool compatible =
            (type == DatasetValueType::Numeric && filter.operand.HasFiniteValue()) ||
            ((type == DatasetValueType::Categorical ||
              type == DatasetValueType::Ordinal) &&
                filter.operand.HasCategoryValue()) ||
            (type == DatasetValueType::Temporal &&
                filter.operand.HasTemporalValue()) ||
            (type == DatasetValueType::Textual &&
                filter.operand.HasTextValue());
        if (!compatible)
        {
            result.status = StatisticalStatus::IncompatibleType;
            result.diagnostic = "The filter operand is incompatible with its column.";
            return result;
        }
    }
    for (const auto& row : dataset.rows)
    {
        const auto& cell = row.cells[*index];
        bool include = false;
        if (filter.comparison == DatasetFilterComparison::IsMissing)
            include = IsMissing(cell) || IsNonFinite(cell);
        else if (filter.comparison == DatasetFilterComparison::IsNotMissing)
            include = cell.status == DatasetCellStatus::Finite;
        else if (filter.comparison == DatasetFilterComparison::Equal ||
                 filter.comparison == DatasetFilterComparison::NotEqual)
        {
            if (!IsMissing(cell) && !IsNonFinite(cell))
                include = EqualCell(cell, filter.operand, type);
            if (filter.comparison == DatasetFilterComparison::NotEqual &&
                !IsMissing(cell) && !IsNonFinite(cell))
                include = !include;
        }
        else if (const auto order = CompareCell(cell, filter.operand, type))
        {
            switch (filter.comparison)
            {
            case DatasetFilterComparison::Less: include = *order < 0; break;
            case DatasetFilterComparison::LessOrEqual: include = *order <= 0; break;
            case DatasetFilterComparison::Greater: include = *order > 0; break;
            case DatasetFilterComparison::GreaterOrEqual: include = *order >= 0; break;
            default: break;
            }
        }
        if (include) result.sourceRowIds.push_back(row.stableId);
    }
    result.status = StatisticalStatus::Ready;
    return result;
}

DatasetAggregationResult AggregateDatasetGroups(const TypedDataset& dataset,
    const DatasetGroupingSpecification& spec)
{
    DatasetAggregationResult result;
    result.sourceDatasetId = dataset.sourceId;
    result.specification = spec;
    if (!dataset.IsValid())
    { result.diagnostic = "Dataset is invalid."; return result; }
    const auto dimension = ColumnIndex(dataset, spec.dimensionColumnId);
    const auto value = ColumnIndex(dataset, spec.valueColumnId);
    if (!dimension || !value)
    { result.status = StatisticalStatus::MissingColumn;
      result.diagnostic = "A grouping column does not exist."; return result; }
    if (dataset.columns[*value].valueType != DatasetValueType::Numeric)
    { result.status = StatisticalStatus::IncompatibleType;
      result.diagnostic = "Aggregation requires a numeric value column."; return result; }
    std::map<std::string, std::size_t> lookup;
    for (const auto& row : dataset.rows)
    {
        const auto& key = row.cells[*dimension];
        if ((IsMissing(key) || IsNonFinite(key)) && !spec.includeMissingGroup)
            continue;
        const bool missingKey = IsMissing(key) || IsNonFinite(key);
        const auto stableKey = missingKey ? std::string{"missing"} :
            StableCellKey(key);
        auto [found, inserted] = lookup.emplace(stableKey, result.groups.size());
        if (inserted)
            result.groups.push_back({stableKey, key,
                DisplayCell(key, dataset.columns[*dimension]), {}, {}, 0, 0});
        auto& group = result.groups[found->second];
        group.sourceRowIds.push_back(row.stableId);
        const auto& observation = row.cells[*value];
        if (observation.HasFiniteValue()) ++group.validCount;
        else ++group.missingCount;
    }
    if (dataset.columns[*dimension].valueType == DatasetValueType::Ordinal)
    {
        std::map<std::string, std::size_t> order;
        for (std::size_t index = 0;
            index < dataset.columns[*dimension].categories.size(); ++index)
            order.emplace("c:" + dataset.columns[*dimension].categories[index].id,
                index);
        std::stable_sort(result.groups.begin(), result.groups.end(),
            [&](const auto& left, const auto& right)
            {
                const auto leftOrder = order.contains(left.stableIdentity)
                    ? order[left.stableIdentity] : order.size();
                const auto rightOrder = order.contains(right.stableIdentity)
                    ? order[right.stableIdentity] : order.size();
                return leftOrder < rightOrder;
            });
    }
    for (auto& group : result.groups)
    {
        if (spec.aggregation == DatasetAggregationKind::Count)
        { group.value = DatasetCell::Finite(static_cast<double>(group.validCount)); continue; }
        const auto statistics = ComputeDescriptiveStatistics(dataset,
            spec.valueColumnId, {}, MissingValuePolicy::Exclude,
            &group.sourceRowIds);
        if (!statistics.IsReady()) { group.value = DatasetCell::Missing(); continue; }
        std::optional<double> computed;
        switch (spec.aggregation)
        {
        case DatasetAggregationKind::Sum: computed = statistics.sum; break;
        case DatasetAggregationKind::Mean: computed = statistics.mean; break;
        case DatasetAggregationKind::Minimum: computed = statistics.minimum; break;
        case DatasetAggregationKind::Maximum: computed = statistics.maximum; break;
        case DatasetAggregationKind::SampleStandardDeviation:
            computed = statistics.sampleStandardDeviation; break;
        case DatasetAggregationKind::Count: break;
        }
        group.value = computed && std::isfinite(*computed)
            ? DatasetCell::Finite(*computed) : DatasetCell::Missing();
    }
    result.status = StatisticalStatus::Ready;
    return result;
}

bool ValidateDatasetOperation(const TypedDataset& source,
    const DatasetOperationSpecification& spec, std::string& diagnostic)
{
    if (!source.IsValid()) { diagnostic = "Dataset is invalid."; return false; }
    if (spec.operationId.empty() || spec.outputColumnId.empty() ||
        spec.outputDisplayName.empty())
    { diagnostic = "Operation and output identities are required."; return false; }
    if (ColumnIndex(source, spec.outputColumnId))
    { diagnostic = "The output column identity already exists."; return false; }
    const bool binary = spec.kind >= DerivedColumnOperationKind::AddColumns &&
        spec.kind <= DerivedColumnOperationKind::DivideColumns;
    const std::size_t expected = binary ? 2u : 1u;
    if (spec.inputColumnIds.size() != expected)
    { diagnostic = "The operation has the wrong number of input columns."; return false; }
    for (const auto& id : spec.inputColumnIds)
    {
        const auto index = ColumnIndex(source, id);
        if (!index) { diagnostic = "An input column does not exist."; return false; }
        if (source.columns[*index].valueType != DatasetValueType::Numeric)
        { diagnostic = "Derived arithmetic requires numeric input columns."; return false; }
        if (id == spec.outputColumnId)
        { diagnostic = "A derived column cannot depend on itself."; return false; }
    }
    if (!std::isfinite(spec.constant))
    { diagnostic = "The operation constant must be finite."; return false; }
    return true;
}

DerivedDatasetResult DeriveDatasetColumn(const TypedDataset& source,
    const DatasetOperationSpecification& spec)
{
    DerivedDatasetResult result;
    if (!ValidateDatasetOperation(source, spec, result.diagnostic))
    { result.status = StatisticalStatus::DependencyInvalid; return result; }
    const auto left = *ColumnIndex(source, spec.inputColumnIds[0]);
    const bool binary = spec.inputColumnIds.size() == 2;
    const auto right = binary ? ColumnIndex(source, spec.inputColumnIds[1]) : std::nullopt;
    double mean = 0.0;
    if (spec.kind == DerivedColumnOperationKind::MeanCenter)
    {
        const auto statistics = ComputeDescriptiveStatistics(source,
            spec.inputColumnIds.front(), {}, spec.missingPolicy);
        if (!statistics.IsReady())
        { result.status = statistics.status; result.diagnostic = statistics.diagnostic; return result; }
        mean = statistics.mean;
    }
    result.dataset = source;
    result.dataset.schemaVersion = kTypedDatasetSchemaVersion;
    result.dataset.origin = DatasetOrigin::Derived;
    result.dataset.columns.push_back({spec.outputColumnId,
        spec.outputDisplayName, DatasetColumnRole::Value,
        DatasetValueType::Numeric, spec.outputUnit});
    for (auto& row : result.dataset.rows)
    {
        const auto& a = row.cells[left];
        const auto& b = binary ? row.cells[*right] : a;
        DatasetCell output = DatasetCell::Missing();
        if (a.HasFiniteValue() && (!binary || b.HasFiniteValue()))
        {
            std::optional<double> value;
            switch (spec.kind)
            {
            case DerivedColumnOperationKind::AddConstant: value = a.value + spec.constant; break;
            case DerivedColumnOperationKind::SubtractConstant: value = a.value - spec.constant; break;
            case DerivedColumnOperationKind::MultiplyConstant: value = a.value * spec.constant; break;
            case DerivedColumnOperationKind::DivideConstant:
                if (spec.constant != 0.0) value = a.value / spec.constant; break;
            case DerivedColumnOperationKind::AddColumns: value = a.value + b.value; break;
            case DerivedColumnOperationKind::SubtractColumns: value = a.value - b.value; break;
            case DerivedColumnOperationKind::MultiplyColumns: value = a.value * b.value; break;
            case DerivedColumnOperationKind::DivideColumns:
                if (b.value != 0.0) value = a.value / b.value; break;
            case DerivedColumnOperationKind::MeanCenter: value = a.value - mean; break;
            }
            if (value && std::isfinite(*value)) output = DatasetCell::Finite(*value);
            else output.status = DatasetCellStatus::Undefined;
        }
        else if (spec.missingPolicy == MissingValuePolicy::Fail)
        {
            result.status = StatisticalStatus::InvalidParameter;
            result.diagnostic = "A required input observation is missing or non-finite.";
            result.dataset = {};
            return result;
        }
        row.cells.push_back(std::move(output));
        result.sourceRowIds.push_back(row.stableId);
    }
    result.dataset.lineage.push_back({source.sourceId.empty()
        ? "dataset" : source.sourceId, spec.operationId});
    // Unknown original cardinality must remain unknown. The current row count
    // is not evidence of how many observations existed before upstream
    // filtering/derivation.
    result.dataset.originalObservationCount = source.originalObservationCount;
    if (!result.dataset.IsValid())
    { result.status = StatisticalStatus::DependencyInvalid;
      result.diagnostic = "The derived Dataset failed validation.";
      result.dataset = {}; return result; }
    result.status = StatisticalStatus::Ready;
    return result;
}
}
