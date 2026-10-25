#pragma once

#include "CrossVisualTransitionRuntime.h"
#include "TransitionMotionGrammar.h"
#include "TransitionPresentation.h"

namespace Workflow
{
// Immutable appearance pass. Geometry strategy/correspondence remains owned
// by CrossVisualTransitionRuntime; unsupported strategies return the base
// frame unchanged (explicit Standard fallback).
[[nodiscard]] CrossVisualTransitionFrame ApplyTransitionAppearance(
    const CrossVisualTransitionFrame& base,
    const UniversalVisualTransitionPlan& plan,
    const TransitionAppearanceSettings& settings);

[[nodiscard]] CrossVisualTransitionFrame EvaluatePresentedTransition(
    const UniversalVisualTransitionPlan& plan,
    const TransitionGeometryInput& source,
    const TransitionGeometryInput& target, double easedProgress,
    TransitionStrategySelection strategySelection,
    const TransitionAppearanceSettings& appearance);

[[nodiscard]] CrossVisualTransitionFrame EvaluatePresentedTransition(
    const UniversalVisualTransitionPlan& plan,
    const TransitionGeometryInput& source,
    const TransitionGeometryInput& target, double easedProgress,
    TransitionStrategySelection strategySelection,
    const TransitionAppearanceSettings& appearance,
    const TransitionMotionSettings& motion);

[[nodiscard]] CrossVisualTransitionFrame EvaluatePresentedTransition(
    const UniversalVisualTransitionPlan& plan,
    const TransitionGeometryInput& source,
    const TransitionGeometryInput& target, double easedProgress,
    TransitionStrategySelection strategySelection,
    const TransitionAppearanceSettings& appearance,
    const MotionPlan& motionPlan);
}
