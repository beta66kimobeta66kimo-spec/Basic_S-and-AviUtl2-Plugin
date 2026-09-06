#pragma once

#include "Animation/AnimationTypes.h"
#include "TransitionPresentation.h"
#include "WorkflowIdentity.h"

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
    std::uint64_t revision = 0;
};
}
