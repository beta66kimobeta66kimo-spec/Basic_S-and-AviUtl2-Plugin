#include "MathematicalRelation.h"

#include "PiecewiseFunction.h"

#include <algorithm>
#include <cmath>
#include <cwctype>
#include <limits>
#include <iomanip>
#include <sstream>

namespace Mathematics
{
namespace
{
std::wstring_view Trim(std::wstring_view value) noexcept
{
    while (!value.empty() && std::iswspace(value.front()))
        value.remove_prefix(1);
    while (!value.empty() && std::iswspace(value.back()))
        value.remove_suffix(1);
    return value;
}

bool IsVariable(const RelationExpression& expression,
    FunctionExpression::VariableIdentifier variable) noexcept
{
    return expression.ast.root &&
        expression.ast.root->kind == FunctionExpression::AstNode::Kind::Variable &&
        expression.ast.root->variable == variable;
}

bool UsesOnly(const RelationExpression& expression,
    FunctionExpression::VariableIdentifier variable) noexcept
{
    return std::all_of(expression.variables.begin(), expression.variables.end(),
        [variable](auto item) { return item == variable; });
}

RelationExpression ParseSide(std::wstring_view source,
    FunctionExpression::ParseExpressionResult& parsed)
{
    RelationExpression result;
    result.source.assign(Trim(source));
    parsed = FunctionExpression::ParseExpression(result.source);
    if (parsed.valid)
    {
        result.variables = FunctionExpression::CollectVariables(parsed.ast);
        result.ast = std::move(parsed.ast);
    }
    return result;
}

ExplicitProjectionKind ClassifyExplicit(const RelationClause& clause) noexcept
{
    using Variable = FunctionExpression::VariableIdentifier;
    if (IsVariable(clause.left, Variable::Y) && UsesOnly(clause.right, Variable::X))
        return ExplicitProjectionKind::YFromX;
    if (IsVariable(clause.right, Variable::Y) && UsesOnly(clause.left, Variable::X))
        return ExplicitProjectionKind::YFromX;
    if (IsVariable(clause.left, Variable::X) && UsesOnly(clause.right, Variable::Y))
        return ExplicitProjectionKind::XFromY;
    if (IsVariable(clause.right, Variable::X) && UsesOnly(clause.left, Variable::Y))
        return ExplicitProjectionKind::XFromY;
    return ExplicitProjectionKind::Unsupported;
}

std::wstring ProjectionSource(const RelationClause& clause,
    ExplicitProjectionKind kind)
{
    using Variable = FunctionExpression::VariableIdentifier;
    if (kind == ExplicitProjectionKind::YFromX)
        return IsVariable(clause.left, Variable::Y) ? clause.right.source :
            clause.left.source;
    if (kind == ExplicitProjectionKind::XFromY)
        return IsVariable(clause.left, Variable::X) ? clause.right.source :
            clause.left.source;
    return {};
}

ParseRelationResult ParseClause(std::wstring_view source, bool shorthand)
{
    ParseRelationResult result;
    source = Trim(source);
    if (source.empty())
    {
        result.error = RelationParseError::Empty;
        return result;
    }
    std::size_t equal = std::wstring_view::npos;
    int depth = 0;
    for (std::size_t index = 0; index < source.size(); ++index)
    {
        const wchar_t value = source[index];
        if (value == L'(' || value == L'[' || value == L'{') ++depth;
        else if (value == L')' || value == L']' || value == L'}') --depth;
        else if (value == L'=' && depth == 0)
        {
            if (equal != std::wstring_view::npos)
            {
                result.error = RelationParseError::MultipleRelationOperators;
                result.errorPosition = index;
                return result;
            }
            equal = index;
        }
    }

    const std::wstring_view leftSource = equal == std::wstring_view::npos ?
        std::wstring_view(L"y") : source.substr(0, equal);
    const std::wstring_view rightSource = equal == std::wstring_view::npos ?
        source : source.substr(equal + 1);
    FunctionExpression::ParseExpressionResult leftParsed, rightParsed;
    RelationClause clause;
    clause.left = ParseSide(leftSource, leftParsed);
    clause.right = ParseSide(rightSource, rightParsed);
    if (!leftParsed.valid || !rightParsed.valid)
    {
        result.error = RelationParseError::InvalidExpression;
        if (!leftParsed.valid) result.errorPosition = leftParsed.errorPosition;
        else result.errorPosition = (equal == std::wstring_view::npos ? 0 : equal + 1) +
            rightParsed.errorPosition;
        return result;
    }
    result.relation.sourceRepresentation.assign(source);
    result.relation.legacyExpressionShorthand = shorthand ||
        equal == std::wstring_view::npos;
    result.relation.explicitProjection = ClassifyExplicit(clause);
    result.relation.kind = result.relation.explicitProjection ==
        ExplicitProjectionKind::Unsupported ? RelationKind::Implicit :
        RelationKind::Explicit;
    result.relation.clauses.push_back(std::move(clause));
    result.valid = true;
    return result;
}

DomainInterval FromLegacyDomain(const FunctionDomain& source) noexcept
{
    return {source.hasLowerBound, source.lowerBound, source.lowerInclusive,
        source.hasUpperBound, source.upperBound, source.upperInclusive};
}

bool ValidDomain(const MathematicalDomain& domain) noexcept
{
    for (const auto& interval : domain.includedIntervals)
    {
        if ((interval.hasLower && !std::isfinite(interval.lower)) ||
            (interval.hasUpper && !std::isfinite(interval.upper)) ||
            (interval.hasLower && interval.hasUpper &&
                (interval.upper < interval.lower ||
                 (interval.upper == interval.lower &&
                  (!interval.lowerClosed || !interval.upperClosed)))))
            return false;
    }
    for (const auto& exclusion : domain.exclusions)
    {
        if (exclusion.kind == DomainExclusionKind::Point)
        {
            if (!std::isfinite(exclusion.point)) return false;
        }
        else if (!ValidDomain({{exclusion.interval}, {}})) return false;
    }
    return true;
}

RelationEvaluationStatus DomainStatus(DomainMembership membership) noexcept
{
    if (membership == DomainMembership::OutsideDeclaredDomain)
        return RelationEvaluationStatus::OutsideDomain;
    if (membership == DomainMembership::ExplicitlyExcluded)
        return RelationEvaluationStatus::Excluded;
    return RelationEvaluationStatus::Finite;
}

RelationEvaluationResult EvaluateClause(const RelationClause& clause,
    ExplicitProjectionKind kind, double independent) noexcept
{
    FunctionExpression::VariableBindings variables;
    variables.Set(kind == ExplicitProjectionKind::YFromX ?
        FunctionExpression::VariableIdentifier::X :
        FunctionExpression::VariableIdentifier::Y, independent);
    const bool dependentOnLeft = kind == ExplicitProjectionKind::YFromX ?
        IsVariable(clause.left, FunctionExpression::VariableIdentifier::Y) :
        IsVariable(clause.left, FunctionExpression::VariableIdentifier::X);
    const auto evaluated = FunctionExpression::EvaluateExpression(
        dependentOnLeft ? clause.right.ast : clause.left.ast, variables);
    return evaluated.valid ? RelationEvaluationResult{
        RelationEvaluationStatus::Finite, evaluated.value} :
        RelationEvaluationResult{RelationEvaluationStatus::Undefined, 0.0};
}

void AppendLength(std::wostringstream& stream, std::wstring_view value)
{
    stream << value.size() << L'#' << value;
}

template <typename Value>
bool ReadToken(std::wstring_view serialized, std::size_t& position,
    Value& value)
{
    const auto end = serialized.find(L'|', position);
    if (end == std::wstring_view::npos) return false;
    std::wistringstream stream{std::wstring(serialized.substr(position,
        end - position))};
    stream >> value;
    if (!stream || stream.peek() != std::char_traits<wchar_t>::eof())
        return false;
    position = end + 1;
    return true;
}

void WriteInterval(std::wostringstream& stream, const DomainInterval& interval)
{
    stream << (interval.hasLower ? 1 : 0) << L'|'
        << interval.lower << L'|' << (interval.lowerClosed ? 1 : 0) << L'|'
        << (interval.hasUpper ? 1 : 0) << L'|' << interval.upper << L'|'
        << (interval.upperClosed ? 1 : 0) << L'|';
}

bool ReadInterval(std::wstring_view serialized, std::size_t& position,
    DomainInterval& interval)
{
    int hasLower = 0, lowerClosed = 0, hasUpper = 0, upperClosed = 0;
    if (!ReadToken(serialized, position, hasLower) ||
        !ReadToken(serialized, position, interval.lower) ||
        !ReadToken(serialized, position, lowerClosed) ||
        !ReadToken(serialized, position, hasUpper) ||
        !ReadToken(serialized, position, interval.upper) ||
        !ReadToken(serialized, position, upperClosed) ||
        (hasLower != 0 && hasLower != 1) ||
        (lowerClosed != 0 && lowerClosed != 1) ||
        (hasUpper != 0 && hasUpper != 1) ||
        (upperClosed != 0 && upperClosed != 1)) return false;
    interval.hasLower = hasLower != 0;
    interval.lowerClosed = lowerClosed != 0;
    interval.hasUpper = hasUpper != 0;
    interval.upperClosed = upperClosed != 0;
    return true;
}

std::unique_ptr<FunctionExpression::AstNode> ConstantNode(double value)
{
    auto result = std::make_unique<FunctionExpression::AstNode>();
    result->kind = FunctionExpression::AstNode::Kind::Constant;
    result->constant = value;
    return result;
}

std::unique_ptr<FunctionExpression::AstNode> VariableNode(
    FunctionExpression::VariableIdentifier variable)
{
    auto result = std::make_unique<FunctionExpression::AstNode>();
    result->kind = FunctionExpression::AstNode::Kind::Variable;
    result->variable = variable;
    return result;
}

std::unique_ptr<FunctionExpression::AstNode> BinaryNode(
    FunctionExpression::BinaryOperator operation,
    std::unique_ptr<FunctionExpression::AstNode> left,
    std::unique_ptr<FunctionExpression::AstNode> right)
{
    auto result = std::make_unique<FunctionExpression::AstNode>();
    result->kind = FunctionExpression::AstNode::Kind::Binary;
    result->binary = operation;
    result->left = std::move(left);
    result->right = std::move(right);
    return result;
}
}

bool DomainInterval::Contains(double value) const noexcept
{
    if (!std::isfinite(value)) return false;
    if (hasLower && (value < lower || (value == lower && !lowerClosed)))
        return false;
    if (hasUpper && (value > upper || (value == upper && !upperClosed)))
        return false;
    return true;
}

DomainMembership MathematicalDomain::Classify(double value) const noexcept
{
    if (!std::isfinite(value)) return DomainMembership::OutsideDeclaredDomain;
    if (!includedIntervals.empty() && std::none_of(includedIntervals.begin(),
            includedIntervals.end(), [value](const auto& interval)
            { return interval.Contains(value); }))
        return DomainMembership::OutsideDeclaredDomain;
    for (const auto& exclusion : exclusions)
    {
        if ((exclusion.kind == DomainExclusionKind::Point &&
                value == exclusion.point) ||
            (exclusion.kind == DomainExclusionKind::Interval &&
                exclusion.interval.Contains(value)))
            return DomainMembership::ExplicitlyExcluded;
    }
    return DomainMembership::Included;
}

ParseRelationResult ParseMathematicalRelation(std::wstring_view source)
{
    source = Trim(source);
    if (source.empty()) return ParseClause(source, false);
    std::vector<std::wstring_view> parts;
    std::size_t start = 0;
    int depth = 0;
    for (std::size_t index = 0; index <= source.size(); ++index)
    {
        const wchar_t value = index < source.size() ? source[index] : L';';
        if (value == L'(' || value == L'[' || value == L'{') ++depth;
        else if (value == L')' || value == L']' || value == L'}') --depth;
        if ((value == L';' || value == L'\n') && depth == 0)
        {
            const auto part = Trim(source.substr(start, index - start));
            if (!part.empty()) parts.push_back(part);
            start = index + 1;
        }
    }
    if (parts.size() <= 1) return ParseClause(source, false);
    if (parts.size() > kMaximumRelationBranches)
        return {false, {}, RelationParseError::TooManyBranches};

    ParseRelationResult result;
    result.relation.sourceRepresentation.assign(source);
    result.relation.branchSemantics = BranchSemantics::Concurrent;
    bool parametricX = false, parametricY = false;
    for (const auto part : parts)
    {
        auto parsed = ParseClause(part, false);
        if (!parsed.valid || parsed.relation.clauses.size() != 1)
            return parsed;
        auto clause = std::move(parsed.relation.clauses.front());
        const auto projection = ClassifyExplicit(clause);
        using Variable = FunctionExpression::VariableIdentifier;
        const bool lhsX = IsVariable(clause.left, Variable::X);
        const bool rhsX = IsVariable(clause.right, Variable::X);
        const bool lhsY = IsVariable(clause.left, Variable::Y);
        const bool rhsY = IsVariable(clause.right, Variable::Y);
        const auto& expression = lhsX || lhsY ? clause.right : clause.left;
        if (!expression.variables.empty() &&
            UsesOnly(expression, Variable::T))
        {
            parametricX = parametricX || lhsX || rhsX;
            parametricY = parametricY || lhsY || rhsY;
        }
        else if (projection == ExplicitProjectionKind::Unsupported)
        {
            result.error = RelationParseError::UnsupportedStructure;
            return result;
        }
        RelationBranch branch;
        branch.relation = std::move(clause);
        branch.semantics = BranchSemantics::Concurrent;
        result.relation.branches.push_back(std::move(branch));
    }
    result.relation.kind = parametricX && parametricY ?
        RelationKind::Parametric : RelationKind::MultiBranch;
    result.valid = true;
    return result;
}

RelationProjectionContext ResolveRelationProjectionContext(
    const MathematicalRelation& relation) noexcept
{
    using Variable = FunctionExpression::VariableIdentifier;
    RelationProjectionContext context;
    if (relation.kind == RelationKind::Implicit)
    {
        context.kind = RelationProjectionKind::UnsupportedImplicit;
        return context;
    }
    if (relation.kind == RelationKind::Parametric)
    {
        context.kind = RelationProjectionKind::Parametric2D;
        context.independentVariable = Variable::T;
        context.parameterVariable = Variable::T;
        context.axisMapping = RelationAxisMapping::ParameterToCartesianPoint;
        context.pointAnalysisSupported = relation.branches.size() == 2;
        context.derivativeSupported = context.pointAnalysisSupported;
        return context;
    }
    if (relation.kind == RelationKind::MultiBranch)
    {
        ExplicitProjectionKind common = ExplicitProjectionKind::Unsupported;
        for (const auto& branch : relation.branches)
        {
            const auto branchProjection = ClassifyExplicit(branch.relation);
            if (branchProjection == ExplicitProjectionKind::Unsupported ||
                (common != ExplicitProjectionKind::Unsupported &&
                    branchProjection != common))
                return context;
            common = branchProjection;
        }
        if (common == ExplicitProjectionKind::Unsupported) return context;
        context.kind = RelationProjectionKind::MultiBranchExplicit;
        const bool yFromX = common == ExplicitProjectionKind::YFromX;
        context.independentVariable = yFromX ? Variable::X : Variable::Y;
        context.dependentVariable = yFromX ? Variable::Y : Variable::X;
        context.axisMapping = yFromX ?
            RelationAxisMapping::IndependentToCartesianX :
            RelationAxisMapping::IndependentToCartesianY;
        context.pointAnalysisSupported = !relation.branches.empty();
        return context;
    }
    const bool piecewise = relation.kind == RelationKind::Piecewise;
    if (relation.explicitProjection == ExplicitProjectionKind::YFromX)
    {
        context.kind = piecewise ? RelationProjectionKind::PiecewiseYFromX :
            RelationProjectionKind::ExplicitYFromX;
        context.independentVariable = Variable::X;
        context.dependentVariable = Variable::Y;
        context.axisMapping = RelationAxisMapping::IndependentToCartesianX;
    }
    else if (relation.explicitProjection == ExplicitProjectionKind::XFromY)
    {
        context.kind = piecewise ? RelationProjectionKind::PiecewiseXFromY :
            RelationProjectionKind::ExplicitXFromY;
        context.independentVariable = Variable::Y;
        context.dependentVariable = Variable::X;
        context.axisMapping = RelationAxisMapping::IndependentToCartesianY;
    }
    else return context;
    context.scalarAnalysisSupported = true;
    context.pointAnalysisSupported = true;
    context.derivativeSupported = true;
    context.secondDerivativeSupported = true;
    context.integralSupported = true;
    return context;
}

ParseRelationResult BuildPiecewiseMathematicalRelation(
    const PiecewiseFunctionDefinition& definition,
    const FunctionOutputRange& outputRange)
{
    const auto validation = ValidatePiecewiseDefinition(definition, outputRange);
    if (!validation.valid)
        return {false, {}, validation.error ==
            PiecewiseValidationError::OverlappingDomain ?
                RelationParseError::AmbiguousBranches :
                RelationParseError::InvalidDomain, validation.expressionErrorPosition};
    ParseRelationResult result;
    result.relation.kind = RelationKind::Piecewise;
    result.relation.explicitProjection = ExplicitProjectionKind::YFromX;
    result.relation.branchSemantics = BranchSemantics::Exclusive;
    result.relation.sourceRepresentation =
        SerializePiecewiseDefinition(definition);
    for (const auto& legacy : definition.branches)
    {
        if (!legacy.enabled) continue;
        auto parsed = ParseClause(legacy.expression, true);
        if (!parsed.valid || parsed.relation.explicitProjection !=
                ExplicitProjectionKind::YFromX)
            return {false, {}, RelationParseError::InvalidExpression};
        RelationBranch branch;
        branch.relation = std::move(parsed.relation.clauses.front());
        branch.domain.includedIntervals.push_back(FromLegacyDomain(legacy.domain));
        branch.semantics = BranchSemantics::Exclusive;
        result.relation.branches.push_back(std::move(branch));
    }
    result.valid = true;
    return result;
}

ParseRelationResult BuildPolynomialMathematicalRelation(
    const std::vector<double>& coefficients)
{
    if (coefficients.empty() || coefficients.size() > 6 ||
        std::any_of(coefficients.begin(), coefficients.end(),
            [](double value) { return !std::isfinite(value); }))
        return {false, {}, RelationParseError::InvalidExpression};
    ParseRelationResult result;
    result.relation.kind = RelationKind::Explicit;
    result.relation.explicitProjection = ExplicitProjectionKind::YFromX;
    RelationClause clause;
    clause.left.source = L"y";
    clause.left.ast.root = VariableNode(
        FunctionExpression::VariableIdentifier::Y);
    clause.left.variables = {FunctionExpression::VariableIdentifier::Y};

    std::unique_ptr<FunctionExpression::AstNode> polynomial =
        ConstantNode(coefficients.front());
    std::wostringstream source;
    source << std::setprecision(std::numeric_limits<double>::max_digits10)
        << coefficients.front();
    for (std::size_t power = 1; power < coefficients.size(); ++power)
    {
        auto term = BinaryNode(FunctionExpression::BinaryOperator::Multiply,
            ConstantNode(coefficients[power]),
            power == 1 ? VariableNode(FunctionExpression::VariableIdentifier::X) :
                BinaryNode(FunctionExpression::BinaryOperator::Power,
                    VariableNode(FunctionExpression::VariableIdentifier::X),
                    ConstantNode(static_cast<double>(power))));
        polynomial = BinaryNode(FunctionExpression::BinaryOperator::Add,
            std::move(polynomial), std::move(term));
        source << L"+(" << coefficients[power] << L")*x";
        if (power > 1) source << L'^' << power;
    }
    clause.right.source = source.str();
    clause.right.ast.root = std::move(polynomial);
    if (coefficients.size() > 1)
        clause.right.variables = {FunctionExpression::VariableIdentifier::X};
    result.relation.sourceRepresentation = L"y=" + clause.right.source;
    result.relation.clauses.push_back(std::move(clause));
    result.valid = true;
    return result;
}

std::optional<ExplicitFunctionProjection> TryProjectAsExplicitFunction(
    const MathematicalRelation& relation)
{
    if (relation.kind == RelationKind::Explicit && relation.clauses.size() == 1 &&
        relation.explicitProjection != ExplicitProjectionKind::Unsupported)
        return ExplicitFunctionProjection{relation.explicitProjection,
            ProjectionSource(relation.clauses.front(), relation.explicitProjection),
            relation.domain};
    return std::nullopt;
}

RelationEvaluationResult EvaluateExplicitRelation(
    const MathematicalRelation& relation, double independentValue) noexcept
{
    if (!std::isfinite(independentValue))
        return {RelationEvaluationStatus::Undefined};
    if (relation.kind == RelationKind::Explicit && relation.clauses.size() == 1)
    {
        const auto membership = relation.domain.Classify(independentValue);
        if (membership != DomainMembership::Included)
            return {DomainStatus(membership)};
        return EvaluateClause(relation.clauses.front(),
            relation.explicitProjection, independentValue);
    }
    if (relation.kind == RelationKind::Piecewise)
    {
        const RelationBranch* selected = nullptr;
        for (const auto& branch : relation.branches)
        {
            if (!branch.enabled || branch.domain.Classify(independentValue) !=
                    DomainMembership::Included) continue;
            if (selected) return {RelationEvaluationStatus::Ambiguous};
            selected = &branch;
        }
        return selected ? EvaluateClause(selected->relation,
            ExplicitProjectionKind::YFromX, independentValue) :
            RelationEvaluationResult{RelationEvaluationStatus::OutsideDomain};
    }
    return {RelationEvaluationStatus::Unsupported};
}

FunctionExpression::EvaluationResult EvaluateResidual(
    const MathematicalRelation& relation,
    const FunctionExpression::VariableBindings& variables) noexcept
{
    if (relation.clauses.size() != 1)
        return {false, 0.0, FunctionExpression::EvaluationError::NonFiniteResult};
    const auto left = FunctionExpression::EvaluateExpression(
        relation.clauses.front().left.ast, variables);
    if (!left.valid) return left;
    const auto right = FunctionExpression::EvaluateExpression(
        relation.clauses.front().right.ast, variables);
    if (!right.valid) return right;
    const double residual = left.value - right.value;
    return std::isfinite(residual) ? FunctionExpression::EvaluationResult{
        true, residual, FunctionExpression::EvaluationError::None} :
        FunctionExpression::EvaluationResult{false, 0.0,
            FunctionExpression::EvaluationError::NonFiniteResult};
}

std::wstring SerializeMathematicalRelation(const MathematicalRelation& relation)
{
    std::wostringstream stream;
    stream << std::setprecision(std::numeric_limits<double>::max_digits10)
        << L"MR2|" << static_cast<int>(relation.kind) << L'|'
        << (relation.legacyExpressionShorthand ? 1 : 0) << L'|'
        << relation.domain.includedIntervals.size() << L'|';
    for (const auto& interval : relation.domain.includedIntervals)
        WriteInterval(stream, interval);
    stream << relation.domain.exclusions.size() << L'|';
    for (const auto& exclusion : relation.domain.exclusions)
    {
        stream << static_cast<int>(exclusion.kind) << L'|'
            << exclusion.point << L'|';
        WriteInterval(stream, exclusion.interval);
    }
    AppendLength(stream, relation.sourceRepresentation);
    return stream.str();
}

ParseRelationResult DeserializeMathematicalRelation(std::wstring_view serialized)
{
    const bool version2 = serialized.starts_with(L"MR2|");
    if (!version2 && !serialized.starts_with(L"MR1|"))
        return {false, {}, RelationParseError::InvalidSerializedState};
    std::size_t position = 4;
    const auto kindEnd = serialized.find(L'|', position);
    const auto legacyEnd = kindEnd == std::wstring_view::npos ? kindEnd :
        serialized.find(L'|', kindEnd + 1);
    if (kindEnd == std::wstring_view::npos || legacyEnd == std::wstring_view::npos)
        return {false, {}, RelationParseError::InvalidSerializedState};
    int kind = -1, legacy = -1;
    try
    {
        kind = std::stoi(std::wstring(serialized.substr(position,
            kindEnd - position)));
        legacy = std::stoi(std::wstring(serialized.substr(kindEnd + 1,
            legacyEnd - kindEnd - 1)));
    }
    catch (...)
    {
        return {false, {}, RelationParseError::InvalidSerializedState};
    }
    if (kind < 0 || kind > static_cast<int>(RelationKind::Parametric) ||
        (legacy != 0 && legacy != 1))
        return {false, {}, RelationParseError::InvalidSerializedState};
    position = legacyEnd + 1;
    MathematicalDomain domain;
    if (version2)
    {
        std::size_t includedCount = 0;
        if (!ReadToken(serialized, position, includedCount) ||
            includedCount > kMaximumRelationBranches)
            return {false, {}, RelationParseError::InvalidSerializedState};
        domain.includedIntervals.resize(includedCount);
        for (auto& interval : domain.includedIntervals)
            if (!ReadInterval(serialized, position, interval))
                return {false, {}, RelationParseError::InvalidSerializedState};
        std::size_t exclusionCount = 0;
        if (!ReadToken(serialized, position, exclusionCount) ||
            exclusionCount > kMaximumRelationBranches)
            return {false, {}, RelationParseError::InvalidSerializedState};
        domain.exclusions.resize(exclusionCount);
        for (auto& exclusion : domain.exclusions)
        {
            int kindValue = -1;
            if (!ReadToken(serialized, position, kindValue) ||
                !ReadToken(serialized, position, exclusion.point) ||
                !ReadInterval(serialized, position, exclusion.interval) ||
                kindValue < 0 || kindValue > 1)
                return {false, {}, RelationParseError::InvalidSerializedState};
            exclusion.kind = static_cast<DomainExclusionKind>(kindValue);
        }
        if (!ValidDomain(domain))
            return {false, {}, RelationParseError::InvalidSerializedState};
    }
    const auto hash = serialized.find(L'#', position);
    if (hash == std::wstring_view::npos)
        return {false, {}, RelationParseError::InvalidSerializedState};
    std::size_t length = 0;
    try { length = std::stoull(std::wstring(serialized.substr(position,
        hash - position))); }
    catch (...) { return {false, {}, RelationParseError::InvalidSerializedState}; }
    position = hash + 1;
    if (length > 8192 || position + length != serialized.size())
        return {false, {}, RelationParseError::InvalidSerializedState};
    const std::wstring source(serialized.substr(position, length));
    ParseRelationResult parsed;
    if (static_cast<RelationKind>(kind) == RelationKind::Piecewise)
    {
        PiecewiseFunctionDefinition definition;
        FunctionOutputRange range;
        parsed = DeserializePiecewiseDefinition(source, definition) ?
            BuildPiecewiseMathematicalRelation(definition, range) :
            ParseRelationResult{false, {},
                RelationParseError::InvalidSerializedState};
    }
    else parsed = ParseMathematicalRelation(source);
    if (!parsed.valid || parsed.relation.kind != static_cast<RelationKind>(kind))
        return {false, {}, RelationParseError::InvalidSerializedState};
    parsed.relation.legacyExpressionShorthand = legacy != 0;
    parsed.relation.domain = std::move(domain);
    return parsed;
}
}
