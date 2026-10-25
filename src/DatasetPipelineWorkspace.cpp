#include "DatasetPipelineWorkspace.h"

#include <algorithm>
#include <atomic>
#include <charconv>
#include <chrono>
#include <fstream>
#include <iomanip>
#include <limits>
#include <locale>
#include <sstream>
#include <unordered_map>
#include <unordered_set>

namespace DataModel
{
namespace
{
DatasetChartSource SourceFor(DatasetPipelineStageKind stage,
    DatasetChartSource selected) noexcept
{
    switch (stage)
    {
    case DatasetPipelineStageKind::Original: return DatasetChartSource::Original;
    case DatasetPipelineStageKind::Derived: return DatasetChartSource::Derived;
    case DatasetPipelineStageKind::Filtered: return DatasetChartSource::Filtered;
    case DatasetPipelineStageKind::GroupedAggregated:
        return DatasetChartSource::GroupedAggregated;
    case DatasetPipelineStageKind::ChartMapping: return selected;
    }
    return selected;
}

bool IsConfigured(DatasetPipelineStageKind stage,
    const std::optional<DatasetFilterSpecification>& filter,
    const std::optional<DatasetGroupingSpecification>& grouping,
    const std::vector<DatasetOperationSpecification>& operations) noexcept
{
    switch (stage)
    {
    case DatasetPipelineStageKind::Original:
    case DatasetPipelineStageKind::ChartMapping: return true;
    case DatasetPipelineStageKind::Derived: return !operations.empty();
    case DatasetPipelineStageKind::Filtered: return filter.has_value();
    case DatasetPipelineStageKind::GroupedAggregated: return grouping.has_value();
    }
    return false;
}

const DatasetColumn* Column(const TypedDataset& dataset,
    std::string_view id) noexcept
{
    const auto found = std::find_if(dataset.columns.begin(),
        dataset.columns.end(), [id](const auto& value) { return value.id == id; });
    return found == dataset.columns.end() ? nullptr : &*found;
}

std::size_t ColumnIndex(const TypedDataset& dataset, std::string_view id) noexcept
{
    const auto found = std::find_if(dataset.columns.begin(),
        dataset.columns.end(), [id](const auto& value) { return value.id == id; });
    return found == dataset.columns.end() ? dataset.columns.size() :
        static_cast<std::size_t>(std::distance(dataset.columns.begin(), found));
}

bool CellEqual(const DatasetCell& left, const DatasetCell& right) noexcept
{ return left == right; }

std::string Number(double value)
{
    std::ostringstream output;
    output.imbue(std::locale::classic());
    output << std::setprecision(std::numeric_limits<double>::max_digits10)
        << value;
    return output.str();
}

std::string CategoryText(const DatasetColumn& column, std::string_view id)
{
    const auto found = std::find_if(column.categories.begin(),
        column.categories.end(), [id](const auto& category)
        { return category.id == id; });
    return found == column.categories.end() ? std::string{id} :
        (found->displayName.empty() ? found->id : found->displayName);
}

std::string CellText(const DatasetColumn& column, const DatasetCell& cell,
    const DatasetDelimitedExportOptions& options, bool& forceQuote)
{
    using Status = DatasetCellStatus;
    switch (cell.status)
    {
    case Status::Missing: return options.missingToken;
    case Status::Undefined: return options.undefinedToken;
    case Status::DoesNotExist: return options.absentToken;
    case Status::PositiveInfinity: return "+inf";
    case Status::NegativeInfinity: return "-inf";
    case Status::Unsupported: return "<unsupported>";
    case Status::Indeterminate: return "<indeterminate>";
    case Status::Finite: break;
    }
    switch (cell.payloadKind)
    {
    case DatasetCellPayloadKind::Numeric: return Number(cell.value);
    case DatasetCellPayloadKind::Category:
        return CategoryText(column, cell.textValue);
    case DatasetCellPayloadKind::Temporal:
        return std::to_string(cell.temporalValue);
    case DatasetCellPayloadKind::Textual:
        forceQuote = cell.textValue.empty();
        return cell.textValue;
    }
    return options.undefinedToken;
}

std::string Quote(std::string_view value, char delimiter, bool force)
{
    const bool quote = force || value.find(delimiter) != std::string_view::npos ||
        value.find('"') != std::string_view::npos ||
        value.find('\r') != std::string_view::npos ||
        value.find('\n') != std::string_view::npos;
    if (!quote) return std::string{value};
    std::string result{"\""};
    for (const char character : value)
    {
        result.push_back(character);
        if (character == '"') result.push_back('"');
    }
    result.push_back('"');
    return result;
}

std::filesystem::path TemporaryPath(const std::filesystem::path& destination,
    std::string_view suffix)
{
    static std::atomic<std::uint64_t> sequence{0};
    auto result = destination;
    result += std::filesystem::path{std::string{suffix} + std::to_string(
        std::chrono::steady_clock::now().time_since_epoch().count()) + "-" +
        std::to_string(++sequence)};
    return result;
}
}

DatasetPipelineStageResult ResolveDatasetPipelineStage(
    const TypedDataset& dataset,
    const std::optional<DatasetFilterSpecification>& filter,
    const std::optional<DatasetGroupingSpecification>& grouping,
    const std::vector<DatasetOperationSpecification>& operations,
    const DatasetChartMapping& mapping, DatasetPipelineStageKind stage)
{
    DatasetPipelineStageResult result;
    result.kind = stage;
    if (!IsConfigured(stage, filter, grouping, operations))
    {
        result.status = DatasetPipelineStageStatus::Inactive;
        result.diagnostic = "The selected pipeline stage is not configured.";
        return result;
    }
    auto resolved = ResolveAnalysisData(dataset, filter, grouping, operations,
        SourceFor(stage, mapping.source));
    if (!resolved.IsReady())
    {
        result.status = DatasetPipelineStageStatus::Invalid;
        result.diagnostic = std::move(resolved.diagnostic);
        return result;
    }
    if (stage == DatasetPipelineStageKind::ChartMapping)
    {
        const auto validation = ValidateDatasetChartMapping(resolved.dataset,
            mapping);
        if (!validation.IsValid())
        {
            result.status = DatasetPipelineStageStatus::Invalid;
            result.diagnostic = validation.diagnostic;
            return result;
        }
    }
    result.status = DatasetPipelineStageStatus::Ready;
    result.dataset = std::move(resolved.dataset);
    result.provenance = std::move(resolved.provenance);
    return result;
}

DatasetPipelineComparison CompareDatasetPipelineStages(
    const TypedDataset& dataset,
    const std::optional<DatasetFilterSpecification>& filter,
    const std::optional<DatasetGroupingSpecification>& grouping,
    const std::vector<DatasetOperationSpecification>& operations,
    const DatasetChartMapping& mapping, DatasetPipelineStageKind before,
    DatasetPipelineStageKind after, std::size_t maximumChangedCells)
{
    DatasetPipelineComparison result;
    result.beforeStage = before; result.afterStage = after;
    const auto left = ResolveDatasetPipelineStage(dataset, filter, grouping,
        operations, mapping, before);
    const auto right = ResolveDatasetPipelineStage(dataset, filter, grouping,
        operations, mapping, after);
    result.beforeStatus = left.status; result.afterStatus = right.status;
    if (!left.IsReady() || !right.IsReady())
    {
        result.diagnostic = !left.IsReady() ? left.diagnostic : right.diagnostic;
        return result;
    }
    result.beforeRows = left.dataset.rows.size();
    result.afterRows = right.dataset.rows.size();
    result.beforeColumns = left.dataset.columns.size();
    result.afterColumns = right.dataset.columns.size();
    for (const auto& column : left.dataset.columns)
        (Column(right.dataset, column.id) ? result.sharedColumnIds :
            result.removedColumnIds).push_back(column.id);
    for (const auto& column : right.dataset.columns)
        if (!Column(left.dataset, column.id)) result.addedColumnIds.push_back(column.id);

    const auto aggregateStage = [&](DatasetPipelineStageKind stage)
    {
        return stage == DatasetPipelineStageKind::GroupedAggregated ||
            (stage == DatasetPipelineStageKind::ChartMapping &&
                mapping.source == DatasetChartSource::GroupedAggregated);
    };
    const bool leftAggregate = aggregateStage(before);
    const bool rightAggregate = aggregateStage(after);
    result.aggregateLevelComparison = leftAggregate || rightAggregate;
    constexpr std::size_t kMaximumAggregateSummaries = 50;
    const auto collectAggregateRows = [&](const DatasetPipelineStageResult& stage,
        std::vector<DatasetPipelineAggregateRowSummary>& destination)
    {
        const auto count = (std::min)(stage.provenance.size(),
            kMaximumAggregateSummaries);
        destination.reserve(count);
        for (std::size_t index = 0; index < count; ++index)
            destination.push_back({stage.provenance[index].groupIdentity,
                stage.provenance[index].sourceRowIds.size(),
                stage.provenance[index].sourceRowIds});
        result.aggregateRowsTruncated = result.aggregateRowsTruncated ||
            stage.provenance.size() > count;
    };
    if (leftAggregate) collectAggregateRows(left, result.beforeAggregateRows);
    if (rightAggregate) collectAggregateRows(right, result.afterAggregateRows);
    if (leftAggregate != rightAggregate)
    {
        result.oneToOneComparisonUnavailable = true;
        result.diagnostic = "Aggregate rows represent multiple source observations; one-to-one row comparison is not mathematically valid.";
        result.addedRows = right.dataset.rows.size();
        result.removedRows = left.dataset.rows.size();
        return result;
    }

    std::unordered_map<std::string, std::size_t> rightRows;
    for (std::size_t index = 0; index < right.dataset.rows.size(); ++index)
    {
        const auto identity = rightAggregate && index < right.provenance.size()
            ? right.provenance[index].groupIdentity
            : std::to_string(right.dataset.rows[index].stableId);
        rightRows.emplace(identity, index);
    }
    std::unordered_set<std::string> matched;
    for (std::size_t leftIndex = 0; leftIndex < left.dataset.rows.size(); ++leftIndex)
    {
        const auto identity = leftAggregate && leftIndex < left.provenance.size()
            ? left.provenance[leftIndex].groupIdentity
            : std::to_string(left.dataset.rows[leftIndex].stableId);
        const auto found = rightRows.find(identity);
        if (found == rightRows.end()) { ++result.removedRows; continue; }
        matched.insert(identity); ++result.matchedRows;
        const auto& leftRow = left.dataset.rows[leftIndex];
        const auto& rightRow = right.dataset.rows[found->second];
        for (const auto& columnId : result.sharedColumnIds)
        {
            const auto li = ColumnIndex(left.dataset, columnId);
            const auto ri = ColumnIndex(right.dataset, columnId);
            const DatasetCell beforeCell = li < leftRow.cells.size()
                ? leftRow.cells[li] : DatasetCell{DatasetCellStatus::DoesNotExist};
            const DatasetCell afterCell = ri < rightRow.cells.size()
                ? rightRow.cells[ri] : DatasetCell{DatasetCellStatus::DoesNotExist};
            if (CellEqual(beforeCell, afterCell)) continue;
            if (result.changedCells.size() >= maximumChangedCells)
            { result.changesTruncated = true; continue; }
            DatasetPipelineCellDifference difference{leftRow.stableId,
                rightRow.stableId, identity, columnId, beforeCell, afterCell};
            const auto* lc = Column(left.dataset, columnId);
            const auto* rc = Column(right.dataset, columnId);
            if (beforeCell.HasFiniteValue() && afterCell.HasFiniteValue() &&
                lc && rc && lc->unit == rc->unit)
                difference.numericDelta = afterCell.value - beforeCell.value;
            result.changedCells.push_back(std::move(difference));
        }
    }
    result.addedRows = right.dataset.rows.size() - matched.size();
    return result;
}

std::vector<DatasetAnalysisOperationEntry> BuildDatasetAnalysisOperations(
    const TypedDataset& dataset,
    const std::optional<DatasetFilterSpecification>& filter,
    const std::optional<DatasetGroupingSpecification>& grouping,
    const std::vector<DatasetOperationSpecification>& operations,
    const DatasetChartMapping& mapping)
{
    std::vector<DatasetAnalysisOperationEntry> result;
    result.push_back({DatasetAnalysisOperationKind::Source,
        dataset.sourceId.empty() ? "dataset" : dataset.sourceId,
        "Source Dataset", {}, {}, {}, 0, true, dataset.IsValid(),
        dataset.IsValid() ? std::string{} : "Dataset is invalid."});
    auto source = ResolveAnalysisData(dataset, filter, grouping, operations,
        DatasetChartSource::Original);
    TypedDataset current = source.dataset;
    std::size_t order = 1;
    for (const auto& operation : operations)
    {
        std::string diagnostic;
        const bool valid = current.IsValid() && ValidateDatasetOperation(current,
            operation, diagnostic);
        result.push_back({DatasetAnalysisOperationKind::Derived,
            operation.operationId, operation.outputDisplayName.empty()
                ? "Derived: " + operation.outputColumnId
                : "Derived: " + operation.outputDisplayName,
            operation.inputColumnIds, {operation.outputColumnId},
            "kind=" + std::to_string(static_cast<unsigned>(operation.kind)) +
                "; constant=" + Number(operation.constant), order++,
            mapping.source != DatasetChartSource::Original, valid, diagnostic});
        if (valid)
        {
            const auto derived = DeriveDatasetColumn(current, operation);
            if (derived.IsReady()) current = derived.dataset;
        }
    }
    if (filter)
    {
        const auto selection = FilterDatasetRows(current, *filter);
        result.push_back({DatasetAnalysisOperationKind::Filter, "analysis.filter",
            "Typed Filter", {filter->columnId}, {},
            "comparison=" + std::to_string(static_cast<unsigned>(filter->comparison)),
            order++, mapping.source == DatasetChartSource::Filtered ||
                mapping.source == DatasetChartSource::GroupedAggregated,
            selection.IsReady(), selection.diagnostic});
    }
    if (grouping)
    {
        const bool active = mapping.source == DatasetChartSource::GroupedAggregated;
        result.push_back({DatasetAnalysisOperationKind::Group, "analysis.group",
            "Group", {grouping->dimensionColumnId}, {},
            "includeMissing=" + std::to_string(grouping->includeMissingGroup),
            order++, active, Column(current, grouping->dimensionColumnId) != nullptr,
            Column(current, grouping->dimensionColumnId) ? std::string{} :
                "Grouping dimension is unavailable."});
        const auto aggregate = AggregateDatasetGroups(current, *grouping);
        result.push_back({DatasetAnalysisOperationKind::Aggregate,
            "analysis.aggregate", "Aggregate", {grouping->valueColumnId},
            {"analysis.aggregate." + std::to_string(
                static_cast<unsigned>(grouping->aggregation)) + "." +
                grouping->valueColumnId},
            "kind=" + std::to_string(static_cast<unsigned>(grouping->aggregation)),
            order++, active, aggregate.IsReady(), aggregate.diagnostic});
    }
    std::vector<std::string> chartInputs;
    if (!mapping.xColumnId.empty()) chartInputs.push_back(mapping.xColumnId);
    if (!mapping.categoryColumnId.empty()) chartInputs.push_back(mapping.categoryColumnId);
    if (!mapping.yColumnId.empty()) chartInputs.push_back(mapping.yColumnId);
    chartInputs.insert(chartInputs.end(), mapping.additionalValueColumnIds.begin(),
        mapping.additionalValueColumnIds.end());
    const auto selected = ResolveDatasetPipelineStage(dataset, filter, grouping,
        operations, mapping, DatasetPipelineStageKind::ChartMapping);
    result.push_back({DatasetAnalysisOperationKind::ChartMapping,
        "analysis.chart-mapping", "Chart Mapping", std::move(chartInputs), {},
        "source=" + std::to_string(static_cast<unsigned>(mapping.source)), order,
        true, selected.IsReady(), selected.diagnostic});
    return result;
}

DatasetDelimitedExportResult SerializeDatasetDelimited(
    const TypedDataset& dataset, const DatasetDelimitedExportOptions& options,
    std::string& bytes)
{
    bytes.clear();
    if (!dataset.IsValid())
        return {DatasetDelimitedExportStatus::InvalidDataset,
            "Dataset is invalid."};
    if (options.missingToken.empty() || options.undefinedToken.empty() ||
        options.absentToken.empty() || options.missingToken == options.undefinedToken ||
        options.missingToken == options.absentToken ||
        options.undefinedToken == options.absentToken)
        return {DatasetDelimitedExportStatus::InvalidOptions,
            "Missing/undefined/absent export tokens must be nonempty and distinct."};
    const char delimiter = options.format == DatasetDelimitedFormat::Csv ? ',' : '\t';
    if (options.includeUtf8Bom) bytes.append("\xEF\xBB\xBF", 3);
    for (std::size_t column = 0; column < dataset.columns.size(); ++column)
    {
        if (column) bytes.push_back(delimiter);
        const auto& metadata = dataset.columns[column];
        bytes += Quote(metadata.displayName.empty() ? metadata.id :
            metadata.displayName, delimiter, false);
    }
    bytes += "\r\n";
    for (const auto& row : dataset.rows)
    {
        for (std::size_t column = 0; column < dataset.columns.size(); ++column)
        {
            if (column) bytes.push_back(delimiter);
            DatasetCell cell = column < row.cells.size() ? row.cells[column] :
                DatasetCell{DatasetCellStatus::DoesNotExist};
            bool forceQuote = false;
            const auto value = CellText(dataset.columns[column], cell, options,
                forceQuote);
            bytes += Quote(value, delimiter, forceQuote);
        }
        bytes += "\r\n";
    }
    return {DatasetDelimitedExportStatus::Success, {}};
}

DatasetDelimitedExportResult WriteDatasetDelimitedFile(
    const TypedDataset& dataset, const DatasetDelimitedExportOptions& options,
    const std::filesystem::path& destination, bool overwrite)
{
    if (destination.empty())
        return {DatasetDelimitedExportStatus::IoError,
            "Export destination is empty."};
    std::string bytes;
    const auto serialized = SerializeDatasetDelimited(dataset, options, bytes);
    if (!serialized.IsSuccess()) return serialized;
    std::error_code error;
    if (std::filesystem::exists(destination, error) && !overwrite)
        return {DatasetDelimitedExportStatus::DestinationExists,
            "Export destination already exists."};
    if (error || std::filesystem::is_directory(destination, error))
        return {DatasetDelimitedExportStatus::IoError,
            "Export destination is not a writable file path."};
    const auto temporary = TemporaryPath(destination, ".write-");
    const auto backup = TemporaryPath(destination, ".backup-");
    {
        std::ofstream stream(temporary, std::ios::binary | std::ios::trunc);
        if (!stream) return {DatasetDelimitedExportStatus::IoError,
            "Could not create sibling temporary export."};
        stream.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
        stream.flush();
        if (!stream)
        {
            stream.close(); std::filesystem::remove(temporary, error);
            return {DatasetDelimitedExportStatus::IoError,
                "Could not write complete temporary export."};
        }
    }
    const bool existed = std::filesystem::exists(destination, error);
    if (existed)
    {
        std::filesystem::rename(destination, backup, error);
        if (error)
        { std::filesystem::remove(temporary, error); return {
            DatasetDelimitedExportStatus::IoError,
            "Could not preserve existing export."}; }
    }
    std::filesystem::rename(temporary, destination, error);
    if (error)
    {
        const auto message = error.message();
        if (existed)
        { std::error_code ignored; std::filesystem::rename(backup, destination, ignored); }
        std::filesystem::remove(temporary, error);
        return {DatasetDelimitedExportStatus::IoError,
            "Could not replace export: " + message};
    }
    if (existed) std::filesystem::remove(backup, error);
    return {DatasetDelimitedExportStatus::Success, {}};
}
}
