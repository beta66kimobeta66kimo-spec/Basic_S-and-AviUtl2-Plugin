#include "RelationDatasetSampling.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace Mathematics
{
namespace
{
using FunctionExpression::VariableIdentifier;

DataModel::DatasetCell StatusCell(RelationEvaluationResult evaluated) noexcept
{
    using Cell = DataModel::DatasetCell;
    using Status = DataModel::DatasetCellStatus;
    switch (evaluated.status)
    {
    case RelationEvaluationStatus::Finite: return Cell::Finite(evaluated.value);
    case RelationEvaluationStatus::OutsideDomain: return {Status::Missing, 0.0};
    case RelationEvaluationStatus::Excluded: return {Status::DoesNotExist, 0.0};
    case RelationEvaluationStatus::Undefined: return {Status::Undefined, 0.0};
    case RelationEvaluationStatus::Ambiguous: return {Status::Indeterminate, 0.0};
    case RelationEvaluationStatus::Unsupported: return {Status::Unsupported, 0.0};
    }
    return {Status::Unsupported, 0.0};
}

std::optional<std::vector<double>> BuildSamples(
    const RelationSamplingSpecification& specification)
{
    if (!std::isfinite(specification.start) || !std::isfinite(specification.end))
        return std::nullopt;
    const double span = specification.end - specification.start;
    const bool includeStart = specification.endpointPolicy ==
        SamplingEndpointPolicy::IncludeBoth || specification.endpointPolicy ==
        SamplingEndpointPolicy::IncludeStart;
    const bool includeEnd = specification.endpointPolicy ==
        SamplingEndpointPolicy::IncludeBoth || specification.endpointPolicy ==
        SamplingEndpointPolicy::IncludeEnd;
    std::vector<double> result;
    if (specification.mode == RelationSamplingMode::SampleCount)
    {
        const std::size_t count = specification.sampleCount;
        if (count == 0 || count > kMaximumRelationDatasetSamples) return std::nullopt;
        result.reserve(count);
        if (count == 1)
        {
            if (includeStart) result.push_back(specification.start);
            else if (includeEnd) result.push_back(specification.end);
            else result.push_back(specification.start + span * 0.5);
            return result;
        }
        const double denominator = includeStart && includeEnd ?
            static_cast<double>(count - 1) :
            !includeStart && !includeEnd ? static_cast<double>(count + 1) :
            static_cast<double>(count);
        const std::size_t offset = includeStart ? 0 : 1;
        for (std::size_t index = 0; index < count; ++index)
            result.push_back(specification.start + span *
                static_cast<double>(index + offset) / denominator);
        if (includeStart) result.front() = specification.start;
        if (includeEnd) result.back() = specification.end;
        return result;
    }
    if (!std::isfinite(specification.stepSize) || specification.stepSize == 0.0)
        return std::nullopt;
    if (span == 0.0)
    {
        if (includeStart || includeEnd) result.push_back(specification.start);
        return result;
    }
    const double step = std::copysign(std::abs(specification.stepSize), span);
    const double approximate = std::floor(std::abs(span / step) + 1.0e-12);
    if (!std::isfinite(approximate) || approximate >
        static_cast<double>(kMaximumRelationDatasetSamples)) return std::nullopt;
    const std::size_t steps = static_cast<std::size_t>(approximate);
    const std::size_t first = includeStart ? 0 : 1;
    for (std::size_t index = first; index <= steps; ++index)
    {
        const double value = specification.start + step * static_cast<double>(index);
        if ((span > 0.0 && value >= specification.end) ||
            (span < 0.0 && value <= specification.end)) break;
        result.push_back(value);
        if (result.size() > kMaximumRelationDatasetSamples) return std::nullopt;
    }
    const double lastGrid = specification.start + step * static_cast<double>(steps);
    const double tolerance = std::max(1.0, std::abs(span)) * 1.0e-12;
    const bool reachesEnd = std::abs(lastGrid - specification.end) <= tolerance;
    if (includeEnd)
    {
        if (result.size() >= kMaximumRelationDatasetSamples) return std::nullopt;
        if (result.empty() || std::abs(result.back() - specification.end) > tolerance)
            result.push_back(specification.end);
        else result.back() = specification.end;
    }
    else if (reachesEnd && !result.empty() &&
        std::abs(result.back() - specification.end) <= tolerance)
        result.pop_back();
    return result;
}

const RelationExpression* DependentExpression(const RelationBranch& branch,
    VariableIdentifier dependent) noexcept
{
    const auto matches = [dependent](const RelationExpression& expression)
    {
        return expression.ast.root && expression.ast.root->kind ==
            FunctionExpression::AstNode::Kind::Variable &&
            expression.ast.root->variable == dependent;
    };
    if (matches(branch.relation.left)) return &branch.relation.right;
    if (matches(branch.relation.right)) return &branch.relation.left;
    return nullptr;
}

DataModel::DatasetCell EvaluateExpressionCell(const RelationExpression* expression,
    VariableIdentifier independent, double input) noexcept
{
    using Status = DataModel::DatasetCellStatus;
    if (!expression) return {Status::Unsupported, 0.0};
    FunctionExpression::VariableBindings bindings;
    bindings.Set(independent, input);
    const auto value = FunctionExpression::EvaluateExpression(expression->ast,
        bindings);
    if (!value.valid) return {Status::Undefined, 0.0};
    return DataModel::DatasetCell::Finite(value.value);
}

std::string VariableName(VariableIdentifier value)
{
    if (value == VariableIdentifier::X) return "x";
    if (value == VariableIdentifier::Y) return "y";
    return "t";
}
}

RelationDatasetResult SampleRelationToDataset(
    const MathematicalRelation& relation,
    const RelationSamplingSpecification& specification)
{
    RelationDatasetResult result;
    const auto samples = BuildSamples(specification);
    if (!samples)
    {
        result.status = specification.mode == RelationSamplingMode::SampleCount &&
            specification.sampleCount > kMaximumRelationDatasetSamples ?
            RelationDatasetStatus::TooManySamples :
            RelationDatasetStatus::InvalidSpecification;
        return result;
    }
    result.requestedSampleCount = samples->size();
    const auto projection = ResolveRelationProjectionContext(relation);
    DataModel::TypedDataset dataset;
    dataset.sourceId = "mathematical-relation";
    dataset.origin = DataModel::DatasetOrigin::Derived;
    const auto addColumn = [&dataset](std::string id,
        DataModel::DatasetColumnRole role)
    { dataset.columns.push_back({id, id, role}); };

    if (projection.kind == RelationProjectionKind::UnsupportedImplicit ||
        projection.kind == RelationProjectionKind::Unsupported)
    {
        result.status = RelationDatasetStatus::UnsupportedRelation;
        return result;
    }
    const std::string independent = VariableName(projection.independentVariable);
    const std::string dependent = VariableName(projection.dependentVariable);
    if (projection.kind == RelationProjectionKind::Parametric2D)
    {
        addColumn("t", DataModel::DatasetColumnRole::Parameter);
        addColumn("x", DataModel::DatasetColumnRole::DependentVariable);
        addColumn("y", DataModel::DatasetColumnRole::DependentVariable);
        const RelationExpression* xExpression = nullptr;
        const RelationExpression* yExpression = nullptr;
        for (const auto& branch : relation.branches)
        {
            if (const auto* expression = DependentExpression(branch,
                VariableIdentifier::X)) xExpression = expression;
            if (const auto* expression = DependentExpression(branch,
                VariableIdentifier::Y)) yExpression = expression;
        }
        if (!xExpression || !yExpression)
        {
            result.status = RelationDatasetStatus::UnsupportedRelation;
            return result;
        }
        for (std::size_t index = 0; index < samples->size(); ++index)
            dataset.rows.push_back({index + 1,
                {DataModel::DatasetCell::Finite((*samples)[index]),
                 EvaluateExpressionCell(xExpression, VariableIdentifier::T, (*samples)[index]),
                 EvaluateExpressionCell(yExpression, VariableIdentifier::T, (*samples)[index])},
                {dataset.sourceId, {}, {}}});
    }
    else if (projection.kind == RelationProjectionKind::MultiBranchExplicit)
    {
        addColumn(independent, DataModel::DatasetColumnRole::IndependentVariable);
        addColumn(dependent, DataModel::DatasetColumnRole::DependentVariable);
        std::uint64_t rowId = 1;
        for (std::size_t branchIndex = 0; branchIndex < relation.branches.size(); ++branchIndex)
        {
            const auto& branch = relation.branches[branchIndex];
            if (!branch.enabled) continue;
            const auto* expression = DependentExpression(branch,
                projection.dependentVariable);
            const std::string relationId = "relation." + std::to_string(branchIndex + 1);
            for (double sample : *samples)
                dataset.rows.push_back({rowId++,
                    {DataModel::DatasetCell::Finite(sample),
                     EvaluateExpressionCell(expression,
                        projection.independentVariable, sample)},
                    {dataset.sourceId, relationId, relationId}});
        }
    }
    else
    {
        addColumn(independent, DataModel::DatasetColumnRole::IndependentVariable);
        addColumn(dependent, DataModel::DatasetColumnRole::DependentVariable);
        for (std::size_t index = 0; index < samples->size(); ++index)
        {
            const double sample = (*samples)[index];
            dataset.rows.push_back({index + 1,
                {DataModel::DatasetCell::Finite(sample),
                 StatusCell(EvaluateExplicitRelation(relation, sample))},
                {dataset.sourceId, {}, {}}});
        }
    }
    if (!dataset.IsValid()) return result;
    result.status = RelationDatasetStatus::Ready;
    result.dataset = std::move(dataset);
    return result;
}
}
