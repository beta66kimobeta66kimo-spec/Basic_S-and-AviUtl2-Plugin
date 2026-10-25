#pragma once

#include "FunctionExpression.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

struct PiecewiseFunctionDefinition;
struct FunctionOutputRange;

namespace Mathematics
{
enum class RelationKind
{
    Explicit,
    Piecewise,
    MultiBranch,
    Implicit,
    Parametric
};

enum class RelationOperator { Equal };
enum class BranchSemantics { Exclusive, Concurrent };
enum class ExplicitProjectionKind { YFromX, XFromY, Unsupported };

enum class RelationProjectionKind
{
    ExplicitYFromX,
    ExplicitXFromY,
    PiecewiseYFromX,
    PiecewiseXFromY,
    Parametric2D,
    MultiBranchExplicit,
    UnsupportedImplicit,
    Unsupported
};

enum class RelationAxisMapping
{
    IndependentToCartesianX,
    IndependentToCartesianY,
    ParameterToCartesianPoint,
    Unsupported
};

struct RelationProjectionContext
{
    RelationProjectionKind kind = RelationProjectionKind::Unsupported;
    FunctionExpression::VariableIdentifier independentVariable =
        FunctionExpression::VariableIdentifier::X;
    FunctionExpression::VariableIdentifier dependentVariable =
        FunctionExpression::VariableIdentifier::Y;
    std::optional<FunctionExpression::VariableIdentifier> parameterVariable;
    RelationAxisMapping axisMapping = RelationAxisMapping::Unsupported;
    bool scalarAnalysisSupported = false;
    bool pointAnalysisSupported = false;
    bool derivativeSupported = false;
    bool secondDerivativeSupported = false;
    bool integralSupported = false;
};

enum class DomainMembership
{
    Included,
    OutsideDeclaredDomain,
    ExplicitlyExcluded,
    UndefinedExpression
};

struct DomainInterval
{
    bool hasLower = false;
    double lower = 0.0;
    bool lowerClosed = false;
    bool hasUpper = false;
    double upper = 0.0;
    bool upperClosed = false;

    [[nodiscard]] bool Contains(double value) const noexcept;
};

enum class DomainExclusionKind { Point, Interval };

struct DomainExclusion
{
    DomainExclusionKind kind = DomainExclusionKind::Point;
    double point = 0.0;
    DomainInterval interval;
};

struct MathematicalDomain
{
    // Empty includedIntervals means all finite real values.
    std::vector<DomainInterval> includedIntervals;
    std::vector<DomainExclusion> exclusions;

    [[nodiscard]] DomainMembership Classify(double value) const noexcept;
};

struct RelationExpression
{
    std::wstring source;
    FunctionExpression::ExpressionAst ast;
    std::vector<FunctionExpression::VariableIdentifier> variables;
};

struct RelationClause
{
    RelationExpression left;
    RelationOperator operation = RelationOperator::Equal;
    RelationExpression right;
};

struct RelationBranch
{
    RelationClause relation;
    MathematicalDomain domain;
    BranchSemantics semantics = BranchSemantics::Exclusive;
    bool enabled = true;
};

struct MathematicalRelation
{
    std::uint32_t schemaVersion = 1;
    RelationKind kind = RelationKind::Explicit;
    ExplicitProjectionKind explicitProjection =
        ExplicitProjectionKind::Unsupported;
    BranchSemantics branchSemantics = BranchSemantics::Exclusive;
    std::wstring sourceRepresentation;
    bool legacyExpressionShorthand = false;
    MathematicalDomain domain;
    std::vector<RelationClause> clauses;
    std::vector<RelationBranch> branches;
};

enum class RelationParseError
{
    None,
    Empty,
    InvalidExpression,
    MultipleRelationOperators,
    UnsupportedStructure,
    TooManyBranches,
    InvalidDomain,
    AmbiguousBranches,
    InvalidSerializedState
};

struct ParseRelationResult
{
    bool valid = false;
    MathematicalRelation relation;
    RelationParseError error = RelationParseError::None;
    std::size_t errorPosition = 0;
};

struct ExplicitFunctionProjection
{
    ExplicitProjectionKind kind = ExplicitProjectionKind::Unsupported;
    std::wstring expression;
    MathematicalDomain domain;
};

enum class RelationEvaluationStatus
{
    Finite,
    OutsideDomain,
    Excluded,
    Undefined,
    Ambiguous,
    Unsupported
};

struct RelationEvaluationResult
{
    RelationEvaluationStatus status = RelationEvaluationStatus::Unsupported;
    double value = 0.0;
};

inline constexpr std::size_t kMaximumRelationBranches = 16;

[[nodiscard]] ParseRelationResult ParseMathematicalRelation(
    std::wstring_view source);
[[nodiscard]] RelationProjectionContext ResolveRelationProjectionContext(
    const MathematicalRelation& relation) noexcept;
[[nodiscard]] ParseRelationResult BuildPiecewiseMathematicalRelation(
    const PiecewiseFunctionDefinition& definition,
    const FunctionOutputRange& outputRange);
[[nodiscard]] ParseRelationResult BuildPolynomialMathematicalRelation(
    const std::vector<double>& coefficients);
[[nodiscard]] std::optional<ExplicitFunctionProjection>
TryProjectAsExplicitFunction(const MathematicalRelation& relation);
[[nodiscard]] RelationEvaluationResult EvaluateExplicitRelation(
    const MathematicalRelation& relation, double independentValue) noexcept;
[[nodiscard]] FunctionExpression::EvaluationResult EvaluateResidual(
    const MathematicalRelation& relation,
    const FunctionExpression::VariableBindings& variables) noexcept;

// Stable, bounded source serialization. No raw C++ object representation is
// persisted; deserialization reparses the shared expression AST authority.
[[nodiscard]] std::wstring SerializeMathematicalRelation(
    const MathematicalRelation& relation);
[[nodiscard]] ParseRelationResult DeserializeMathematicalRelation(
    std::wstring_view serialized);
}
