#pragma once

#include "CartesianNumericMapper.h"
#include "FunctionRuntime.h"
#include "PlotArea.h"

#include <string_view>

class ChartRenderer;

void DrawFunctionCurveGeometry(ChartRenderer& renderer, const PlotArea& plotArea,
    const CartesianNumericMapper& mapper,
    const FunctionSampling::FunctionCurveGeometry& geometry,
    const FunctionLayerStyle& style);

void DrawFunctionAsymptotes(ChartRenderer& renderer, const PlotArea& plotArea,
    const CartesianNumericMapper& mapper,
    const FunctionSampling::FunctionCurveGeometry& geometry,
    const FunctionAsymptoteStyle& style, std::wstring_view expression,
    double functionXMinimum, double functionXMaximum,
    std::wstring_view diagnosticPath);
