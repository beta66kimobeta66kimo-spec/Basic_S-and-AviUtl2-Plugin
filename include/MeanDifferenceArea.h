#pragma once

#include <cmath>

#include "ColorRule.h"

struct MeanDifferenceAreaStyle
{
    bool enabled = false;
    float opacity = 0.30f;
};

// Formal Line-area policy.  The LineChart receives this state only for the
// Line branch; the predicate keeps the shared color-mode contract explicit.
inline bool ShouldEnableMeanDifferenceAreaFill(bool requested, bool aboveBelowEnabled,
    ColorRules::ColorMode colorMode, bool hasFiniteMean)
{
    return requested && aboveBelowEnabled && colorMode == ColorRules::ColorMode::Unified && hasFiniteMean;
}

inline bool CanDrawMeanDifferenceArea(const MeanDifferenceAreaStyle& style)
{
    return style.enabled && std::isfinite(style.opacity) && style.opacity > 0.0f;
}
