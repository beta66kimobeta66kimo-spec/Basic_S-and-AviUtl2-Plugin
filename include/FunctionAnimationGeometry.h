#pragma once

#include "Animation/AnimationTypes.h"
#include "FunctionSampling.h"

// Builds the visible relation geometry for the current animation frame.
// Segment boundaries are structural: this helper never joins disconnected
// segments and never reinterprets mathematical syntax or axis semantics.
[[nodiscard]] FunctionSampling::FunctionCurveGeometry
BuildAnimatedFunctionCurveGeometry(
    const FunctionSampling::FunctionCurveGeometry& geometry,
    const Animation::RenderState& state);
