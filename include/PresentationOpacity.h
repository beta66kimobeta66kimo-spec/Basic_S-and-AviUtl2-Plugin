#pragma once

#include <algorithm>
#include <cmath>

inline double ComposePresentationOpacity(double localPercent,
    double globalAlpha) noexcept
{
    if (!std::isfinite(localPercent) || !std::isfinite(globalAlpha))
        return 0.0;
    return (std::clamp)(localPercent, 0.0, 100.0) *
        (std::clamp)(globalAlpha, 0.0, 1.0);
}

inline double ComposePresentationOpacity(double localPercent,
    double overridePercent, double globalAlpha) noexcept
{
    if (!std::isfinite(overridePercent)) return 0.0;
    return ComposePresentationOpacity(localPercent, globalAlpha) *
        ((std::clamp)(overridePercent, 0.0, 100.0) / 100.0);
}
