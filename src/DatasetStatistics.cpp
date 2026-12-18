#include "DatasetRowPredicate.h"
#include "StatisticalQuantile.h"
#include "DatasetInspection.h"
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

std::string StableCellKey(const DatasetCell& cell)
{
    if(cell.status==DatasetCellStatus::Invalid) return "invalid:"+cell.textValue;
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
    case DatasetCellPayloadKind::Int64: return "i:" + std::to_string(cell.temporalValue);
    case DatasetCellPayloadKind::Boolean: return cell.temporalValue ? "b:true" : "b:false";
    }
    return "invalid";
}

std::string DisplayCell(const DatasetCell& cell, const DatasetColumn& column)
{
    if(cell.status==DatasetCellStatus::Invalid) return "(invalid)";
    if(const auto value=cell.IntegerValue()) return std::to_string(*value);
    if(const auto value=cell.BooleanValue()) return *value?"true":"false";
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


}

DescriptiveStatisticsResult ComputeDescriptiveStatistics(
    const TypedDataset& dataset, const std::string& columnId,
    const std::vector<double>& percentiles, MissingValuePolicy policy,
    const std::vector<std::uint64_t>* selectedRows,
    const StatisticsExecutionControl* execution)
{
    DescriptiveStatisticsResult result;
    result.sourceDatasetId = dataset.sourceId;
    result.sourceColumnId = columnId;
    result.missingPolicy = policy;
    result.requestedPercentiles = percentiles;
    const auto cancelled=[&]
    {
        if(execution && execution->cancelled && execution->cancelled())
        {result.status=StatisticalStatus::Cancelled;result.diagnostic="Analysis cancelled.";return true;}
        return false;
    };
    if(cancelled())return result;
    if (!dataset.IsValid())
    { result.diagnostic = "Dataset is invalid."; return result; }
    if(cancelled())return result;
    const auto columnIndex = ColumnIndex(dataset, columnId);
    if (!columnIndex)
    { result.status = StatisticalStatus::MissingColumn;
      result.diagnostic = "The selected column does not exist."; return result; }
    const bool integerColumn=dataset.columns[*columnIndex].valueType==DatasetValueType::Int64;
    if (dataset.columns[*columnIndex].valueType != DatasetValueType::Numeric && !integerColumn)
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
    std::size_t processed=0;
    for (const auto& row : dataset.rows)
    {
        if((processed++%256)==0)
        {
            if(execution && execution->progress)execution->progress(processed-1,dataset.rows.size());
            if(cancelled())return result;
        }
        if (selectedRows && !selected.contains(row.stableId)) continue;
        ++result.count;
        const auto& cell = row.cells[*columnIndex];
        const auto integer=integerColumn && cell.status==DatasetCellStatus::Finite?cell.IntegerValue():std::nullopt;
        if(integer && (*integer>9007199254740992LL || *integer<-9007199254740992LL))
        {
            result.status=StatisticalStatus::IncompatibleType;
            result.diagnostic="Int64 observations exceed exact Float64 analytical range; source integers are unchanged.";
            return result;
        }
        if (!cell.HasFiniteValue() && !integer)
        {
            if(cell.status==DatasetCellStatus::Invalid)++result.invalidCount;
            else if (IsNonFinite(cell)) ++result.nonFiniteCount;
            else ++result.missingCount;
            if (policy == MissingValuePolicy::Fail)
            { result.status = StatisticalStatus::InvalidParameter;
              result.diagnostic = "The selection contains missing or non-finite values.";
              return result; }
            continue;
        }
        const double observation=integer?static_cast<double>(*integer):cell.value;
        values.push_back(observation);
        sum.Add(observation);
        const double n = static_cast<double>(values.size());
        const double delta = observation - mean;
        mean += delta / n;
        m2 += delta * (observation - mean);
    }
    result.validCount = values.size();
    if(cancelled())return result;
    if (values.empty())
    { result.status = StatisticalStatus::EmptySelection;
      result.diagnostic = "No finite observations are available."; return result; }
    std::sort(values.begin(), values.end());
    if(cancelled())return result;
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
        std::size_t moments=0;
        for (const double value : values)
        {if((moments++%256)==0 && cancelled())return result;
         const double deviation=value-mean;const double square=deviation*deviation;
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
    const auto finiteOptional=[](const std::optional<double>& value)
        {return !value || std::isfinite(*value);};
    if(!std::isfinite(result.sum) || !std::isfinite(result.mean) ||
       !std::isfinite(result.range) || !std::isfinite(result.median) ||
       !finiteOptional(result.populationVariance) || !finiteOptional(result.sampleVariance) ||
       !finiteOptional(result.populationStandardDeviation) || !finiteOptional(result.sampleStandardDeviation) ||
       !finiteOptional(result.firstQuartile) || !finiteOptional(result.thirdQuartile) ||
       !finiteOptional(result.interquartileRange) || !finiteOptional(result.sampleSkewness) ||
       !finiteOptional(result.sampleExcessKurtosis) ||
       std::any_of(result.quantiles.begin(),result.quantiles.end(),[](double value){return !std::isfinite(value);}))
    {
        result.status=StatisticalStatus::InvalidParameter;
        result.diagnostic="Statistics exceed the supported Float64 numerical range; no result was published.";
        return result;
    }
    if(cancelled())return result;
    if(execution && execution->progress)execution->progress(dataset.rows.size(),dataset.rows.size());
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
    detail::RowPredicate predicate(dataset,*index,filter);
    if(!predicate.Valid()){
        result.status=StatisticalStatus::IncompatibleType;
        result.diagnostic="Invalid operand or comparison for column. Nominal categories support equality only.";
        return result;
    }
    for(const auto& row:dataset.rows)
        if(predicate.Matches(row.cells[*index]))result.sourceRowIds.push_back(row.stableId);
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
    if (!IsAnalyticalNumeric(dataset.columns[*value].valueType))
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
        if(spec.aggregation!=DatasetAggregationKind::Count && observation.IntegerValue() && !ExactNumericProjection(observation))
        {result.status=StatisticalStatus::IncompatibleType;result.diagnostic="Int64 exceeds exact Float64 analytical range.";return result;}
        if (observation.HasFiniteValue() || observation.IntegerValue().has_value()) ++group.validCount;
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
        if (!IsAnalyticalNumeric(source.columns[*index].valueType))
        { diagnostic = "Derived arithmetic requires numeric input columns."; return false; }
        if(source.columns[*index].valueType==DatasetValueType::Int64)
            for(const auto& row:source.rows)if(row.cells[*index].IntegerValue() && !ExactNumericProjection(row.cells[*index]))
            {diagnostic="Int64 exceeds exact Float64 analytical range.";return false;}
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
        const auto av=ExactNumericProjection(a),bv=ExactNumericProjection(b);
        if (av && (!binary || bv))
        {
            std::optional<double> value;
            switch (spec.kind)
            {
            case DerivedColumnOperationKind::AddConstant: value = *av + spec.constant; break;
            case DerivedColumnOperationKind::SubtractConstant: value = *av - spec.constant; break;
            case DerivedColumnOperationKind::MultiplyConstant: value = *av * spec.constant; break;
            case DerivedColumnOperationKind::DivideConstant:
                if (spec.constant != 0.0) value = *av / spec.constant; break;
            case DerivedColumnOperationKind::AddColumns: value = *av + *bv; break;
            case DerivedColumnOperationKind::SubtractColumns: value = *av - *bv; break;
            case DerivedColumnOperationKind::MultiplyColumns: value = *av * *bv; break;
            case DerivedColumnOperationKind::DivideColumns:
                if (*bv != 0.0) value = *av / *bv; break;
            case DerivedColumnOperationKind::MeanCenter: value = *av - mean; break;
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
