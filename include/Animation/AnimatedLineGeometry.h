#pragma once

#include <vector>

#include "AnimationTypes.h"

namespace Animation
{
    struct AnimatedLinePoint
    {
        float x = 0.0f;
        float y = 0.0f;
        float value = 0.0f;
    };

    struct AnimatedLineDomain
    {
        bool valid = false;
        float left = 0.0f;
        float right = 0.0f;
    };

    // Gate A remains geometry-only: this helper decides the currently visible
    // Directional Sweep, Center Expand, or vertical Grow path. Grow transforms
    // both screen Y and logical value so line coloring and area crossing share
    // the same final animated geometry.
    std::vector<AnimatedLinePoint> BuildAnimatedLineGeometry(
        const std::vector<AnimatedLinePoint>& source,
        const RenderState& renderState,
        float revealLeft,
        float revealRight,
        float growBaselineY = 0.0f,
        float growBaselineValue = 0.0f);

    // Shared Formal/Preview authority for the horizontal extent occupied by
    // the final animated Line path. Collapsed reveal geometry has no drawable
    // band; Grow/Fade naturally retain the full Line domain.
    AnimatedLineDomain ResolveAnimatedLineDomain(
        const std::vector<AnimatedLinePoint>& points);
}
