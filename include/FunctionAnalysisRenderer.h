#pragma once

#include "FunctionAnalysis.h"
#include "PlotArea.h"
#include "CartesianNumericMapper.h"
#include "Color.h"

class ChartRenderer;

struct FunctionAnalysisRenderStyle
{
    Color integralColor{0.23f, 0.60f, 0.86f, 0.24f};
    Color tangentColor{0.90f, 0.49f, 0.13f, 1.0f};
    Color pointColor{0.95f, 0.61f, 0.07f, 1.0f};
    float lineWidth = 1.0f;
    float pointRadius = 5.0f;
};

// Platform-neutral execution of the already-evaluated Function analysis
// instructions. Coordinate mapping belongs to the owning Chart.
void DrawFunctionAnalysisPresentation(ChartRenderer& renderer,
    const PlotArea& plot, const CartesianNumericMapper& mapper,
    const MathematicalAnalysisState& analysis,
    const MathematicalAnalysisResult& result,
    const FunctionAnalysisRenderStyle& style = {});
