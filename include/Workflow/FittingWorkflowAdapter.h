#pragma once

#include "CurveLayer.h"
#include "MathematicalRelation.h"

#include <optional>
#include <utility>

namespace Workflow
{
// Bounded PR #71 bridge between the existing fitting engine and a future
// Analysis/Model Producer node. It intentionally defines no graph port or
// persistence schema; those require an explicit product-level typed-port
// decision rather than treating a fitted curve as a Function or Style value.
enum class FittingAdapterStatus
{
    Ready,
    InvalidInput,
    UnsupportedModel
};

struct FittingInput
{
    DataModel::DataSeries displaySeries;
    CurveRequest request;
};

struct FittedModelResult
{
    FittingAdapterStatus status = FittingAdapterStatus::InvalidInput;
    CurveResult curve;

    [[nodiscard]] bool IsReady() const noexcept
    {
        return status == FittingAdapterStatus::Ready && curve.valid;
    }
};

enum class FittedRelationStatus
{
    Ready,
    InvalidModel,
    NonAlgebraicModel
};

struct FittedRelationResult
{
    FittedRelationStatus status = FittedRelationStatus::InvalidModel;
    std::optional<Mathematics::MathematicalRelation> relation;
    CurveModelMetadata metadata;
};

[[nodiscard]] inline FittedModelResult EvaluateFitting(
    const FittingInput& input)
{
    if (input.request.source == CurveSourceKind::Function ||
        input.request.model == CurveModelKind::None)
        return {FittingAdapterStatus::UnsupportedModel, {}};
    CurveResult curve = BuildCurveLayer(input.displaySeries, input.request);
    if (!curve.valid)
        return {FittingAdapterStatus::InvalidInput, {}};
    return {FittingAdapterStatus::Ready, std::move(curve)};
}

[[nodiscard]] inline FittedRelationResult ProjectFittedModelToRelation(
    const FittedModelResult& fitted)
{
    if (!fitted.IsReady()) return {};
    if (fitted.curve.model == CurveModelKind::MovingAverage)
        return {FittedRelationStatus::NonAlgebraicModel, std::nullopt,
            fitted.curve.metadata};
    if (fitted.curve.model != CurveModelKind::Linear &&
        fitted.curve.model != CurveModelKind::Polynomial)
        return {};
    auto relation = Mathematics::BuildPolynomialMathematicalRelation(
        fitted.curve.metadata.coefficients);
    if (!relation.valid) return {};
    return {FittedRelationStatus::Ready,
        std::move(relation.relation), fitted.curve.metadata};
}
}
