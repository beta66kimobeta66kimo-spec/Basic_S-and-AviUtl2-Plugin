#pragma once

#include <cstddef>
#include <vector>

#include "AreaGeometry.h"
#include "Color.h"
#include "RegressionGeometry.h"
#include "ResidualStatistics.h"

class Scale;

struct RegressionResidualBandStyle
{
    bool enabled = false;
    Color color = Colors::Blue;
    float opacity = 0.2f;
    bool boundaryLinesEnabled = true;
    float boundaryWidth = 1.0f;
};

struct RegressionResidualBandGeometry
{
    bool valid = false;
    double threshold = 0.0;
    ResidualSpreadResult residualSpread;
    RegressionLineGeometry upperBoundary;
    RegressionLineGeometry lowerBoundary;
    std::vector<AreaPoint> fillPolygon;
};

RegressionResidualBandGeometry BuildRegressionResidualBandGeometry(
    const LinearRegressionResult& regression,
    const ResidualSpreadResult& spread,
    double multiplier,
    double xMinimum,
    double xMaximum,
    float screenXMinimum,
    float screenXMaximum,
    const Scale& yScale,
    const PlotArea& plotArea);

std::vector<bool> BuildRegressionOutlierFlags(
    const RegressionOutlierClassification& classification,
    size_t displayPointCount);

Color ResolveRegressionOutlierPointColor(const Color& existingColor,
    bool highlightEnabled, bool isOutlier, const Color& outlierColor) noexcept;
