#include "CurvePresentation.h"

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <locale>
#include <sstream>

namespace
{
constexpr double kZeroCoefficient = 1.0e-12;

std::wstring FormatNumber(double value)
{
    if (!std::isfinite(value)) return {};
    if (std::abs(value) < kZeroCoefficient) value = 0.0;
    std::wostringstream stream;
    stream.imbue(std::locale::classic());
    stream << std::setprecision(6) << std::defaultfloat << value;
    std::wstring result = stream.str();
    if (result == L"-0") result = L"0";
    return result;
}

std::wstring PowerSuffix(std::size_t power)
{
    switch (power)
    {
    case 0: return {};
    case 1: return L"x";
    case 2: return L"x\u00B2";
    case 3: return L"x\u00B3";
    case 4: return L"x\u2074";
    case 5: return L"x\u2075";
    default: return {};
    }
}
}

bool IsCurveApplicableChart(int chartType) noexcept
{
    return chartType == 1 || chartType == 2;
}

CurveBasisDescription BuildCurveBasisDescription(CurveModelKind model,
    CurveFitMode fitMode, int polynomialDegree,
    std::size_t movingAverageWindow) noexcept
{
    CurveBasisDescription result;
    result.polynomialDegree = polynomialDegree;
    result.movingAverageWindow = movingAverageWindow;
    switch (model)
    {
    case CurveModelKind::Linear:
        result.kind = fitMode == CurveFitMode::Manual
            ? CurveBasisDescriptionKind::LinearManual
            : CurveBasisDescriptionKind::LinearAutomatic;
        break;
    case CurveModelKind::Polynomial:
        result.kind = fitMode == CurveFitMode::Manual
            ? CurveBasisDescriptionKind::PolynomialManual
            : CurveBasisDescriptionKind::PolynomialAutomatic;
        break;
    case CurveModelKind::MovingAverage:
        result.kind = CurveBasisDescriptionKind::MovingAverage;
        break;
    default:
        break;
    }
    return result;
}

bool IsValidCurveModelInfoOptions(const CurveModelInfoOptions& options) noexcept
{
    const int position = static_cast<int>(options.position);
    return position >= static_cast<int>(CurveModelInfoPosition::TopLeft) &&
        position <= static_cast<int>(CurveModelInfoPosition::BottomRight) &&
        std::isfinite(options.fontSize) && options.fontSize >= 8.0f &&
        options.fontSize <= 48.0f;
}

std::wstring FormatCurveEquation(const CurveResult& result)
{
    if (!result.valid || (result.model != CurveModelKind::Linear &&
        result.model != CurveModelKind::Polynomial) ||
        result.metadata.coefficients.empty()) return {};

    std::wstring equation = L"y = ";
    bool emitted = false;
    for (std::size_t power = 0; power < result.metadata.coefficients.size(); ++power)
    {
        double coefficient = result.metadata.coefficients[power];
        if (!std::isfinite(coefficient)) return {};
        if (std::abs(coefficient) < kZeroCoefficient) continue;
        const bool negative = coefficient < 0.0;
        coefficient = std::abs(coefficient);
        if (emitted) equation += negative ? L" - " : L" + ";
        else if (negative) equation += L"-";
        const bool omitUnitCoefficient = power != 0 &&
            std::abs(coefficient - 1.0) < kZeroCoefficient;
        if (!omitUnitCoefficient) equation += FormatNumber(coefficient);
        equation += PowerSuffix(power);
        emitted = true;
    }
    if (!emitted) equation += L"0";
    return equation;
}

std::vector<std::wstring> BuildCurveModelInfoLines(
    const CurveResult& result, const CurveModelInfoOptions& options)
{
    std::vector<std::wstring> lines;
    if (!result.valid || !IsValidCurveModelInfoOptions(options)) return lines;
    if (options.showEquation)
    {
        const std::wstring equation = FormatCurveEquation(result);
        if (!equation.empty()) lines.push_back(equation);
    }
    if (options.showRSquared && result.metadata.hasRSquared)
        lines.push_back(L"R\u00B2 = " + FormatNumber(result.metadata.rSquared));
    if (options.showAdjustedRSquared && result.model == CurveModelKind::Polynomial &&
        result.metadata.hasAdjustedRSquared)
        lines.push_back(L"Adjusted R\u00B2 = " +
            FormatNumber(result.metadata.adjustedRSquared));
    return lines;
}
