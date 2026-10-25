#include "Workflow/GeneratedVisual.h"

#include <cmath>

namespace Workflow
{
bool RequiresSecondVisual(GeneratedVisualKind kind) noexcept
{
    return kind != GeneratedVisualKind::IntegralAnimation;
}

GeneratedVisualKind GeneratedKindFor(TransitionMode mode) noexcept
{
    switch (mode)
    {
    case TransitionMode::TangentMotion:
        return GeneratedVisualKind::TangentMotion;
    case TransitionMode::Synchronized:
        return GeneratedVisualKind::Synchronized;
    case TransitionMode::IntegralAnimation:
        return GeneratedVisualKind::IntegralAnimation;
    case TransitionMode::ChartTransition:
        return GeneratedVisualKind::ChartTransition;
    case TransitionMode::FunctionChartTransition:
        return GeneratedVisualKind::FunctionChartTransition;
    case TransitionMode::FunctionTransition:
    default:
        return GeneratedVisualKind::FunctionMorph;
    }
}

bool GeneratedVisualResult::IsValid() const noexcept
{
    if (mathematicalGeometry)
        return mathematicalGeometry->valid &&
            std::isfinite(progress) && std::isfinite(easedProgress);
    if (!producerNodeId.IsValid() || !inputA.IsValid() ||
        !std::isfinite(progress) || progress < 0.0 || progress > 1.0 ||
        !std::isfinite(easedProgress) || easedProgress < 0.0 ||
        easedProgress > 1.0 || !std::isfinite(pointStart) ||
        !std::isfinite(pointEnd) || !std::isfinite(integralStart) ||
        !std::isfinite(integralEnd) ||
        !ValidateTransitionMotionSettings(motion))
        return false;
    if (universalTransition && !universalTransition->IsValid()) return false;
    if (motionPlan && !motionPlan->IsValid()) return false;
    return !RequiresSecondVisual(kind) ||
        (inputB && inputB->IsValid());
}

FunctionGeneratedSemantic EvaluateFunctionGeneratedSemantic(
    const GeneratedVisualResult& generated) noexcept
{
    FunctionGeneratedSemantic result;
    if (!generated.IsValid() || !std::isfinite(generated.easedProgress))
        return result;
    result.easedProgress = generated.easedProgress;
    result.morphFunction = generated.kind == GeneratedVisualKind::FunctionMorph ||
        generated.kind == GeneratedVisualKind::Synchronized;
    result.showPointAndTangent =
        generated.kind == GeneratedVisualKind::TangentMotion ||
        generated.kind == GeneratedVisualKind::Synchronized;
    result.showIntegral =
        generated.kind == GeneratedVisualKind::IntegralAnimation;
    result.pointX = generated.pointStart +
        (generated.pointEnd - generated.pointStart) * result.easedProgress;
    result.integralA = generated.integralStart;
    result.integralB = generated.integralStart +
        (generated.integralEnd - generated.integralStart) *
            result.easedProgress;
    result.valid = std::isfinite(result.pointX) &&
        std::isfinite(result.integralA) && std::isfinite(result.integralB);
    return result;
}
}
