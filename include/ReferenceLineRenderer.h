#pragma once

#include <vector>

#include "PlotArea.h"
#include "ReferenceLine.h"
#include "Scale.h"

class ChartRenderer;

// Centralized Gate B path for the formal horizontal Mean reference line.
void DrawMeanReferenceLine(ChartRenderer& renderer, const PlotArea& plotArea,
    const Scale& scale, const std::vector<float>& values, const ReferenceLine& line);
