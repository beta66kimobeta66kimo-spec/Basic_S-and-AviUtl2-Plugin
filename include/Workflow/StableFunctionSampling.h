#pragma once

#include "CrossVisualTransitionRuntime.h"

#include <cstddef>
#include <optional>
#include <vector>

namespace Workflow
{
inline constexpr std::size_t kStableFunctionTransitionSampleCount = 192;

enum class StableFunctionCurveOrdering
{
    CartesianX,
    CartesianY,
    OrderedPath
};

// Builds an ordered, x-parameterized u-grid. Input is normalized canonical
// Function geometry, not a frame-dependent transition result.
[[nodiscard]] std::optional<std::vector<TransitionPoint2D>>
BuildStableFunctionTransitionSamples(
    const std::vector<TransitionPoint2D>& orderedNormalizedCurve,
    std::size_t sampleCount = kStableFunctionTransitionSampleCount) noexcept;

// Relation-aware variant. The mathematical layer has already resolved the
// Cartesian curve and supplies its canonical ordering; this helper only
// creates a deterministic bounded visual sample.
[[nodiscard]] std::optional<std::vector<TransitionPoint2D>>
BuildStableFunctionTransitionSamples(
    const std::vector<TransitionPoint2D>& orderedNormalizedCurve,
    StableFunctionCurveOrdering ordering,
    std::size_t sampleCount = kStableFunctionTransitionSampleCount) noexcept;
}
