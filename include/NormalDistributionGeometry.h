#pragma once

#include "NormalDistribution.h"
#include "PlotArea.h"

#include <array>
#include <vector>

struct NormalDistributionPoint
{
    float x = 0.0f;
    float y = 0.0f;
};

struct NormalDistributionIntervalRegion
{
    int lowerSigma = 0;
    int upperSigma = 0;
    double theoreticalPercentage = 0.0;
    std::vector<NormalDistributionPoint> polygon;
};

struct NormalDistributionGeometry
{
    bool valid = false;
    float baselineY = 0.0f;
    float meanX = 0.0f;
    std::array<float, 7> sigmaBoundaryX{}; // -3 sigma through +3 sigma.
    std::vector<NormalDistributionPoint> curvePoints;
    std::vector<NormalDistributionIntervalRegion> intervalRegions;
};

[[nodiscard]] NormalDistributionGeometry BuildNormalDistributionGeometry(
    const NormalDistributionParameters& parameters,
    const NormalDistributionCurve& curve,
    const PlotArea& plotArea);
