#pragma once

#include "DashedLineGeometry.h"
#include "FunctionSampling.h"

#include <cstddef>
#include <limits>
#include <string_view>
#include <vector>

struct FunctionAsymptoteViewport
{
    double plotLeft = 0.0;
    double plotTop = 0.0;
    double plotRight = 0.0;
    double plotBottom = 0.0;
    double xMinimum = 0.0;
    double xMaximum = 0.0;
    double xDataLeft = 0.0;
    double xDataRight = 0.0;
    double yMinimum = 0.0;
    double yMaximum = 0.0;
};

struct FunctionAsymptoteRenderItem
{
    FunctionSampling::FunctionAsymptote asymptote;
    bool visibleByDomain = false;
    double mappedCoordinate = std::numeric_limits<double>::quiet_NaN();
    bool clipAccepted = false;
    std::vector<DashedLineSegment> dashes;
};

struct FunctionAsymptoteRenderGeometry
{
    bool viewportValid = false;
    std::vector<FunctionAsymptoteRenderItem> items;

    std::size_t DashSegmentCount() const noexcept;
};

FunctionAsymptoteRenderGeometry BuildFunctionAsymptoteRenderGeometry(
    const FunctionSampling::FunctionCurveGeometry& geometry,
    const FunctionAsymptoteViewport& viewport,
    double dashLength, double gapLength);

void ReportFunctionAsymptoteRenderFailure(std::wstring_view path,
    std::wstring_view expression, double functionXMinimum,
    double functionXMaximum, const FunctionAsymptoteViewport& viewport,
    const FunctionAsymptoteRenderGeometry& renderGeometry);
