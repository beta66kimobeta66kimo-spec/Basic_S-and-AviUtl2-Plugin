#pragma once

#include <algorithm>
#include <cmath>
#include <vector>

#include "AreaGeometry.h"
#include "Color.h"
#include "LineStyle.h"
#include "PlotArea.h"
#include "ReferenceLine.h"
#include "Scale.h"
#include "StatisticalInterval.h"

struct StandardDeviationBandStyle
{
    bool enabled = false;
    Color fillColor = Colors::FromInt(0x6C8EBF);
    float opacity = 0.3f;
    bool boundaryLinesEnabled = false;
    Color boundaryColor = Colors::FromInt(0x6C8EBF);
    float boundaryWidth = 1.0f;
    ReferenceLineStyle boundaryStyle = ReferenceLineStyle::Dashed;
};

struct StandardDeviationBandGeometry
{
    bool valid = false;
    float left = 0.0f;
    float right = 0.0f;
    float upperY = 0.0f;
    float lowerY = 0.0f;
    bool upperBoundaryVisible = false;
    bool lowerBoundaryVisible = false;
    std::vector<AreaPoint> fillPolygon;
};

// Maps one logical statistical interval through the Line Chart's existing Y
// scale and clips it to the plot.  A valid zero-height interval intentionally
// has no fill polygon, while its coincident boundary remains representable.
StandardDeviationBandGeometry BuildStandardDeviationBandGeometry(
    const StatisticalInterval& interval,
    float firstX,
    float lastX,
    const Scale& scale,
    const PlotArea& plotArea);

// Shared chart-applicability contract for the formal Line-only feature and
// the Custom Preview.  Other chart types must not retain this overlay.
constexpr bool IsStandardDeviationBandApplicableToChart(int chartType)
{
    return chartType == 1;
}

inline bool ShouldDrawStandardDeviationBandFill(
    const StandardDeviationBandStyle& style,
    bool intervalValid,
    bool hasDataDomain)
{
    return style.enabled && intervalValid && hasDataDomain &&
        std::isfinite(style.opacity) && style.opacity > 0.0f;
}

constexpr bool ShouldDrawStandardDeviationBandBoundaries(
    const StandardDeviationBandStyle& style,
    bool intervalValid,
    bool hasDataDomain)
{
    return style.enabled && style.boundaryLinesEnabled && intervalValid && hasDataDomain;
}

constexpr bool ShouldEnableStandardDeviationBand(
    bool enabled,
    bool statisticsValid,
    bool intervalValid)
{
    return enabled && statisticsValid && intervalValid;
}

inline float NormalizeStandardDeviationBandOpacity(double percent)
{
    if (!std::isfinite(percent)) return 0.0f;
    return static_cast<float>((std::clamp)(percent, 0.0, 100.0) / 100.0);
}

constexpr LineStyle StandardDeviationBoundaryLineStyle(ReferenceLineStyle value)
{
    switch (value)
    {
    case ReferenceLineStyle::Dashed: return LineStyle::Dashed;
    case ReferenceLineStyle::Dotted: return LineStyle::Dotted;
    case ReferenceLineStyle::Solid:
    default: return LineStyle::Solid;
    }
}
