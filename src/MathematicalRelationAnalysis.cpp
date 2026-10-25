#include "MathematicalRelationAnalysis.h"

#include "FunctionAnalysis.h"

#include <algorithm>
#include <array>
#include <cmath>

namespace Mathematics
{
namespace
{
constexpr int kProbeCount = 12;

ExtendedRealResult ValueAt(const MathematicalRelation& relation,
    double x) noexcept
{
    const auto value = EvaluateExplicitRelation(relation, x);
    if (value.status == RelationEvaluationStatus::Finite)
        return ExtendedRealResult::Finite(value.value);
    if (value.status == RelationEvaluationStatus::Unsupported ||
        value.status == RelationEvaluationStatus::Ambiguous)
        return {ExtendedRealKind::Unsupported};
    return {ExtendedRealKind::Undefined};
}

DomainMembership RelationMembership(const MathematicalRelation& relation,
    double x) noexcept
{
    if (relation.kind != RelationKind::Piecewise)
        return relation.domain.Classify(x);
    bool excluded = false;
    for (const auto& branch : relation.branches)
    {
        if (!branch.enabled) continue;
        const auto membership = branch.domain.Classify(x);
        if (membership == DomainMembership::Included)
            return DomainMembership::Included;
        excluded = excluded || membership ==
            DomainMembership::ExplicitlyExcluded;
    }
    return excluded ? DomainMembership::ExplicitlyExcluded :
        DomainMembership::OutsideDeclaredDomain;
}

ExtendedRealResult OneSidedLimit(const MathematicalRelation& relation,
    double x, double direction, double scale) noexcept
{
    std::array<double, kProbeCount> values{};
    std::size_t count = 0;
    for (int level = 4; level < 4 + kProbeCount; ++level)
    {
        const double probe = x + direction * std::ldexp(scale, -level);
        const auto value = EvaluateExplicitRelation(relation, probe);
        if (value.status == RelationEvaluationStatus::Finite &&
            std::isfinite(value.value)) values[count++] = value.value;
    }
    if (count < 4) return {ExtendedRealKind::Undefined};
    const double magnitude = (std::max)(1.0, std::abs(values[count - 1]));
    const double finalDelta = std::abs(values[count - 1] - values[count - 2]);
    const double priorDelta = std::abs(values[count - 2] - values[count - 3]);
    if (finalDelta <= 1.0e-5 * magnitude ||
        (finalDelta < priorDelta * 0.6 && finalDelta <= 1.0e-3 * magnitude))
    {
        // Probe distances halve at every level.  First-order extrapolation
        // removes the remaining one-sided offset, so smooth relations do not
        // look like a jump merely because the final probes approach from
        // opposite directions.
        const double extrapolated = values[count - 1] * 2.0 -
            values[count - 2];
        return std::isfinite(extrapolated) ?
            ExtendedRealResult::Finite(extrapolated) :
            ExtendedRealResult{ExtendedRealKind::Undefined};
    }

    // Probe distances halve at every level.  A pole therefore has stable
    // sign and sustained multiplicative growth, independently of the chosen
    // domain scale.  This is deliberately relative evidence: a fixed large
    // value threshold made 1/x depend on the editor's domain width.
    int growth = 0;
    int stableSign = 0;
    int growingDelta = 0;
    for (std::size_t index = 1; index < count; ++index)
    {
        const double previous = std::abs(values[index - 1]);
        const double current = std::abs(values[index]);
        if (current > previous * 1.25) ++growth;
        if (std::signbit(values[index]) == std::signbit(values[index - 1]))
            ++stableSign;
        if (index >= 2)
        {
            const double previousDelta = std::abs(values[index - 1] -
                values[index - 2]);
            const double currentDelta = std::abs(values[index] -
                values[index - 1]);
            if (currentDelta > previousDelta * 1.25) ++growingDelta;
        }
    }
    const double firstMagnitude = (std::max)(1.0e-300,
        std::abs(values.front()));
    const bool scaleIndependentDivergence =
        growth >= static_cast<int>(count) - 3 &&
        stableSign >= static_cast<int>(count) - 2 &&
        growingDelta >= static_cast<int>(count) - 4 &&
        std::abs(values[count - 1]) / firstMagnitude >= 32.0;
    if (scaleIndependentDivergence)
        return {std::signbit(values[count - 1]) ?
            ExtendedRealKind::NegativeInfinity :
            ExtendedRealKind::PositiveInfinity};
    return {ExtendedRealKind::DoesNotExist};
}

DerivativeResult OneSidedDerivative(const MathematicalRelation& relation,
    double x, double direction, double scale) noexcept
{
    const double h = (std::max)(scale * 1.0e-6, 1.0e-9);
    const auto at = EvaluateExplicitRelation(relation, x);
    const auto near = EvaluateExplicitRelation(relation, x + direction * h);
    const auto far = EvaluateExplicitRelation(relation, x + direction * h * 2.0);
    if (near.status != RelationEvaluationStatus::Finite ||
        far.status != RelationEvaluationStatus::Finite)
        return {DerivativeKind::Undefined};
    double derivative = 0.0;
    if (at.status == RelationEvaluationStatus::Finite)
        derivative = direction * (near.value - at.value) / h;
    else
        derivative = direction * (far.value - near.value) / h;
    if (!std::isfinite(derivative)) return {DerivativeKind::Undefined};
    if (std::abs(derivative) > 1.0e5)
        return {std::signbit(derivative) ? DerivativeKind::NegativeInfinity :
            DerivativeKind::PositiveInfinity};
    return {DerivativeKind::Finite, derivative};
}

bool SameFinite(const ExtendedRealResult& left,
    const ExtendedRealResult& right) noexcept
{
    if (left.kind != ExtendedRealKind::Finite ||
        right.kind != ExtendedRealKind::Finite) return false;
    return std::abs(left.value - right.value) <= 1.0e-4 *
        (std::max)({1.0, std::abs(left.value), std::abs(right.value)});
}

bool DomainHasIntervalGap(const MathematicalDomain& domain,
    double a, double b) noexcept
{
    if (domain.includedIntervals.empty()) return false;
    constexpr int probes = 256;
    for (int index = 0; index <= probes; ++index)
    {
        const double x = a + (b - a) * static_cast<double>(index) / probes;
        if (domain.Classify(x) == DomainMembership::OutsideDeclaredDomain)
            return true;
    }
    return false;
}

DerivativeResult SecondDerivative(const MathematicalRelation& relation,
    double value, double minimum, double maximum, double scale) noexcept
{
    const double h = (std::max)(scale * 1.0e-4, 1.0e-7);
    const auto at = EvaluateExplicitRelation(relation, value);
    if (at.status != RelationEvaluationStatus::Finite)
        return {DerivativeKind::Undefined};
    const auto evaluate = [&](double input)
        { return EvaluateExplicitRelation(relation, input); };
    double second = 0.0;
    if (value - h >= minimum && value + h <= maximum)
    {
        const auto left = evaluate(value - h);
        const auto right = evaluate(value + h);
        if (left.status != RelationEvaluationStatus::Finite ||
            right.status != RelationEvaluationStatus::Finite)
            return {DerivativeKind::Undefined};
        second = (right.value - 2.0 * at.value + left.value) / (h * h);
    }
    else
    {
        const double direction = value + 3.0 * h <= maximum ? 1.0 :
            value - 3.0 * h >= minimum ? -1.0 : 0.0;
        if (direction == 0.0) return {DerivativeKind::Unavailable};
        const auto first = evaluate(value + direction * h);
        const auto secondPoint = evaluate(value + direction * 2.0 * h);
        const auto third = evaluate(value + direction * 3.0 * h);
        if (first.status != RelationEvaluationStatus::Finite ||
            secondPoint.status != RelationEvaluationStatus::Finite ||
            third.status != RelationEvaluationStatus::Finite)
            return {DerivativeKind::Undefined};
        second = (2.0 * at.value - 5.0 * first.value +
            4.0 * secondPoint.value - third.value) / (h * h);
    }
    return std::isfinite(second) ? DerivativeResult{DerivativeKind::Finite,
        second} : DerivativeResult{DerivativeKind::Undefined};
}

const RelationExpression* ParametricExpression(const MathematicalRelation& relation,
    FunctionExpression::VariableIdentifier dependent) noexcept
{
    const auto isVariable = [dependent](const RelationExpression& expression)
    {
        return expression.ast.root && expression.ast.root->kind ==
            FunctionExpression::AstNode::Kind::Variable &&
            expression.ast.root->variable == dependent;
    };
    for (const auto& branch : relation.branches)
    {
        if (isVariable(branch.relation.left)) return &branch.relation.right;
        if (isVariable(branch.relation.right)) return &branch.relation.left;
    }
    return nullptr;
}

std::optional<double> EvaluateParametric(const RelationExpression* expression,
    double t) noexcept
{
    if (!expression) return std::nullopt;
    FunctionExpression::VariableBindings bindings;
    bindings.Set(FunctionExpression::VariableIdentifier::T, t);
    const auto value = FunctionExpression::EvaluateExpression(expression->ast,
        bindings);
    return value.valid && std::isfinite(value.value) ?
        std::optional<double>{value.value} : std::nullopt;
}

DerivativeResult ParametricDerivative(const RelationExpression* expression,
    double t, double minimum, double maximum, double scale) noexcept
{
    const double h = (std::max)(scale * 1.0e-6, 1.0e-9);
    const auto at = EvaluateParametric(expression, t);
    if (!at) return {DerivativeKind::Undefined};
    if (t - h >= minimum && t + h <= maximum)
    {
        const auto left = EvaluateParametric(expression, t - h);
        const auto right = EvaluateParametric(expression, t + h);
        if (!left || !right) return {DerivativeKind::Undefined};
        const double derivative = (*right - *left) / (2.0 * h);
        return std::isfinite(derivative) ?
            DerivativeResult{DerivativeKind::Finite, derivative} :
            DerivativeResult{DerivativeKind::Undefined};
    }
    const double direction = t + h <= maximum ? 1.0 :
        t - h >= minimum ? -1.0 : 0.0;
    const auto near = direction == 0.0 ? std::nullopt :
        EvaluateParametric(expression, t + direction * h);
    if (!near) return {DerivativeKind::Unavailable};
    const double derivative = direction * (*near - *at) / h;
    return std::isfinite(derivative) ?
        DerivativeResult{DerivativeKind::Finite, derivative} :
        DerivativeResult{DerivativeKind::Undefined};
}
}

RelationPointAnalysis AnalyzeRelationPoint(const MathematicalRelation& relation,
    double independentValue, double domainMinimum, double domainMaximum) noexcept
{
    RelationPointAnalysis result;
    result.projection = ResolveRelationProjectionContext(relation);
    result.independentValue = independentValue;
    if (!std::isfinite(independentValue) || !std::isfinite(domainMinimum) ||
        !std::isfinite(domainMaximum) || !(domainMaximum > domainMinimum))
        return result;

    if (result.projection.kind == RelationProjectionKind::Parametric2D)
    {
        const auto* xExpression = ParametricExpression(relation,
            FunctionExpression::VariableIdentifier::X);
        const auto* yExpression = ParametricExpression(relation,
            FunctionExpression::VariableIdentifier::Y);
        const auto x = EvaluateParametric(xExpression, independentValue);
        const auto y = EvaluateParametric(yExpression, independentValue);
        result.domainMembership = independentValue >= domainMinimum &&
            independentValue <= domainMaximum ? DomainMembership::Included :
            DomainMembership::OutsideDeclaredDomain;
        if (!x || !y || result.domainMembership != DomainMembership::Included)
            return result;
        result.pointDefined = true;
        result.pointX = *x;
        result.pointY = *y;
        const double scale = (std::max)({1.0, std::abs(independentValue),
            domainMaximum - domainMinimum});
        result.parametricDx = ParametricDerivative(xExpression,
            independentValue, domainMinimum, domainMaximum, scale);
        result.parametricDy = ParametricDerivative(yExpression,
            independentValue, domainMinimum, domainMaximum, scale);
        if (result.parametricDx.kind == DerivativeKind::Finite &&
            result.parametricDy.kind == DerivativeKind::Finite)
        {
            const double dx = result.parametricDx.value;
            const double dy = result.parametricDy.value;
            if (std::hypot(dx, dy) > 1.0e-10)
            {
                const double orientationTolerance = 1.0e-5 *
                    (std::max)({1.0, std::abs(dx), std::abs(dy)});
                result.tangent.pointX = *x;
                result.tangent.pointY = *y;
                result.tangent.directionX = dx;
                result.tangent.directionY = dy;
                result.tangent.oneSided = independentValue == domainMinimum ||
                    independentValue == domainMaximum;
                result.tangent.kind = std::abs(dx) <= orientationTolerance ?
                    TangentKind::Vertical :
                    std::abs(dy) <= orientationTolerance ?
                    TangentKind::Horizontal : result.tangent.oneSided ?
                    TangentKind::OneSided : TangentKind::Ordinary;
            }
        }
        return result;
    }

    if (result.projection.kind == RelationProjectionKind::MultiBranchExplicit)
    {
        FunctionExpression::VariableBindings bindings;
        bindings.Set(result.projection.independentVariable, independentValue);
        for (const auto& branch : relation.branches)
        {
            const RelationExpression* expression = nullptr;
            const auto isDependent = [&result](const RelationExpression& item)
            {
                return item.ast.root && item.ast.root->kind ==
                    FunctionExpression::AstNode::Kind::Variable &&
                    item.ast.root->variable ==
                        result.projection.dependentVariable;
            };
            if (isDependent(branch.relation.left)) expression = &branch.relation.right;
            else if (isDependent(branch.relation.right)) expression = &branch.relation.left;
            if (!expression) continue;
            const auto value = FunctionExpression::EvaluateExpression(
                expression->ast, bindings);
            if (value.valid && std::isfinite(value.value))
                result.branchValues.push_back(value.value);
        }
        result.domainMembership = DomainMembership::Included;
        result.functionValue = result.branchValues.size() == 1 ?
            ExtendedRealResult::Finite(result.branchValues.front()) :
            ExtendedRealResult{ExtendedRealKind::Indeterminate};
        return result;
    }

    if (!result.projection.scalarAnalysisSupported) return result;
    result.domainMembership = RelationMembership(relation, independentValue);
    result.functionValue = ValueAt(relation, independentValue);
    if (result.functionValue.kind == ExtendedRealKind::Finite)
    {
        result.pointDefined = true;
        if (result.projection.axisMapping ==
            RelationAxisMapping::IndependentToCartesianX)
        {
            result.pointX = independentValue;
            result.pointY = result.functionValue.value;
        }
        else
        {
            result.pointX = result.functionValue.value;
            result.pointY = independentValue;
        }
    }
    const double scale = (std::max)({1.0, std::abs(independentValue),
        domainMaximum - domainMinimum});
    result.leftLimit = independentValue > domainMinimum ?
        OneSidedLimit(relation, independentValue, -1.0, scale) :
        ExtendedRealResult{ExtendedRealKind::Undefined};
    result.rightLimit = independentValue < domainMaximum ?
        OneSidedLimit(relation, independentValue, 1.0, scale) :
        ExtendedRealResult{ExtendedRealKind::Undefined};
    // A derivative at a point first requires a value at that point.  Nearby
    // difference quotients may diverge at a pole, but that is not f'(a).
    if (result.functionValue.kind == ExtendedRealKind::Finite)
    {
        result.leftDerivative = OneSidedDerivative(relation, independentValue,
            -1.0, scale);
        result.rightDerivative = OneSidedDerivative(relation, independentValue,
            1.0, scale);
    }
    else
    {
        result.leftDerivative = {DerivativeKind::Undefined};
        result.rightDerivative = {DerivativeKind::Undefined};
    }
    result.secondDerivative = SecondDerivative(relation, independentValue,
        domainMinimum, domainMaximum, scale);

    if ((result.leftLimit.kind == ExtendedRealKind::PositiveInfinity ||
            result.leftLimit.kind == ExtendedRealKind::NegativeInfinity) ||
        (result.rightLimit.kind == ExtendedRealKind::PositiveInfinity ||
            result.rightLimit.kind == ExtendedRealKind::NegativeInfinity))
        result.continuity = ContinuityClassification::Infinite;
    else if (SameFinite(result.leftLimit, result.rightLimit))
    {
        if (result.functionValue.kind != ExtendedRealKind::Finite ||
            !SameFinite(result.leftLimit, result.functionValue))
            result.continuity = ContinuityClassification::Removable;
        else result.continuity = ContinuityClassification::Continuous;
    }
    else if (independentValue == domainMinimum &&
        SameFinite(result.rightLimit, result.functionValue))
        result.continuity = ContinuityClassification::Continuous;
    else if (independentValue == domainMaximum &&
        SameFinite(result.leftLimit, result.functionValue))
        result.continuity = ContinuityClassification::Continuous;
    else if (result.leftLimit.kind == ExtendedRealKind::Finite &&
        result.rightLimit.kind == ExtendedRealKind::Finite)
        result.continuity = ContinuityClassification::Jump;
    else if (result.functionValue.kind != ExtendedRealKind::Finite)
        result.continuity = ContinuityClassification::Undefined;

    if (result.functionValue.kind != ExtendedRealKind::Finite)
        result.derivative = {DerivativeKind::Undefined};
    else if (result.leftDerivative.kind == DerivativeKind::Finite &&
        result.rightDerivative.kind == DerivativeKind::Finite)
    {
        const double average = (result.leftDerivative.value +
            result.rightDerivative.value) * 0.5;
        if (std::abs(result.leftDerivative.value -
                result.rightDerivative.value) <= 1.0e-3 *
                (std::max)(1.0, std::abs(average)))
            result.derivative = {DerivativeKind::Finite, average};
        else result.derivative = {DerivativeKind::DoesNotExist};
    }
    else if ((result.leftDerivative.kind == DerivativeKind::PositiveInfinity &&
            result.rightDerivative.kind == DerivativeKind::PositiveInfinity) ||
        (result.leftDerivative.kind == DerivativeKind::NegativeInfinity &&
            result.rightDerivative.kind == DerivativeKind::NegativeInfinity))
        result.derivative = result.leftDerivative;
    else if (independentValue == domainMinimum &&
        (result.rightDerivative.kind == DerivativeKind::Finite ||
         result.rightDerivative.kind == DerivativeKind::PositiveInfinity ||
         result.rightDerivative.kind == DerivativeKind::NegativeInfinity))
        result.derivative = result.rightDerivative;
    else if (independentValue == domainMaximum &&
        (result.leftDerivative.kind == DerivativeKind::Finite ||
         result.leftDerivative.kind == DerivativeKind::PositiveInfinity ||
         result.leftDerivative.kind == DerivativeKind::NegativeInfinity))
        result.derivative = result.leftDerivative;
    else result.derivative = {DerivativeKind::DoesNotExist};

    if (result.functionValue.kind == ExtendedRealKind::Finite &&
        result.continuity == ContinuityClassification::Continuous)
    {
        if (result.derivative.kind == DerivativeKind::Finite)
        {
            result.tangent.pointX = result.pointX;
            result.tangent.pointY = result.pointY;
            result.tangent.slope = result.derivative.value;
            const bool yFromX = result.projection.axisMapping ==
                RelationAxisMapping::IndependentToCartesianX;
            result.tangent.directionX = yFromX ? 1.0 : result.derivative.value;
            result.tangent.directionY = yFromX ? result.derivative.value : 1.0;
            result.tangent.oneSided = independentValue == domainMinimum ||
                independentValue == domainMaximum;
            if (std::abs(result.tangent.directionX) <= 1.0e-10)
                result.tangent.kind = TangentKind::Vertical;
            else if (std::abs(result.tangent.directionY) <= 1.0e-10)
                result.tangent.kind = TangentKind::Horizontal;
            else result.tangent.kind = result.tangent.oneSided ?
                TangentKind::OneSided : TangentKind::Ordinary;
        }
        else if (result.derivative.kind == DerivativeKind::PositiveInfinity ||
            result.derivative.kind == DerivativeKind::NegativeInfinity)
        {
            result.tangent.pointX = result.pointX;
            result.tangent.pointY = result.pointY;
            const double sign = result.derivative.kind ==
                DerivativeKind::NegativeInfinity ? -1.0 : 1.0;
            if (result.projection.axisMapping ==
                RelationAxisMapping::IndependentToCartesianX)
            {
                result.tangent.kind = TangentKind::Vertical;
                result.tangent.directionY = sign;
            }
            else
            {
                result.tangent.kind = TangentKind::Horizontal;
                result.tangent.directionX = sign;
            }
        }
    }
    return result;
}

IntegralResult IntegrateMathematicalRelation(
    const MathematicalRelation& relation, double a, double b)
{
    if (!std::isfinite(a) || !std::isfinite(b) ||
        (relation.kind != RelationKind::Explicit &&
         relation.kind != RelationKind::Piecewise) ||
        !ResolveRelationProjectionContext(relation).integralSupported)
        return {IntegralResultKind::Unsupported};
    if (a == b) return {IntegralResultKind::Finite, 0.0};
    const double low = (std::min)(a, b), high = (std::max)(a, b);
    if (relation.kind == RelationKind::Piecewise)
    {
        struct Span
        {
            double low = 0.0;
            double high = 0.0;
            const RelationBranch* branch = nullptr;
        };
        std::vector<Span> spans;
        for (const auto& branch : relation.branches)
        {
            if (!branch.enabled || branch.domain.includedIntervals.empty())
                continue;
            for (const auto& interval : branch.domain.includedIntervals)
            {
                const double branchLow = interval.hasLower ?
                    (std::max)(low, interval.lower) : low;
                const double branchHigh = interval.hasUpper ?
                    (std::min)(high, interval.upper) : high;
                if (branchHigh > branchLow)
                    spans.push_back({branchLow, branchHigh, &branch});
            }
        }
        std::sort(spans.begin(), spans.end(), [](const Span& left,
            const Span& right) { return left.low < right.low; });
        const double tolerance = (std::max)(1.0, high - low) * 1.0e-10;
        double cursor = low;
        double total = 0.0;
        for (const auto& span : spans)
        {
            if (span.low > cursor + tolerance)
                return {IntegralResultKind::DoesNotExist};
            if (span.high <= cursor + tolerance) continue;
            const auto& clause = span.branch->relation;
            const std::wstring equation = clause.left.source + L"=" +
                clause.right.source;
            const auto function = EvaluableFunction::Create(equation,
                span.low, span.high);
            if (!function) return {IntegralResultKind::Undefined};
            const auto value = function->DefiniteIntegral(span.low,
                span.high);
            if (!value) return {IntegralResultKind::DoesNotExist};
            total += *value;
            cursor = (std::max)(cursor, span.high);
        }
        if (cursor < high - tolerance || !std::isfinite(total))
            return {IntegralResultKind::DoesNotExist};
        return {IntegralResultKind::Finite, a <= b ? total : -total};
    }
    if (DomainHasIntervalGap(relation.domain, low, high))
        return {IntegralResultKind::DoesNotExist};
    for (const auto& exclusion : relation.domain.exclusions)
        if (exclusion.kind == DomainExclusionKind::Interval &&
            exclusion.interval.hasLower && exclusion.interval.hasUpper &&
            exclusion.interval.upper >= low && exclusion.interval.lower <= high)
            return {IntegralResultKind::DoesNotExist};
    const auto projection = TryProjectAsExplicitFunction(relation);
    if (!projection) return {IntegralResultKind::Unsupported};
    const auto function = EvaluableFunction::Create(
        relation.sourceRepresentation,
        low, high);
    if (!function) return {IntegralResultKind::Undefined};
    const auto value = function->DefiniteIntegral(a, b);
    return value ? IntegralResult{IntegralResultKind::Finite, *value} :
        IntegralResult{IntegralResultKind::DoesNotExist};
}
}
