#pragma once

#include "Animation/AnimationTypes.h"
#include "TransitionPresentation.h"
#include "TransitionMotionGrammar.h"
#include "WorkflowIdentity.h"
#include "MathematicalAnimation.h"

#include <algorithm>
#include <cstdint>

namespace Workflow
{
struct TransitionNodeState
{
    NodeId nodeId;
    TransitionMode mode = TransitionMode::TangentMotion;
    double previewProgress = 0.0;
    Animation::AnimationCurve easing = Animation::AnimationCurve::Linear;
    double pointStart = 0.0;
    double pointEnd = 1.0;
    double integralUpperStart = 0.0;
    double integralUpperEnd = 1.0;
    double previewDurationSeconds = 3.0;
    TransitionStrategySelection strategySelection =
        TransitionStrategySelection::Automatic;
    TransitionAppearanceSettings appearance;
    TransitionMotionSettings motion;
    Mathematics::MathematicalAnimationConfiguration mathematicalAnimation;
    std::uint64_t revision = 0;
};

struct TransitionInputRequirements
{
    bool valid = false;
    bool visualA = false;
    bool visualB = false;
    bool relationA = false;
    bool relationB = false;
    bool matrix = false;
};

[[nodiscard]] inline TransitionInputRequirements RequiredInputsForTransitionMode(
    const TransitionNodeState& state) noexcept
{
    using Mathematics::MathematicalAnimationMode;
    switch (state.mathematicalAnimation.mode)
    {
    case MathematicalAnimationMode::None:
        return {true, true, true, false, false, false};
    case MathematicalAnimationMode::FormulaConstruction:
        return {true, false, false, true, false, false};
    case MathematicalAnimationMode::FormulaTransition:
        return {true, false, false, true, true, false};
    case MathematicalAnimationMode::MatrixConstruction:
        return {true, false, false, false, false, true};
    case MathematicalAnimationMode::LinearTransformation:
        return {true, false, false, false, false,
            state.mathematicalAnimation.linearTransformation.source ==
                Mathematics::MatrixTransformationSource::ConnectedMatrix};
    case MathematicalAnimationMode::MatrixTransformationSequence:
    {
        const auto& steps = state.mathematicalAnimation.
            matrixTransformationSequence.steps;
        const auto connected = std::count_if(steps.begin(), steps.end(),
            [](const auto& step) {
                return step.enabled && step.operation.source ==
                    Mathematics::MatrixTransformationSource::ConnectedMatrix;
            });
        return {connected <= 1, false, false, false, false, connected == 1};
    }
    case MathematicalAnimationMode::MatrixCalculationSequence:
        return {Mathematics::ValidateMatrixCalculationSequence(
            state.mathematicalAnimation.matrixCalculationSequence),
            false, false, false, false, false};
    }
    return {};
}
}
