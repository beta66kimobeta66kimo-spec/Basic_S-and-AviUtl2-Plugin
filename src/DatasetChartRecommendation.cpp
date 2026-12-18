#include "DatasetChartRecommendation.h"
#include "DatasetInspection.h"

#include <algorithm>
#include <limits>
#include <set>

namespace DataModel
{
namespace
{
using Role = RecommendationVariableRole;
using Reason = RecommendationReasonCode;

const std::vector<ChartRequirement>& Requirements()
{
    static const std::vector<ChartRequirement> values{
        {RecommendationChartKind::Bar, ChartAvailability::Available,
            ChartType::Bar, 0, 1, false, true, DatasetTransformation::None,
            {{Role::Category, {DatasetValueType::Categorical,
                DatasetValueType::Ordinal}, {}, 1, 1, true},
             {Role::Value, {DatasetValueType::Numeric},
                {DatasetColumnRole::DependentVariable, DatasetColumnRole::Value}}}},
        {RecommendationChartKind::Line, ChartAvailability::Available,
            ChartType::Line, 0, 2, true, false, DatasetTransformation::None,
            {{Role::X, {DatasetValueType::Numeric, DatasetValueType::Temporal},
                {DatasetColumnRole::IndependentVariable, DatasetColumnRole::Parameter}},
             {Role::Y, {DatasetValueType::Numeric},
                {DatasetColumnRole::DependentVariable, DatasetColumnRole::Value}}}},
        {RecommendationChartKind::Scatter, ChartAvailability::Available,
            ChartType::Scatter, 0, 1, true, false, DatasetTransformation::None,
            {{Role::X, {DatasetValueType::Numeric},
                {DatasetColumnRole::IndependentVariable, DatasetColumnRole::Parameter}},
             {Role::Y, {DatasetValueType::Numeric},
                {DatasetColumnRole::DependentVariable, DatasetColumnRole::Value}}}},
        {RecommendationChartKind::Pie, ChartAvailability::Available,
            ChartType::Polar, 0, 1, false, true, DatasetTransformation::None,
            {{Role::Category, {DatasetValueType::Categorical,
                DatasetValueType::Ordinal}, {}, 1, 1, true},
             {Role::Value, {DatasetValueType::Numeric},
                {DatasetColumnRole::DependentVariable, DatasetColumnRole::Value}}}},
        {RecommendationChartKind::Rose, ChartAvailability::Available,
            ChartType::Polar, 1, 1, false, true, DatasetTransformation::None,
            {{Role::Category, {DatasetValueType::Categorical,
                DatasetValueType::Ordinal}, {}, 1, 1, true},
             {Role::Value, {DatasetValueType::Numeric},
                {DatasetColumnRole::DependentVariable, DatasetColumnRole::Value}}}},
        {RecommendationChartKind::BoxPlot, ChartAvailability::Available,
            ChartType::BoxPlot, 0, 2, false, false, DatasetTransformation::None,
            {{Role::Value, {DatasetValueType::Numeric},
                {DatasetColumnRole::DependentVariable, DatasetColumnRole::Value}}}},
        {RecommendationChartKind::Heatmap, ChartAvailability::Available,
            ChartType::Heatmap, 0, 1, false, false,
            DatasetTransformation::NumericMatrixProjection,
            {{Role::MatrixValue, {DatasetValueType::Numeric}, {}, 1,
                (std::numeric_limits<std::size_t>::max)()}}},
        {RecommendationChartKind::NormalDistribution, ChartAvailability::Available,
            ChartType::NormalDistribution, 0, 2, false, false,
            DatasetTransformation::NormalParameterEstimation,
            {{Role::Value, {DatasetValueType::Numeric},
                {DatasetColumnRole::DependentVariable, DatasetColumnRole::Value}}}},
        {RecommendationChartKind::KernelDensity, ChartAvailability::Available,
            ChartType::NormalDistribution, 1, 2, false, false,
            DatasetTransformation::KernelDensityEstimation,
            {{Role::Value, {DatasetValueType::Numeric},
                {DatasetColumnRole::DependentVariable, DatasetColumnRole::Value}}}},
        {RecommendationChartKind::Histogram, ChartAvailability::Available,
            ChartType::Bar, 0, 1, false, false,
            DatasetTransformation::HistogramBinning,
            {{Role::Value, {DatasetValueType::Numeric},
                {DatasetColumnRole::DependentVariable, DatasetColumnRole::Value},
                1, 1, false}}},
        {RecommendationChartKind::GroupedBar, ChartAvailability::Available,
            ChartType::Bar, 0, 1, false, true, DatasetTransformation::None,
            {{Role::Category, {DatasetValueType::Categorical,
                DatasetValueType::Ordinal}, {}, 1, 1, false},
             {Role::Value, {DatasetValueType::Numeric},
                {DatasetColumnRole::DependentVariable, DatasetColumnRole::Value},
                2, (std::numeric_limits<std::size_t>::max)(), false}}},
        {RecommendationChartKind::StackedBar, ChartAvailability::Available,
            ChartType::Bar, 0, 1, false, true, DatasetTransformation::None,
            {{Role::Category, {DatasetValueType::Categorical,
                DatasetValueType::Ordinal}, {}, 1, 1, false},
             {Role::Value, {DatasetValueType::Numeric},
                {DatasetColumnRole::DependentVariable, DatasetColumnRole::Value},
                2, (std::numeric_limits<std::size_t>::max)(), false}}},
        {RecommendationChartKind::ViolinPlot, ChartAvailability::PlannedUnsupported},
        {RecommendationChartKind::DensityPlot, ChartAvailability::PlannedUnsupported},
        {RecommendationChartKind::Ecdf, ChartAvailability::PlannedUnsupported},
        {RecommendationChartKind::ScatterMatrix, ChartAvailability::PlannedUnsupported},
        {RecommendationChartKind::ParallelCoordinates,
            ChartAvailability::PlannedUnsupported}
    };
    return values;
}

bool Accepts(const ChartVariableRequirement& requirement,
    DatasetValueType value)
{
    if(value==DatasetValueType::Int64)value=DatasetValueType::Numeric;
    return std::find(requirement.acceptedTypes.begin(),
        requirement.acceptedTypes.end(), value) != requirement.acceptedTypes.end();
}

std::vector<std::size_t> MatchingColumns(const TypedDataset& dataset,
    const ChartVariableRequirement& requirement)
{
    std::vector<std::size_t> result;
    for (const DatasetColumnRole preferred : requirement.preferredSemanticRoles)
        for (std::size_t index = 0; index < dataset.columns.size(); ++index)
            if (dataset.columns[index].role == preferred &&
                Accepts(requirement, dataset.columns[index].valueType) &&
                std::find(result.begin(), result.end(), index) == result.end())
                result.push_back(index);
    for (std::size_t index = 0; index < dataset.columns.size(); ++index)
        if (Accepts(requirement, dataset.columns[index].valueType) &&
            std::find(result.begin(), result.end(), index) == result.end())
            result.push_back(index);
    return result;
}

std::size_t FiniteCount(const TypedDataset& dataset, std::size_t column)
{
    return static_cast<std::size_t>(std::count_if(dataset.rows.begin(),
        dataset.rows.end(), [&](const DatasetRow& row)
        { return ExactNumericProjection(row.cells[column]).has_value(); }));
}

void AddReason(ChartRecommendation& result, Reason reason)
{
    if (std::find(result.reasonCodes.begin(), result.reasonCodes.end(), reason) ==
        result.reasonCodes.end()) result.reasonCodes.push_back(reason);
}

void AddMissing(ChartRecommendation& result, Reason reason)
{
    if (std::find(result.missingRequirements.begin(),
            result.missingRequirements.end(), reason) ==
        result.missingRequirements.end())
        result.missingRequirements.push_back(reason);
    AddReason(result, reason);
}

bool IsCartesian(RecommendationChartKind chart)
{
    return chart == RecommendationChartKind::Bar ||
        chart == RecommendationChartKind::Line ||
        chart == RecommendationChartKind::Scatter;
}

ChartRecommendation Evaluate(const TypedDataset& dataset,
    const DatasetRecognitionProfile& profile, const ChartRequirement& requirement,
    const std::optional<DatasetChartMapping>& existingMapping)
{
    ChartRecommendation result;
    result.chart = requirement.chart;
    result.requiredTransformation = requirement.requiredTransformation;
    if (!profile.valid)
    {
        AddMissing(result, Reason::InvalidDataset);
        result.explanation = "The Dataset is invalid.";
        return result;
    }
    if (profile.rowCount < requirement.minimumRows)
    {
        AddMissing(result, profile.rowCount == 0
            ? Reason::EmptyDataset : Reason::InsufficientFiniteValues);
        result.explanation = "The Dataset does not contain enough observations.";
        return result;
    }

    if (IsCartesian(requirement.chart) && existingMapping)
    {
        const auto adapted = AdaptDatasetForChart(dataset, *existingMapping);
        if (adapted.IsReady())
        {
            result.compatibility = DatasetCompatibility::Direct;
            result.suggestedMappings = {{Role::X,
                adapted.data->resolvedMapping.xColumnId}, {Role::Y,
                adapted.data->resolvedMapping.yColumnId}};
            AddReason(result, Reason::ExistingMappingValid);
            result.explanation = "The existing mapping directly satisfies the chart.";
            return result;
        }
        AddReason(result, Reason::ExistingMappingInvalid);
    }

    bool missingRequired = false;
    bool ambiguous = false;
    bool usesTemporal = false;
    std::set<std::size_t> used;
    for (const auto& variable : requirement.variables)
    {
        const auto candidates = MatchingColumns(dataset, variable);
        std::vector<std::size_t> available;
        for (const auto index : candidates)
            if (!used.contains(index)) available.push_back(index);
        if (available.size() < variable.minimumVariables)
        {
            if (!variable.optional)
            {
                missingRequired = true;
                const bool numeric = std::find(variable.acceptedTypes.begin(),
                    variable.acceptedTypes.end(), DatasetValueType::Numeric) !=
                    variable.acceptedTypes.end();
                AddMissing(result, numeric ? Reason::MissingNumericColumn :
                    Reason::MissingCategoryColumn);
            }
            continue;
        }
        if (available.empty()) continue;
        const std::size_t selectedCount = variable.maximumVariables > 1
            ? (std::min)(available.size(), variable.maximumVariables) : 1;
        const auto selected = available.front();
        for (std::size_t index = 0; index < selectedCount; ++index)
        {
            used.insert(available[index]);
            result.suggestedMappings.push_back(
                {variable.role, dataset.columns[available[index]].id});
            usesTemporal = usesTemporal || dataset.columns[available[index]]
                .valueType == DatasetValueType::Temporal;
        }
        if (available.size() > variable.maximumVariables ||
            (available.size() > 1 && variable.maximumVariables == 1))
            ambiguous = true;
        if (variable.role == Role::Value || variable.role == Role::Y ||
            variable.role == Role::MatrixValue)
            if (IsAnalyticalNumeric(dataset.columns[selected].valueType) &&
                FiniteCount(dataset, selected) < requirement.minimumRows)
            {
                missingRequired = true;
                AddMissing(result, Reason::InsufficientFiniteValues);
            }
    }
    if (missingRequired)
    {
        result.compatibility = DatasetCompatibility::Incompatible;
        result.explanation = "Required compatible columns are missing.";
        return result;
    }

    if (profile.missingCellCount) AddReason(result, Reason::MissingValuesPresent);
    if (profile.nonFiniteCellCount) AddReason(result, Reason::NonFiniteValuesPresent);
    if (profile.ordinalColumnCount) AddReason(result, Reason::OrdinalOrderPreserved);
    if (profile.hasGroupingOpportunity)
        AddReason(result, Reason::GroupingOpportunityAvailable);

    if (usesTemporal)
    {
        result.requiredTransformation = DatasetTransformation::TemporalAxisProjection;
        result.compatibility = DatasetCompatibility::Incompatible;
        AddReason(result, Reason::TemporalSemanticsPreserved);
        AddMissing(result, Reason::UnsupportedTransformation);
        result.explanation =
            "A typed temporal-axis projection is required but is not currently supported; time is not treated as an untyped number.";
        return result;
    }

    if (requirement.requiredTransformation != DatasetTransformation::None)
    {
        result.compatibility = DatasetCompatibility::Transformable;
        AddMissing(result, Reason::TransformationRequired);
        result.explanation = requirement.requiredTransformation ==
                DatasetTransformation::NumericMatrixProjection
            ? "Numeric columns can be projected to a matrix without changing the Dataset."
            : requirement.requiredTransformation ==
                DatasetTransformation::NormalParameterEstimation
            ? "Normal-distribution parameters must be estimated from the selected numeric variable."
            : requirement.requiredTransformation ==
                DatasetTransformation::HistogramBinning
            ? "The selected numeric observations can be binned explicitly without changing the Dataset."
            : "Density estimation is required for the selected numeric variable.";
        return result;
    }

    if (IsCartesian(requirement.chart) && !existingMapping)
    {
        const auto automatic = ResolveAutomaticChartMapping(dataset);
        if (automatic && AdaptDatasetForChart(dataset, *automatic).IsReady())
        {
            result.compatibility = DatasetCompatibility::Direct;
            result.suggestedMappings = {{Role::X, automatic->xColumnId},
                {Role::Y, automatic->yColumnId}};
            AddReason(result, Reason::DeterministicRoleMapping);
            result.explanation =
                "Semantic column roles provide a deterministic direct mapping.";
            return result;
        }
    }

    const bool categoryMapping = requirement.chart == RecommendationChartKind::Pie ||
        requirement.chart == RecommendationChartKind::Rose ||
        requirement.chart == RecommendationChartKind::Bar ||
        requirement.chart == RecommendationChartKind::GroupedBar ||
        requirement.chart == RecommendationChartKind::StackedBar;
    if (ambiguous || categoryMapping)
    {
        result.compatibility = DatasetCompatibility::Mappable;
        AddMissing(result, Reason::ExplicitMappingRequired);
        if (ambiguous) AddReason(result, Reason::MultipleNumericCandidates);
        result.explanation = "Compatible columns exist; explicit role selection is required.";
        return result;
    }

    result.compatibility = DatasetCompatibility::Direct;
    AddReason(result, Reason::DeterministicRoleMapping);
    result.explanation = "Column roles provide a deterministic direct mapping.";
    return result;
}
}

DatasetRecognitionProfile RecognizeDataset(const TypedDataset& dataset)
{
    DatasetRecognitionProfile result;
    result.valid = dataset.IsValid();
    result.rowCount = dataset.rows.size();
    result.columnCount = dataset.columns.size();
    result.origin = dataset.origin;
    if (!result.valid) return result;
    result.hasSourceProvenance = !dataset.sourceId.empty() ||
        !dataset.lineage.empty();
    for (const auto& column : dataset.columns)
    {
        switch (column.valueType)
        {
        case DatasetValueType::Boolean: break; // Not a continuous measure.
        case DatasetValueType::Int64:
        case DatasetValueType::Numeric:
            ++result.numericColumnCount;
            result.numericColumnIds.push_back(column.id); break;
        case DatasetValueType::Categorical:
            ++result.categoricalColumnCount;
            result.categoryColumnIds.push_back(column.id); break;
        case DatasetValueType::Ordinal:
            ++result.ordinalColumnCount;
            result.categoryColumnIds.push_back(column.id); break;
        case DatasetValueType::Temporal:
            ++result.temporalColumnCount;
            result.temporalColumnIds.push_back(column.id); break;
        case DatasetValueType::Textual: ++result.textualColumnCount; break;
        }
    }
    for (const auto& row : dataset.rows)
    {
        result.hasSourceProvenance = result.hasSourceProvenance ||
            !row.provenance.sourceId.empty() || !row.provenance.relationId.empty() ||
            !row.provenance.branchId.empty();
        for (std::size_t index = 0; index < row.cells.size(); ++index)
        {
            const auto& cell = row.cells[index];
            if (cell.status == DatasetCellStatus::Missing ||
                cell.status == DatasetCellStatus::DoesNotExist ||
                cell.status == DatasetCellStatus::Unsupported ||
                cell.status == DatasetCellStatus::Indeterminate)
                ++result.missingCellCount;
            else if (cell.status == DatasetCellStatus::Undefined ||
                cell.status == DatasetCellStatus::PositiveInfinity ||
                cell.status == DatasetCellStatus::NegativeInfinity)
                ++result.nonFiniteCellCount;
            if (IsAnalyticalNumeric(dataset.columns[index].valueType) &&
                ExactNumericProjection(cell)) ++result.finiteNumericCellCount;
        }
    }
    result.hasGroupingOpportunity = !result.categoryColumnIds.empty() ||
        std::any_of(dataset.rows.begin(), dataset.rows.end(),
            [](const DatasetRow& row)
            { return !row.provenance.branchId.empty() ||
                !row.provenance.relationId.empty(); });
    return result;
}

std::span<const ChartRequirement> ChartRequirementCatalog() noexcept
{
    return Requirements();
}

std::vector<ChartRecommendation> RecommendCharts(const TypedDataset& dataset,
    const std::optional<DatasetChartMapping>& existingMapping)
{
    const auto profile = RecognizeDataset(dataset);
    std::vector<ChartRecommendation> result;
    for (const auto& requirement : Requirements())
        if (requirement.availability == ChartAvailability::Available)
            result.push_back(Evaluate(dataset, profile, requirement,
                existingMapping));
    return result;
}

DatasetChartMappingCandidate BuildDatasetChartMappingCandidate(
    const TypedDataset& dataset, const DatasetChartMapping& current,
    std::span<const SuggestedColumnBinding> suggestions)
{
    DatasetChartMappingCandidate result;
    result.mapping = current;
    result.mapping.mode = DatasetChartMappingMode::Explicit;
    for (const auto& suggestion : suggestions)
    {
        switch (suggestion.role)
        {
        case RecommendationVariableRole::X:
            result.mapping.xColumnId = suggestion.columnId; break;
        case RecommendationVariableRole::Y:
            result.mapping.yColumnId = suggestion.columnId; break;
        case RecommendationVariableRole::Value:
            if (result.mapping.yColumnId.empty())
                result.mapping.yColumnId = suggestion.columnId;
            else if (result.mapping.yColumnId != suggestion.columnId &&
                std::find(result.mapping.additionalValueColumnIds.begin(),
                    result.mapping.additionalValueColumnIds.end(),
                    suggestion.columnId) ==
                    result.mapping.additionalValueColumnIds.end())
                result.mapping.additionalValueColumnIds.push_back(
                    suggestion.columnId);
            break;
        case RecommendationVariableRole::Category:
            result.mapping.categoryColumnId = suggestion.columnId; break;
        case RecommendationVariableRole::Group:
            result.mapping.groupColumnId = suggestion.columnId; break;
        case RecommendationVariableRole::Series:
            result.mapping.seriesColumnId = suggestion.columnId; break;
        case RecommendationVariableRole::Time:
            result.mapping.timeColumnId = suggestion.columnId; break;
        case RecommendationVariableRole::Label:
            result.mapping.labelColumnId = suggestion.columnId; break;
        case RecommendationVariableRole::Facet:
            result.mapping.facetColumnId = suggestion.columnId; break;
        case RecommendationVariableRole::MatrixValue:
            if (result.mapping.yColumnId.empty())
                result.mapping.yColumnId = suggestion.columnId;
            else if (result.mapping.yColumnId != suggestion.columnId)
                result.mapping.additionalValueColumnIds.push_back(
                    suggestion.columnId);
            break;
        }
    }
    result.validation = ValidateDatasetChartMapping(dataset, result.mapping);
    return result;
}
}
