#pragma once

#include "FunctionSampling.h"

#include <vector>

enum class FunctionViewportMode
{
    AutoCombined = 0,
    DataOnly = 1,
    FunctionOnly = 2,
    Manual = 3
};

struct FunctionViewportSettings
{
    FunctionViewportMode mode = FunctionViewportMode::AutoCombined;
    double manualMinimum = -10.0;
    double manualMaximum = 10.0;
};

struct FunctionViewportDomain
{
    bool valid = false;
    double minimum = 0.0;
    double maximum = 1.0;
};

bool IsValidFunctionViewportSettings(const FunctionViewportSettings& settings) noexcept;
FunctionViewportDomain BuildFunctionViewportDomain(
    const std::vector<double>& displayDataY,
    const FunctionSampling::FunctionCurveGeometry& functionGeometry,
    const FunctionViewportSettings& settings);

