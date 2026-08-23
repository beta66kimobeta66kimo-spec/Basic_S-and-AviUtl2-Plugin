#pragma once

#include "CurveLayer.h"

#include <vector>

struct DashedLineSegment { CurvePoint start; CurvePoint end; };

std::vector<DashedLineSegment> BuildDashedLineGeometry(CurvePoint start,
    CurvePoint end, double dashLength, double gapLength);
