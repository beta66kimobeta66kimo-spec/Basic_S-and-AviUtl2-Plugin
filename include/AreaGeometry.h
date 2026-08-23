#pragma once

#include <vector>

#include "AboveBelowMean.h"
#include "MeanDifferenceArea.h"

struct AreaPoint
{
    float x = 0.0f;
    float y = 0.0f;
};

// A logical region is bounded by its line path (forward) followed by the
// corresponding baseline path (back to the first line point). Renderers own
// clipping and fill policy; this foundation has no host/UI dependency.
struct MeanDifferenceRegion
{
    MeanSide side = MeanSide::Above;
    std::vector<AreaPoint> polygon;
};

// Builds one non-self-intersecting region per contiguous side of the mean.
// points use screen geometry while value remains the source data value.
std::vector<MeanDifferenceRegion> BuildMeanDifferenceRegions(
    const std::vector<MeanValuePoint>& points, float mean, float meanY);

// Sutherland-Hodgman clipping for logical area polygons. Empty is returned
// when no filled area remains inside the rectangle.
std::vector<AreaPoint> ClipAreaPolygonToRect(const std::vector<AreaPoint>& polygon,
    float left, float top, float right, float bottom);

// Future Standard Deviation Band helper: upper runs left-to-right and lower
// returns right-to-left. Both inputs must describe the same X samples.
std::vector<AreaPoint> BuildBandPolygon(const std::vector<AreaPoint>& upper,
    const std::vector<AreaPoint>& lower);
