#pragma once

#include "PlotArea.h"
#include "Statistics.h"

class Scale;

// Logical regression endpoints and their final clipped plot coordinates.
// Statistics remain renderer-independent; this structure is reusable by the
// Formal renderer and the future Gate C Preview.
struct RegressionLineGeometry
{
    bool valid = false;
    double logicalX0 = 0.0;
    double logicalY0 = 0.0;
    double logicalX1 = 0.0;
    double logicalY1 = 0.0;
    float x0 = 0.0f;
    float y0 = 0.0f;
    float x1 = 0.0f;
    float y1 = 0.0f;
};

// xMinimum/xMaximum select the finite observed/visible Scatter domain.  Their
// screen endpoints must come from Scatter's existing XPlotLayout authority;
// Y is mapped with the existing Scale and the final segment is clipped to the
// plot rectangle.
RegressionLineGeometry BuildRegressionLineGeometry(
    const LinearRegressionResult& regression,
    double xMinimum,
    double xMaximum,
    float screenXMinimum,
    float screenXMaximum,
    const Scale& yScale,
    const PlotArea& plotArea) noexcept;
