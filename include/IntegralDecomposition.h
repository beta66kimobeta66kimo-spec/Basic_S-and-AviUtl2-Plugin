#pragma once

#include "MathematicalParameterTrack.h"
#include "MathematicalRelation.h"

#include <vector>

namespace Mathematics
{
enum class IntegralDecompositionMode { Manual, Structural, Automatic };

struct IntegralDecompositionSpecification
{
    double start = 0.0;
    double end = 1.0;
    IntegralDecompositionMode mode = IntegralDecompositionMode::Manual;
    std::vector<double> manualSplitPoints;
};

struct IntegralSegmentResult
{
    double start = 0.0;
    double end = 0.0;
    IntegralResult integral;
    int sign = 0;
    ParameterMarkerKind source = ParameterMarkerKind::ManualSplit;
};

struct IntegralDecompositionResult
{
    bool valid = false;
    MathematicalParameterTrack track;
    std::vector<IntegralSegmentResult> segments;
    IntegralResult total;
    bool automaticRootDetectionLimited = false;
};

[[nodiscard]] IntegralDecompositionResult DecomposeIntegral(
    const MathematicalRelation& relation,
    const IntegralDecompositionSpecification& specification);
}
