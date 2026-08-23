#pragma once

#include "CurveLayer.h"
#include "CurvePresentation.h"
#include "PlotArea.h"
#include "Scale.h"
#include "XYDataModel.h"

class ChartRenderer;

void DrawCurveOverlay(ChartRenderer& renderer, const PlotArea& plotArea,
    const Scale& scale, const DataModel::XPlotLayout& xLayout,
    const CurveResult& curve, const CurveStyle& style);

void DrawCurveModelInfo(ChartRenderer& renderer, const CurveResult& curve,
    const CurveModelInfoOptions& options, const PlotArea& plotArea,
    float chartLeft, float chartTop, float chartRight, float chartBottom,
    std::uint32_t color);
