#include "ResolvedChartPresentation.h"
#include "DatasetInspection.h"
#include "ValidatedChartInput.h"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <iomanip>
#include <sstream>
#include <unordered_map>

namespace DataModel
{
namespace
{
std::optional<std::size_t> FindColumn(const TypedDataset& dataset,
    const std::string& id) noexcept
{
    for (std::size_t index = 0; index < dataset.columns.size(); ++index)
        if (dataset.columns[index].id == id) return index;
    return std::nullopt;
}

std::string Scope(const TypedDataset& dataset, std::string_view column,
    std::string_view value)
{
    return dataset.sourceId + "\x1f" + std::string(column) + "\x1f" +
        std::string(value);
}

ResolvedChartValue MakeValue(const DatasetCell& cell, std::uint64_t rowId)
{
    ResolvedChartValue result;
    result.sourceRowId = rowId;
    result.sourceRowIds.push_back(rowId);
    if (const auto value=ExactNumericProjection(cell))
    {
        result.status = ResolvedChartValueStatus::Finite;
        result.value = *value;
    }
    else if (cell.status == DatasetCellStatus::Missing ||
        cell.status == DatasetCellStatus::DoesNotExist)
        result.status = ResolvedChartValueStatus::MissingValue;
    else result.status = ResolvedChartValueStatus::NonFiniteValue;
    return result;
}

std::string RowCategoryId(std::uint64_t rowId)
{ return "row." + std::to_string(rowId); }

std::string NumericId(double value)
{
    char buffer[64];
    auto converted=std::to_chars(buffer,buffer+sizeof(buffer),value,std::chars_format::general,17);
    if(converted.ec==std::errc{})return {buffer,converted.ptr};
    std::ostringstream stream;
    stream << std::setprecision(17) << value;
    return stream.str();
}

struct Partition
{
    std::string id;
    std::string label;
};

std::optional<Partition> ReadPartition(const DatasetColumn& column,
    const DatasetCell& cell)
{
    if(column.valueType==DatasetValueType::Int64){if(auto value=cell.IntegerValue()){auto id=std::to_string(*value);return Partition{id,id};}return std::nullopt;}
    if (column.valueType == DatasetValueType::Numeric)
    {
        if (!cell.HasFiniteValue()) return std::nullopt;
        const auto id = NumericId(cell.value);
        return Partition{id, id};
    }
    if (!cell.HasCategoryValue()) return std::nullopt;
    for (const auto& category : column.categories)
        if (category.id == cell.textValue)
            return Partition{category.id, category.displayName};
    return std::nullopt;
}
}

ResolvedChartPresentation ResolveChartPresentation(
    const TypedDataset& dataset, const DatasetChartMapping& requested,
    std::optional<std::string> sourceResourceId)
{
    return Detail::ValidatedChartInput(dataset).Project(requested,std::move(sourceResourceId));
}

ResolvedChartPresentation Detail::ValidatedChartInput::Project(
    const DatasetChartMapping& requested, std::optional<std::string> sourceResourceId) const
{
    ResolvedChartPresentation result;
    if (!valid)
    { result.diagnostic = "Dataset is invalid."; return result; }
    DatasetChartMapping mapping = requested;
    if (mapping.mode == DatasetChartMappingMode::Auto)
    {
        const auto automatic = ResolveAutomaticChartMapping(dataset);
        if (!automatic)
        {
            result.status = ResolvedChartPresentationStatus::InvalidMapping;
            result.diagnostic = "Dataset has no deterministic mapping.";
            return result;
        }
        const auto legendMode = mapping.legendMode;
        auto labelOverrides = std::move(mapping.seriesLabelOverrides);
        const auto parallelMode = mapping.parallelPresentationMode;
        auto activeSeries = std::move(mapping.activeSeriesIdentity);
        const auto tabType = mapping.tabType;
        auto dataViewDimension = std::move(mapping.dataViewDimensionColumnId);
        auto activeDataView = std::move(mapping.activeDataViewIdentity);
        const auto dataViewOrdering = mapping.dataViewOrdering;
        const auto missingKeyPolicy = mapping.dataViewMissingKeyPolicy;
        const auto transitionEffect = mapping.dataViewTransitionEffect;
        const auto transitionDuration =
            mapping.dataViewTransitionDurationMilliseconds;
        const auto transitionEasing = mapping.dataViewTransitionEasing;
        const auto barLayout = mapping.barLayoutMode;
        const auto histogramMode = mapping.histogramMode;
        const auto histogramBinCount = mapping.histogramBinCount;
        auto histogramEdges = std::move(mapping.histogramEdges);
        mapping = *automatic;
        mapping.legendMode = legendMode;
        mapping.seriesLabelOverrides = std::move(labelOverrides);
        mapping.parallelPresentationMode = parallelMode;
        mapping.activeSeriesIdentity = std::move(activeSeries);
        mapping.tabType = tabType;
        mapping.dataViewDimensionColumnId = std::move(dataViewDimension);
        mapping.activeDataViewIdentity = std::move(activeDataView);
        mapping.dataViewOrdering = dataViewOrdering;
        mapping.dataViewMissingKeyPolicy = missingKeyPolicy;
        mapping.dataViewTransitionEffect = transitionEffect;
        mapping.dataViewTransitionDurationMilliseconds = transitionDuration;
        mapping.dataViewTransitionEasing = transitionEasing;
        mapping.barLayoutMode = barLayout;
        mapping.histogramMode = histogramMode;
        mapping.histogramBinCount = histogramBinCount;
        mapping.histogramEdges = std::move(histogramEdges);
    }
    const auto validation = Validate(mapping);
    if (!validation.IsValid())
    {
        result.status = ResolvedChartPresentationStatus::InvalidMapping;
        result.diagnostic = validation.diagnostic;
        return result;
    }
    if (!mapping.timeColumnId.empty())
    {
        result.status =
            ResolvedChartPresentationStatus::UnsupportedTemporalMapping;
        result.diagnostic =
            "Data-Time mapping requires an explicit temporal-axis projection; animation time cannot substitute for Dataset time.";
        return result;
    }
    std::vector<std::string> values;
    if (!mapping.yColumnId.empty()) values.push_back(mapping.yColumnId);
    values.insert(values.end(), mapping.additionalValueColumnIds.begin(),
        mapping.additionalValueColumnIds.end());
    if (values.empty())
    {
        result.status = ResolvedChartPresentationStatus::NoValueColumns;
        result.diagnostic = "Chart presentation requires a numeric value column.";
        return result;
    }
    std::unordered_map<std::string, std::string> labelOverrides;
    constexpr std::size_t maximumProjectedValues=250000;
    if(dataset.rows.size()>maximumProjectedValues/values.size())
    {
        result.status=ResolvedChartPresentationStatus::InvalidMapping;
        result.diagnostic="Chart projection exceeds the 250000-value budget. Filter or aggregate the Dataset, or select fewer series.";
        return result;
    }
    for (const auto& item : mapping.seriesLabelOverrides)
    {
        if (item.valueColumnId.empty() || item.displayName.empty() ||
            !labelOverrides.emplace(item.valueColumnId,
                item.displayName).second)
        {
            result.status = ResolvedChartPresentationStatus::InvalidMapping;
            result.diagnostic = "Custom legend labels must have unique non-empty value-column identities.";
            return result;
        }
    }
    if (mapping.legendMode == DatasetSemanticPresentationMode::Custom)
    {
        for (const auto& value : values)
            if (!labelOverrides.contains(value))
            {
                result.status = ResolvedChartPresentationStatus::InvalidMapping;
                result.diagnostic = "Custom legend mode requires one label for every selected value column.";
                return result;
            }
        for (const auto& [column, label] : labelOverrides)
            if (std::find(values.begin(), values.end(), column) == values.end())
            {
                result.status = ResolvedChartPresentationStatus::InvalidMapping;
                result.diagnostic = "A custom legend label refers to an unselected value column.";
                return result;
            }
    }
    else if (!labelOverrides.empty())
    {
        result.status = ResolvedChartPresentationStatus::InvalidMapping;
        result.diagnostic = "Legend label overrides require Custom legend mode.";
        return result;
    }

    // Histogram is an observation distribution of the primary Y/value
    // column.  X/category/group selections describe ordinary chart layout
    // and must not merge or reject observations before binning.  Additional
    // values remain preserved in the mapping, but are intentionally not
    // folded into the selected primary distribution.
    if (mapping.histogramMode != DatasetHistogramMode::None)
    {
        const auto valueColumn = FindColumn(dataset, mapping.yColumnId);
        if (!valueColumn)
        {
            result.status = ResolvedChartPresentationStatus::NoValueColumns;
            result.diagnostic =
                "Histogram requires a primary numeric Y/value column.";
            return result;
        }
        const auto& column = dataset.columns[*valueColumn];
        ChartSeriesPresentation series;
        series.stableSeriesIdentity = Scope(dataset, "series", column.id);
        series.sourceResourceId = sourceResourceId;
        series.sourceColumnId = column.id;
        const auto override = labelOverrides.find(column.id);
        series.displayName = override == labelOverrides.end()
            ? column.displayName : override->second;
        series.unit = column.unit;
        series.alignedValues.reserve(dataset.rows.size());
        result.categories.reserve(dataset.rows.size());
        for (const auto& row : dataset.rows)
        {
            const auto rowIdentity = RowCategoryId(row.stableId);
            result.categories.push_back({Scope(dataset, "row", rowIdentity),
                rowIdentity, std::to_string(row.stableId), std::nullopt,
                std::nullopt});
            series.alignedValues.push_back(MakeValue(
                row.cells[*valueColumn], row.stableId));
        }
        result.resolvedMapping = mapping;
        result.series.push_back(std::move(series));
        result.yAxisDisplayName = column.displayName;
        result.yAxisUnit = column.unit;
        result.status = ResolvedChartPresentationStatus::Ready;
        return ResolveHistogramPresentation(result);
    }

    std::optional<std::size_t> category;
    if (!mapping.categoryColumnId.empty())
        category = FindColumn(dataset, mapping.categoryColumnId);
    std::optional<std::size_t> numericX;
    if (!mapping.xColumnId.empty()) numericX = FindColumn(dataset, mapping.xColumnId);
    const std::string partitionId = !mapping.seriesColumnId.empty()
        ? mapping.seriesColumnId : mapping.groupColumnId;
    const auto partitionColumn = partitionId.empty()
        ? std::optional<std::size_t>{} : FindColumn(dataset, partitionId);
    std::vector<Partition> partitions;
    std::unordered_map<std::string, std::size_t> partitionIndex;
    if (partitionColumn)
    {
        const auto& column = dataset.columns[*partitionColumn];
        if (column.valueType == DatasetValueType::Categorical ||
            column.valueType == DatasetValueType::Ordinal)
            for (const auto& item : column.categories)
            {
                partitionIndex.emplace(item.id, partitions.size());
                partitions.push_back({item.id, item.displayName});
            }
        else
            for (const auto& row : dataset.rows)
            {
                const auto key = ReadPartition(column, row.cells[*partitionColumn]);
                if (key && partitionIndex.emplace(key->id, partitions.size()).second)
                    partitions.push_back(*key);
            }
    }
    else partitions.push_back({"series.default", {}});

    if (partitionColumn)
        for (const auto& row : dataset.rows)
            if (!ReadPartition(dataset.columns[*partitionColumn],
                    row.cells[*partitionColumn]))
                result.missingPartitionRowIds.push_back(row.stableId);

    std::unordered_map<std::string, std::size_t> categoryIndex;
    std::vector<std::size_t> rowCategoryIndex;
    if (category)
    {
        const auto& column = dataset.columns[*category];
        for (std::size_t index = 0; index < column.categories.size(); ++index)
        {
            const auto& item = column.categories[index];
            categoryIndex.emplace(item.id, result.categories.size());
            result.categories.push_back({Scope(dataset, column.id, item.id),
                item.id, item.displayName,
                column.valueType == DatasetValueType::Ordinal
                    ? std::optional<std::size_t>{index} : std::nullopt,
                std::nullopt});
        }
    }
    else if (numericX)
    {
        const auto& column = dataset.columns[*numericX];
        rowCategoryIndex.reserve(dataset.rows.size());
        result.categories.reserve(dataset.rows.size());
        for (const auto& row : dataset.rows)
        {
            const auto& cell = row.cells[*numericX];
            rowCategoryIndex.push_back(result.categories.size());
            const auto projected=ExactNumericProjection(cell);if (!projected) continue;
            const auto id = NumericId(*projected);
            const auto rowKey = id + "\x1e" + std::to_string(row.stableId);
            result.categories.push_back({Scope(dataset, column.id, rowKey),
                id, id, std::nullopt, *projected});
        }
    }
    else
        for (const auto& row : dataset.rows)
        {
            const auto id = RowCategoryId(row.stableId);
            result.categories.push_back({Scope(dataset, "row", id), id,
                std::to_string(row.stableId), std::nullopt, std::nullopt});
        }

    result.resolvedMapping = mapping;
    if (numericX)
    {
        result.xAxisDisplayName = dataset.columns[*numericX].displayName;
        result.xAxisUnit = dataset.columns[*numericX].unit;
    }
    else if (category)
        result.xAxisDisplayName = dataset.columns[*category].displayName;
    if(!result.categories.empty() && partitions.size()>maximumProjectedValues/values.size()/result.categories.size())
    {result.status=ResolvedChartPresentationStatus::InvalidMapping;
     result.diagnostic="Grouped chart projection exceeds the 250000-value budget. Aggregate or reduce groups/series.";return result;}
    for (const auto& valueId : values)
    {
        const auto valueColumn = FindColumn(dataset, valueId);
        if (!valueColumn)
        {
            result.status = ResolvedChartPresentationStatus::InvalidMapping;
            result.diagnostic = "Mapped value column no longer exists.";
            result.series.clear(); return result;
        }
        const auto& column = dataset.columns[*valueColumn];
        for (const auto& partition : partitions)
        {
            ChartSeriesPresentation series;
            const auto seriesKey = column.id + "\x1e" + partition.id;
            series.stableSeriesIdentity = Scope(dataset, "series", seriesKey);
            series.sourceResourceId = sourceResourceId;
            series.sourceColumnId = column.id;
            const auto override = labelOverrides.find(column.id);
            const std::string& baseName = override == labelOverrides.end()
                ? column.displayName : override->second;
            series.displayName = partitionColumn
                ? baseName + " - " + partition.label : baseName;
            series.unit = column.unit;
            if (partitionColumn)
            {
                series.partitionColumnId = partitionId;
                series.partitionValueId = partition.id;
                series.partitionDisplayName = partition.label;
            }
            series.alignedValues.resize(result.categories.size());
            std::size_t ordinal=0;
            for (const auto& row : dataset.rows)
            {
                const auto sourceIndex=ordinal++;
                if (partitionColumn)
                {
                    const auto rowPartition = ReadPartition(
                        dataset.columns[*partitionColumn], row.cells[*partitionColumn]);
                    if (!rowPartition)
                        continue;
                    if (rowPartition->id != partition.id) continue;
                }
                std::optional<std::size_t> aligned;
                if (category)
                {
                    const auto& cell = row.cells[*category];
                    if (!cell.HasCategoryValue())
                    { series.missingCategoryRowIds.push_back(row.stableId); continue; }
                    const auto found = categoryIndex.find(cell.textValue);
                    if (found != categoryIndex.end()) aligned = found->second;
                }
                else if (numericX)
                {
                    const auto& cell = row.cells[*numericX];
                    if (ExactNumericProjection(cell))
                    {
                        aligned = rowCategoryIndex[sourceIndex];
                    }
                }
                else
                {
                    aligned = sourceIndex; // one category per source row, in encounter order
                }
                if (!aligned)
                { series.missingCategoryRowIds.push_back(row.stableId); continue; }
                if (series.alignedValues[*aligned].sourceRowId)
                {
                    result.status = ResolvedChartPresentationStatus::DuplicateCategoryObservation;
                    result.diagnostic = "Repeated category observations within a series require explicit aggregation.";
                    result.series.clear(); return result;
                }
                series.alignedValues[*aligned] = MakeValue(
                    row.cells[*valueColumn], row.stableId);
            }
            result.series.push_back(std::move(series));
        }
    }
    if (!result.series.empty())
    {
        result.yAxisDisplayName = result.series.size() == 1
            ? result.series.front().displayName : "Value";
        result.yAxisUnit = result.series.front().unit;
        for (const auto& series : result.series)
            if (series.unit != result.yAxisUnit)
            { result.yUnitsCompatible = false; result.yAxisUnit.reset(); break; }
    }
    result.status = ResolvedChartPresentationStatus::Ready;
    if(result.resolvedMapping.histogramMode==DatasetHistogramMode::None)return result;
    return ResolveHistogramPresentation(result);
}

ResolvedChartPresentation ResolveParallelChartPresentation(
    const ResolvedChartPresentation& source,
    const DatasetParallelPresentationSelection& selection)
{
    if (!source.IsReady() ||
        selection.mode != DatasetParallelPresentationMode::Tabbed)
        return source;

    ResolvedChartPresentation result = source;
    if (result.series.empty())
    {
        result.status = ResolvedChartPresentationStatus::NoValueColumns;
        result.diagnostic = "Tabbed presentation has no available series.";
        return result;
    }
    const std::string& requested = selection.activeSeriesIdentity.empty()
        ? result.series.front().stableSeriesIdentity
        : selection.activeSeriesIdentity;
    const auto selected = std::find_if(result.series.begin(),
        result.series.end(), [&](const ChartSeriesPresentation& series)
        { return series.stableSeriesIdentity == requested; });
    if (selected == result.series.end())
    {
        result.status = ResolvedChartPresentationStatus::InvalidMapping;
        result.diagnostic =
            "The selected Dataset presentation view is no longer available.";
        result.series.clear();
        return result;
    }
    ChartSeriesPresentation active = *selected;
    result.series.assign(1, std::move(active));
    result.yAxisDisplayName = result.series.front().displayName;
    result.yAxisUnit = result.series.front().unit;
    result.yUnitsCompatible = true;
    return result;
}

ResolvedChartPresentation ResolveHistogramPresentation(
    const ResolvedChartPresentation& source)
{
    if (!source.IsReady() ||
        source.resolvedMapping.histogramMode == DatasetHistogramMode::None)
        return source;
    ResolvedChartPresentation result = source;
    if (source.series.size() != 1 || source.series.front().partitionColumnId)
    {
        result.status = ResolvedChartPresentationStatus::UnsupportedGrouping;
        result.diagnostic = "Histogram requires one unpartitioned observation series.";
        result.categories.clear(); result.series.clear(); return result;
    }
    std::vector<std::pair<double, std::uint64_t>> observations;
    for (const auto& value : source.series.front().alignedValues)
        if (value.status == ResolvedChartValueStatus::Finite &&
            std::isfinite(value.value) && value.sourceRowId)
            observations.emplace_back(value.value, *value.sourceRowId);
    if (observations.empty())
    {
        result.status = ResolvedChartPresentationStatus::NoValueColumns;
        result.diagnostic = "Histogram has no finite observations.";
        result.categories.clear(); result.series.clear(); return result;
    }
    std::vector<double> edges = source.resolvedMapping.histogramEdges;
    if (edges.empty())
    {
        const auto [minimum, maximum] = std::minmax_element(observations.begin(),
            observations.end(), [](const auto& a, const auto& b)
            { return a.first < b.first; });
        double low = minimum->first, high = maximum->first;
        if (!(high > low)) { low -= 0.5; high += 0.5; }
        const std::size_t count = (std::clamp)(
            source.resolvedMapping.histogramBinCount, std::size_t{1},
            std::size_t{512});
        edges.reserve(count + 1);
        for (std::size_t index = 0; index <= count; ++index)
            edges.push_back(low + (high - low) * static_cast<double>(index) /
                static_cast<double>(count));
    }
    if (edges.size() < 2 || edges.size() > 513 ||
        !std::all_of(edges.begin(), edges.end(), [](double x)
            { return std::isfinite(x); }) ||
        std::adjacent_find(edges.begin(), edges.end(),
            [](double a, double b) { return !(b > a); }) != edges.end())
    {
        result.status = ResolvedChartPresentationStatus::InvalidMapping;
        result.diagnostic = "Histogram bin edges must be finite and strictly increasing.";
        result.categories.clear(); result.series.clear(); return result;
    }
    ChartSeriesPresentation bins = source.series.front();
    bins.stableSeriesIdentity += ":histogram";
    bins.displayName = source.resolvedMapping.histogramMode ==
            DatasetHistogramMode::Frequency ? "Frequency" :
        source.resolvedMapping.histogramMode ==
            DatasetHistogramMode::RelativeFrequency ? "Relative frequency" :
            "Probability density";
    bins.unit.reset(); bins.alignedValues.assign(edges.size() - 1, {});
    result.categories.clear(); result.categories.reserve(edges.size() - 1);
    for (std::size_t index = 0; index + 1 < edges.size(); ++index)
    {
        std::ostringstream label;
        label << '[' << edges[index] << ", " << edges[index + 1]
            << (index + 2 == edges.size() ? ']' : ')');
        result.categories.push_back({"histogram.bin." + std::to_string(index),
            {}, label.str(), index, (edges[index] + edges[index + 1]) * 0.5});
    }
    for (const auto& observation : observations)
    {
        if (observation.first < edges.front() || observation.first > edges.back())
        {
            result.status = ResolvedChartPresentationStatus::InvalidMapping;
            result.diagnostic = "An observation lies outside the histogram boundaries.";
            result.categories.clear(); result.series.clear(); return result;
        }
        auto upper = std::upper_bound(edges.begin(), edges.end(), observation.first);
        const std::size_t index = upper == edges.end() ? edges.size() - 2 :
            static_cast<std::size_t>(upper - edges.begin() - 1);
        auto& value = bins.alignedValues[index];
        value.status = ResolvedChartValueStatus::Finite;
        value.value += 1.0;
        value.sourceRowIds.push_back(observation.second);
    }
    const double total = static_cast<double>(observations.size());
    for (std::size_t index = 0; index < bins.alignedValues.size(); ++index)
    {
        auto& value = bins.alignedValues[index];
        if (value.status != ResolvedChartValueStatus::Finite)
        { value.status = ResolvedChartValueStatus::Finite; value.value = 0.0; }
        if (source.resolvedMapping.histogramMode ==
            DatasetHistogramMode::RelativeFrequency) value.value /= total;
        else if (source.resolvedMapping.histogramMode ==
            DatasetHistogramMode::Density)
            value.value /= total * (edges[index + 1] - edges[index]);
    }
    result.series.assign(1, std::move(bins));
    result.xAxisDisplayName = source.series.front().displayName;
    result.xAxisUnit = source.series.front().unit;
    result.yAxisDisplayName = result.series.front().displayName;
    result.yAxisUnit.reset(); result.yUnitsCompatible = true;
    return result;
}
}
