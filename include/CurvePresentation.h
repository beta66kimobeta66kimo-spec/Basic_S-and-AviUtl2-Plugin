#pragma once

#include "CurveLayer.h"

#include <string>
#include <vector>

enum class CurveModelInfoPosition
{
    TopLeft = 0,
    TopRight = 1,
    BottomLeft = 2,
    BottomRight = 3
};

struct CurveModelInfoOptions
{
    bool showEquation = false;
    bool showRSquared = false;
    bool showAdjustedRSquared = false;
    CurveModelInfoPosition position = CurveModelInfoPosition::TopRight;
    float fontSize = 13.0f;
};

enum class CurveBasisDescriptionKind
{
    None,
    LinearAutomatic,
    PolynomialAutomatic,
    MovingAverage,
    LinearManual,
    PolynomialManual
};

struct CurveBasisDescription
{
    CurveBasisDescriptionKind kind = CurveBasisDescriptionKind::None;
    int polynomialDegree = 0;
    std::size_t movingAverageWindow = 0;
};

bool IsCurveApplicableChart(int chartType) noexcept;
CurveBasisDescription BuildCurveBasisDescription(CurveModelKind model,
    CurveFitMode fitMode, int polynomialDegree,
    std::size_t movingAverageWindow) noexcept;
bool IsValidCurveModelInfoOptions(const CurveModelInfoOptions& options) noexcept;
std::wstring FormatCurveEquation(const CurveResult& result);
std::vector<std::wstring> BuildCurveModelInfoLines(
    const CurveResult& result, const CurveModelInfoOptions& options);
