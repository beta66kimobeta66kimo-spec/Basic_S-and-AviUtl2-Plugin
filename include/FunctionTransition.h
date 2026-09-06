#pragma once

#include "AnalysisAnimation.h"
#include "FunctionAnalysis.h"

#include <optional>
#include <vector>

struct FunctionTransitionSample
{
    double x = 0.0;
    double y = 0.0;
};

struct FunctionTransitionFrame
{
    bool valid = false;
    double progress = 0.0;
    double domainMinimum = 0.0;
    double domainMaximum = 0.0;
    std::vector<FunctionTransitionSample> samples;
    MathematicalAnalysisResult analysis;
};

// Numerical evaluator-level blend. It never interpolates expression syntax or
// AST nodes. Both functions must share the same finite domain.
[[nodiscard]] FunctionTransitionFrame EvaluateFunctionTransitionFrame(
    const EvaluableFunction& first, const EvaluableFunction& second,
    NormalizedProgress progress, int easing,
    const MathematicalAnalysisState& analysis,
    std::size_t sampleCount = 257) noexcept;
