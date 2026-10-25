#pragma once

#include <algorithm>
#include <cmath>

struct BoxPlotRevealState
{
    float box = 1.0f;
    float median = 1.0f;
    float whiskers = 1.0f;
};

// Presentation-only staged reveal. Statistics and final geometry remain
// immutable: the box establishes the interval, then the median, then the
// whiskers/caps. Fade continues to use the shared global alpha path.
[[nodiscard]] inline BoxPlotRevealState BuildBoxPlotRevealState(
    float progress, bool staged) noexcept
{
    if (!staged) return {};
    const float value = (std::clamp)(
        std::isfinite(progress) ? progress : 0.0f, 0.0f, 1.0f);
    const auto stage = [value](float begin, float end)
    {
        return (std::clamp)((value - begin) / (end - begin), 0.0f, 1.0f);
    };
    return {stage(0.0f, 0.45f), stage(0.35f, 0.70f),
        stage(0.55f, 1.0f)};
}
