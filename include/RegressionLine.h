#pragma once

#include <vector>

#include "Color.h"
#include "ReferenceLine.h"
#include "Statistics.h"

struct RegressionLineStyle
{
    bool enabled = false;
    Color color = Colors::Red;
    float width = 1.0f;
    float opacity = 1.0f;
    ReferenceLineStyle style = ReferenceLineStyle::Solid;
    bool showEquation = false;
    bool showRSquared = false;
};
struct ScatterOutlierStyle { Color color = Colors::Red; float size = 8.0f; bool overrideColor = false; };

class ChartRenderer;
struct PlotArea;
class Scale;
void DrawScatterRegressionLine(ChartRenderer& renderer, const PlotArea& plotArea,
    const Scale& scale, const std::vector<double>& xValues,
    float firstPointX, float lastPointX,
    const LinearRegressionResult& regression, const RegressionLineStyle& style);
