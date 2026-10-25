#pragma once

#include "FunctionRuntime.h"
#include "Workflow/CrossVisualTransitionRuntime.h"

#include <cstdint>
#include <optional>

namespace Workflow
{
enum class FunctionTransitionGeometryStatus
{
    Ready,
    RuntimeUnavailable,
    UnsupportedProjection,
    SegmentedTopology,
    InvalidGeometry
};

struct FunctionTransitionGeometryResult
{
    FunctionTransitionGeometryStatus status =
        FunctionTransitionGeometryStatus::RuntimeUnavailable;
    std::optional<TransitionGeometryInput> geometry;

    [[nodiscard]] bool IsReady() const noexcept
    {
        return status == FunctionTransitionGeometryStatus::Ready &&
            geometry.has_value();
    }
};

// Adapts the immutable resolved relation visual to the current single-curve
// universal-transition capability. Segmented and multi-component visuals
// fail closed rather than being flattened or silently truncated.
[[nodiscard]] FunctionTransitionGeometryResult
BuildFunctionTransitionGeometry(const FunctionRuntimeResult& runtime,
    std::uint32_t color);
}
