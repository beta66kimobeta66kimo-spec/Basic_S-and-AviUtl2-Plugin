#pragma once

#include <algorithm>
#include <cmath>

#include "Color.h"
#include "LineStyle.h"
#include "ReferenceLine.h"

struct ResidualLineStyle
{
    bool enabled = false;
    Color color = Colors::Black;
    float width = 1.0f;
    float opacity = 0.7f;
    ReferenceLineStyle style = ReferenceLineStyle::Dashed;
};

// Regression and residual toggles are intentionally independent Host fields,
// but residuals require the shared regression model to be enabled and valid.
constexpr bool ShouldEnableResidualLines(
    bool regressionEnabled,
    bool residualLinesEnabled,
    bool regressionValid)
{
    return regressionEnabled && residualLinesEnabled && regressionValid;
}

inline float NormalizeResidualLineOpacity(double percent)
{
    if (!std::isfinite(percent)) return 0.0f;
    return static_cast<float>((std::clamp)(percent, 0.0, 100.0) / 100.0);
}

// Keep the runtime renderer mapping explicit too; ReferenceLineStyle is not
// treated as an ordinal alias for LineStyle.
constexpr LineStyle ResidualRendererLineStyle(ReferenceLineStyle value)
{
    switch (value)
    {
    case ReferenceLineStyle::Dashed: return LineStyle::Dashed;
    case ReferenceLineStyle::Dotted: return LineStyle::Dotted;
    case ReferenceLineStyle::Solid:
    default: return LineStyle::Solid;
    }
}
