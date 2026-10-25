#include "MathematicalRelationSampling.h"

#include <algorithm>
#include <cmath>

namespace Mathematics
{
namespace
{
FunctionExpression::EvaluationResult AsExpressionResult(
    RelationEvaluationResult result) noexcept
{
    using Error = FunctionExpression::EvaluationError;
    if (result.status == RelationEvaluationStatus::Finite &&
        std::isfinite(result.value))
        return {true, result.value, Error::None};
    if (result.status == RelationEvaluationStatus::OutsideDomain ||
        result.status == RelationEvaluationStatus::Excluded)
        return {false, 0.0, Error::DomainError};
    return {false, 0.0, Error::NonFiniteResult};
}

const RelationExpression* ParametricExpression(const RelationBranch& branch,
    FunctionExpression::VariableIdentifier dependent) noexcept
{
    const auto isDependent = [dependent](const RelationExpression& expression)
    {
        return expression.ast.root && expression.ast.root->kind ==
            FunctionExpression::AstNode::Kind::Variable &&
            expression.ast.root->variable == dependent;
    };
    if (isDependent(branch.relation.left)) return &branch.relation.right;
    if (isDependent(branch.relation.right)) return &branch.relation.left;
    return nullptr;
}

std::optional<double> EvaluateBranchY(const RelationBranch& branch,
    double x) noexcept
{
    const auto isY = [](const RelationExpression& expression)
    {
        return expression.ast.root && expression.ast.root->kind ==
            FunctionExpression::AstNode::Kind::Variable &&
            expression.ast.root->variable ==
                FunctionExpression::VariableIdentifier::Y;
    };
    const RelationExpression* expression = nullptr;
    if (isY(branch.relation.left)) expression = &branch.relation.right;
    else if (isY(branch.relation.right)) expression = &branch.relation.left;
    if (!expression) return std::nullopt;
    FunctionExpression::VariableBindings bindings;
    bindings.Set(FunctionExpression::VariableIdentifier::X, x);
    const auto evaluated = FunctionExpression::EvaluateExpression(
        expression->ast, bindings);
    return evaluated.valid && std::isfinite(evaluated.value) ?
        std::optional<double>{evaluated.value} : std::nullopt;
}

void AddDomainSpecialPoints(const MathematicalRelation& relation,
    RelationSampleResult& result, double span)
{
    const double probe = (std::max)(span * 1.0e-7, 1.0e-9);
    const auto add = [&](double x, bool closed)
    {
        double sampleX = x;
        auto value = EvaluateExplicitRelation(relation, sampleX);
        if (value.status != RelationEvaluationStatus::Finite && !closed)
        {
            const auto left = EvaluateExplicitRelation(relation, x - probe);
            const auto right = EvaluateExplicitRelation(relation, x + probe);
            if (left.status == RelationEvaluationStatus::Finite &&
                right.status == RelationEvaluationStatus::Finite &&
                std::abs(left.value - right.value) <=
                    1.0e-4 * (std::max)({1.0, std::abs(left.value),
                        std::abs(right.value)}))
                value = {RelationEvaluationStatus::Finite,
                    (left.value + right.value) * 0.5};
            else if (left.status == RelationEvaluationStatus::Finite) value = left;
            else if (right.status == RelationEvaluationStatus::Finite) value = right;
        }
        if (value.status == RelationEvaluationStatus::Finite)
            result.specialPoints.push_back({{x, value.value}, closed ?
                SpecialPointPresentation::Closed :
                SpecialPointPresentation::Open});
    };
    for (const auto& interval : relation.domain.includedIntervals)
    {
        if (interval.hasLower) add(interval.lower, interval.lowerClosed);
        if (interval.hasUpper) add(interval.upper, interval.upperClosed);
    }
    for (const auto& exclusion : relation.domain.exclusions)
        if (exclusion.kind == DomainExclusionKind::Point)
            add(exclusion.point, false);
}


void AddPiecewiseSpecialPoints(const MathematicalRelation& relation,
    RelationSampleResult& result)
{
    for (const auto& branch : relation.branches)
    {
        for (const auto& interval : branch.domain.includedIntervals)
        {
            const auto add = [&](double x, bool closed)
            {
                const auto y = EvaluateBranchY(branch, x);
                if (y) result.specialPoints.push_back({{x, *y}, closed ?
                    SpecialPointPresentation::Closed :
                    SpecialPointPresentation::Open});
            };
            if (interval.hasLower) add(interval.lower, interval.lowerClosed);
            if (interval.hasUpper) add(interval.upper, interval.upperClosed);
        }
    }
}
}

RelationSampleResult SampleMathematicalRelation(
    const MathematicalRelation& relation,
    const FunctionSampling::FunctionSamplingRequest& request)
{
    RelationSampleResult result;
    if (!FunctionSampling::IsValidFunctionSamplingRequest(request)) return result;

    if (relation.kind == RelationKind::Explicit ||
        relation.kind == RelationKind::Piecewise)
    {
        if (relation.explicitProjection == ExplicitProjectionKind::Unsupported)
        {
            result.status = RelationSampleStatus::UnsupportedRelation;
            return result;
        }
        result.sample = FunctionSampling::SampleFunctionEvaluator(
            [&relation](double value)
            { return AsExpressionResult(EvaluateExplicitRelation(relation, value)); },
            request);
        if (relation.explicitProjection == ExplicitProjectionKind::XFromY)
        {
            for (auto& segment : result.sample.geometry.segments)
                for (auto& point : segment.points) std::swap(point.x, point.y);
            for (auto& asymptote : result.sample.geometry.asymptotes)
                asymptote.kind = asymptote.kind ==
                    FunctionSampling::FunctionAsymptoteKind::Vertical ?
                    FunctionSampling::FunctionAsymptoteKind::Horizontal :
                    FunctionSampling::FunctionAsymptoteKind::Vertical;
        }
        AddDomainSpecialPoints(relation, result,
            request.xMax - request.xMin);
        if (relation.explicitProjection == ExplicitProjectionKind::XFromY)
            for (auto& point : result.specialPoints)
                std::swap(point.point.x, point.point.y);
        if (relation.kind == RelationKind::Piecewise)
            AddPiecewiseSpecialPoints(relation, result);
    }
    else if (relation.kind == RelationKind::MultiBranch &&
        !relation.branches.empty())
    {
        const auto projectionContext = ResolveRelationProjectionContext(relation);
        if (projectionContext.kind != RelationProjectionKind::MultiBranchExplicit)
        {
            result.status = RelationSampleStatus::UnsupportedRelation;
            return result;
        }
        const bool yFromX = projectionContext.axisMapping ==
            RelationAxisMapping::IndependentToCartesianX;
        result.sample.requestValid = true;
        result.sample.metadata.xMin = request.xMin;
        result.sample.metadata.xMax = request.xMax;
        result.sample.metadata.requestedInitialSampleCount =
            request.initialSampleCount;
        for (const auto& branch : relation.branches)
        {
            if (!branch.enabled) continue;
            const auto& source = branch.relation;
            const bool leftDependent = source.left.ast.root &&
                source.left.ast.root->kind ==
                    FunctionExpression::AstNode::Kind::Variable &&
                source.left.ast.root->variable ==
                    (yFromX ? FunctionExpression::VariableIdentifier::Y :
                        FunctionExpression::VariableIdentifier::X);
            const bool rightDependent = source.right.ast.root &&
                source.right.ast.root->kind ==
                    FunctionExpression::AstNode::Kind::Variable &&
                source.right.ast.root->variable ==
                    (yFromX ? FunctionExpression::VariableIdentifier::Y :
                        FunctionExpression::VariableIdentifier::X);
            if (!leftDependent && !rightDependent)
            {
                result.status = RelationSampleStatus::UnsupportedRelation;
                return result;
            }
            // The shared AST is move-only, so evaluate the canonical branch
            // directly rather than cloning it into the temporary relation.
            const auto branchSample = FunctionSampling::SampleFunctionEvaluator(
                [&source, leftDependent, yFromX](double independent)
                {
                    if (source.left.ast.root == nullptr ||
                        source.right.ast.root == nullptr)
                        return FunctionExpression::EvaluationResult{};
                    FunctionExpression::VariableBindings bindings;
                    bindings.Set(yFromX ? FunctionExpression::VariableIdentifier::X :
                        FunctionExpression::VariableIdentifier::Y, independent);
                    return FunctionExpression::EvaluateExpression(
                        leftDependent ? source.right.ast : source.left.ast, bindings);
                }, request);
            auto branchGeometry = branchSample.geometry;
            if (!yFromX)
            {
                for (auto& segment : branchGeometry.segments)
                    for (auto& point : segment.points)
                        std::swap(point.x, point.y);
                for (auto& asymptote : branchGeometry.asymptotes)
                    asymptote.kind = asymptote.kind ==
                        FunctionSampling::FunctionAsymptoteKind::Vertical ?
                        FunctionSampling::FunctionAsymptoteKind::Horizontal :
                        FunctionSampling::FunctionAsymptoteKind::Vertical;
            }
            result.sample.geometry.segments.insert(
                result.sample.geometry.segments.end(),
                branchGeometry.segments.begin(), branchGeometry.segments.end());
            result.sample.geometry.asymptotes.insert(
                result.sample.geometry.asymptotes.end(),
                branchGeometry.asymptotes.begin(), branchGeometry.asymptotes.end());
            result.sample.diagnostics.evaluationCount +=
                branchSample.diagnostics.evaluationCount;
            result.sample.diagnostics.validPointCount +=
                branchSample.diagnostics.validPointCount;
            result.sample.diagnostics.invalidPointCount +=
                branchSample.diagnostics.invalidPointCount;
            result.sample.diagnostics.domainErrorCount +=
                branchSample.diagnostics.domainErrorCount;
            result.sample.diagnostics.divisionByZeroCount +=
                branchSample.diagnostics.divisionByZeroCount;
            result.sample.diagnostics.overflowCount +=
                branchSample.diagnostics.overflowCount;
            result.sample.diagnostics.nonFiniteCount +=
                branchSample.diagnostics.nonFiniteCount;
            result.sample.diagnostics.candidateIntervalCount +=
                branchSample.diagnostics.candidateIntervalCount;
            result.sample.diagnostics.hitMaxSamples =
                result.sample.diagnostics.hitMaxSamples ||
                branchSample.diagnostics.hitMaxSamples;
            result.sample.diagnostics.hitMaxDepth =
                result.sample.diagnostics.hitMaxDepth ||
                branchSample.diagnostics.hitMaxDepth;
            result.sample.metadata.generatedSampleCount +=
                branchSample.metadata.generatedSampleCount;
            result.sample.metadata.maximumDepthVisited = (std::max)(
                result.sample.metadata.maximumDepthVisited,
                branchSample.metadata.maximumDepthVisited);
            result.sample.metadata.adaptiveEnabled =
                branchSample.metadata.adaptiveEnabled;
        }
        result.sample.diagnostics.segmentCount =
            result.sample.geometry.segments.size();
        result.sample.diagnostics.asymptoteCount =
            result.sample.geometry.asymptotes.size();
    }
    else if (relation.kind == RelationKind::Parametric &&
        relation.branches.size() == 2)
    {
        const RelationExpression* xExpression = nullptr;
        const RelationExpression* yExpression = nullptr;
        for (const auto& branch : relation.branches)
        {
            if (const auto* expression = ParametricExpression(branch,
                    FunctionExpression::VariableIdentifier::X))
                xExpression = expression;
            if (const auto* expression = ParametricExpression(branch,
                    FunctionExpression::VariableIdentifier::Y))
                yExpression = expression;
        }
        if (!xExpression || !yExpression)
        {
            result.status = RelationSampleStatus::UnsupportedRelation;
            return result;
        }
        result.sample.requestValid = true;
        result.sample.metadata.xMin = request.xMin;
        result.sample.metadata.xMax = request.xMax;
        result.sample.metadata.requestedInitialSampleCount =
            request.initialSampleCount;
        FunctionSampling::FunctionCurveSegment segment;
        for (std::size_t index = 0; index < request.initialSampleCount; ++index)
        {
            const double t = request.xMin + (request.xMax - request.xMin) *
                static_cast<double>(index) /
                static_cast<double>(request.initialSampleCount - 1);
            FunctionExpression::VariableBindings bindings;
            bindings.Set(FunctionExpression::VariableIdentifier::T, t);
            const auto x = FunctionExpression::EvaluateExpression(
                xExpression->ast, bindings);
            const auto y = FunctionExpression::EvaluateExpression(
                yExpression->ast, bindings);
            ++result.sample.diagnostics.evaluationCount;
            if (x.valid && y.valid && std::isfinite(x.value) &&
                std::isfinite(y.value))
            {
                segment.points.push_back({x.value, y.value});
                ++result.sample.diagnostics.validPointCount;
            }
            else
            {
                if (segment.points.size() >= 2)
                    result.sample.geometry.segments.push_back(std::move(segment));
                segment = {};
                ++result.sample.diagnostics.invalidPointCount;
            }
        }
        if (segment.points.size() >= 2)
            result.sample.geometry.segments.push_back(std::move(segment));
        result.sample.diagnostics.segmentCount =
            result.sample.geometry.segments.size();
        result.sample.metadata.generatedSampleCount =
            request.initialSampleCount;
        result.sample.metadata.adaptiveEnabled = false;
    }
    else
    {
        result.status = RelationSampleStatus::UnsupportedRelation;
        return result;
    }
    result.status = result.sample.HasDrawableSegments() ?
        RelationSampleStatus::Ready : RelationSampleStatus::NoDrawableValues;
    return result;
}
}
