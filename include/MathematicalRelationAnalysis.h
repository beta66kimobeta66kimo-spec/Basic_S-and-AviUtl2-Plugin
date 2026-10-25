#pragma once

#include "MathematicalRelation.h"

#include <optional>
#include <vector>

namespace Mathematics
{
enum class ExtendedRealKind
{
    Finite,
    PositiveInfinity,
    NegativeInfinity,
    DoesNotExist,
    Undefined,
    Indeterminate,
    Unsupported
};

struct ExtendedRealResult
{
    ExtendedRealKind kind = ExtendedRealKind::Unsupported;
    double value = 0.0;

    [[nodiscard]] static ExtendedRealResult Finite(double value) noexcept
    {
        return {ExtendedRealKind::Finite, value};
    }
};

enum class ContinuityClassification
{
    Continuous,
    Removable,
    Jump,
    Infinite,
    Undefined,
    Unclassified
};

enum class DerivativeKind
{
    Finite,
    PositiveInfinity,
    NegativeInfinity,
    DoesNotExist,
    Undefined,
    Unavailable
};

struct DerivativeResult
{
    DerivativeKind kind = DerivativeKind::Unavailable;
    double value = 0.0;
};

enum class TangentKind { None, Ordinary, Horizontal, Vertical, OneSided };

struct RelationTangentResult
{
    TangentKind kind = TangentKind::None;
    double pointX = 0.0;
    double pointY = 0.0;
    double slope = 0.0;
    double directionX = 0.0;
    double directionY = 0.0;
    bool oneSided = false;
};

enum class IntegralResultKind
{
    Finite,
    Divergent,
    PositiveInfinity,
    NegativeInfinity,
    Undefined,
    DoesNotExist,
    Unsupported,
    Indeterminate
};

struct IntegralResult
{
    IntegralResultKind kind = IntegralResultKind::Unsupported;
    double value = 0.0;
};

struct RelationPointAnalysis
{
    RelationProjectionContext projection;
    DomainMembership domainMembership = DomainMembership::UndefinedExpression;
    bool pointDefined = false;
    double independentValue = 0.0;
    double pointX = 0.0;
    double pointY = 0.0;
    ExtendedRealResult functionValue;
    ExtendedRealResult leftLimit;
    ExtendedRealResult rightLimit;
    ContinuityClassification continuity =
        ContinuityClassification::Unclassified;
    DerivativeResult leftDerivative;
    DerivativeResult rightDerivative;
    DerivativeResult derivative;
    DerivativeResult secondDerivative;
    DerivativeResult parametricDx;
    DerivativeResult parametricDy;
    RelationTangentResult tangent;
    std::vector<double> branchValues;
};

[[nodiscard]] RelationPointAnalysis AnalyzeRelationPoint(
    const MathematicalRelation& relation, double x,
    double domainMinimum, double domainMaximum) noexcept;
[[nodiscard]] IntegralResult IntegrateMathematicalRelation(
    const MathematicalRelation& relation, double a, double b);
}
