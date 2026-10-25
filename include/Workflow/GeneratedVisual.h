#pragma once

#include "TransitionState.h"
#include "UniversalVisualTransition.h"
#include "MathematicalAnimation.h"

#include <optional>

namespace Workflow
{
enum class GeneratedVisualKind
{
    FunctionMorph,
    TangentMotion,
    Synchronized,
    IntegralAnimation,
    ChartTransition,
    FunctionChartTransition
};

// Immutable editor-runtime evaluation descriptor. It references existing
// canonical visual resources; it never owns or mutates a second visual state.
// Preview and explicit Formal projection consume this through the same
// caller-supplied TemporalEvaluationContext.
struct GeneratedVisualResult
{
    NodeId producerNodeId;
    GeneratedVisualKind kind = GeneratedVisualKind::FunctionMorph;
    NodeId inputA;
    std::optional<NodeId> inputB;
    double progress = 0.0;
    double easedProgress = 0.0;
    double pointStart = 0.0;
    double pointEnd = 1.0;
    double integralStart = 0.0;
    double integralEnd = 1.0;
    // Capability-resolved geometry/correspondence metadata. Existing
    // Function and Chart renderers remain the execution authorities.
    std::optional<UniversalVisualTransitionPlan> universalTransition;
    std::optional<MotionPlan> motionPlan;
    TransitionStrategySelection strategySelection =
        TransitionStrategySelection::Automatic;
    TransitionAppearanceSettings appearance;
    TransitionMotionSettings motion;
    std::optional<Mathematics::EvaluatedMathematicalGeometry>
        mathematicalGeometry;

    [[nodiscard]] bool IsValid() const noexcept;
};

struct FunctionGeneratedSemantic
{
    bool valid = false;
    bool morphFunction = false;
    bool showPointAndTangent = false;
    bool showIntegral = false;
    double easedProgress = 0.0;
    double pointX = 0.0;
    double integralA = 0.0;
    double integralB = 0.0;
};

// Pure mathematical semantic authority used before either Preview or Formal
// coordinate mapping. Pixel geometry is intentionally absent.
[[nodiscard]] FunctionGeneratedSemantic EvaluateFunctionGeneratedSemantic(
    const GeneratedVisualResult& generated) noexcept;

[[nodiscard]] bool RequiresSecondVisual(GeneratedVisualKind kind) noexcept;
[[nodiscard]] GeneratedVisualKind GeneratedKindFor(TransitionMode mode) noexcept;
}
