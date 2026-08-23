#include "RegressionPresentation.h"
#include "Animation/AnimationCapabilities.h"

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <locale>
#include <sstream>

namespace
{
constexpr double kFormattingZero = 1.0e-12;

std::wstring FormatCompact(double value)
{
    if (!std::isfinite(value)) return {};
    if (std::abs(value) < kFormattingZero) value = 0.0;
    std::wostringstream stream;
    stream.imbue(std::locale::classic());
    stream << std::setprecision(6) << std::defaultfloat << value;
    std::wstring result = stream.str();
    if (result == L"-0") result = L"0";
    return result;
}
}

RegressionPresentationState BuildRegressionPresentationState(
    const std::vector<double>& xValues, const std::vector<float>& yValues,
    double thresholdMultiplier, std::size_t displayPointCount)
{
    return BuildRegressionPresentationState(
        CalculateLinearRegression(xValues, yValues), thresholdMultiplier,
        displayPointCount);
}

RegressionPresentationState BuildRegressionPresentationState(
    const LinearRegressionResult& fit, double thresholdMultiplier,
    std::size_t displayPointCount)
{
    RegressionPresentationState state;
    state.fit = fit;
    state.residualSpread = CalculateResidualSpread(state.fit);
    state.classification = ClassifyRegressionOutliers(state.fit,
        state.residualSpread, thresholdMultiplier);
    if (state.residualSpread.valid && std::isfinite(thresholdMultiplier) &&
        thresholdMultiplier >= 0.0)
        state.threshold = thresholdMultiplier *
            state.residualSpread.residualStandardError;
    state.outlierFlags = BuildRegressionOutlierFlags(state.classification,
        displayPointCount);
    if (state.outlierFlags.size() != displayPointCount)
        state.outlierFlags.assign(displayPointCount, false);
    return state;
}

AnimatedRegressionVisibility BuildAnimatedRegressionVisibility(
    const Animation::RenderState& renderState, double logicalLeft,
    double logicalRight, float screenLeft, float screenRight) noexcept
{
    AnimatedRegressionVisibility result;
    if (!std::isfinite(logicalLeft) || !std::isfinite(logicalRight) ||
        !(logicalRight > logicalLeft) || !std::isfinite(screenLeft) ||
        !std::isfinite(screenRight) || !(screenRight > screenLeft))
        return result;

    const float progress = std::clamp(
        std::isfinite(renderState.progress) ? renderState.progress : 0.0f,
        0.0f, 1.0f);
    result.logicalLeft = logicalLeft;
    result.logicalRight = logicalRight;
    result.screenLeft = screenLeft;
    result.screenRight = screenRight;
    // ChartRenderer composes the global/Fade alpha for formal geometry. Keep
    // this as the semantic layer multiplier so Formal does not square Fade;
    // direct Preview drawing composes renderState.alpha explicitly.
    result.overlayAlpha = Animation::CalculateSemanticLayerProgress(
        renderState, Animation::SemanticLayer::Fit);
    result.annotationAlpha = Animation::ComposeSemanticLayerAlpha(
        1.0f, renderState, Animation::SemanticLayer::Annotation);

    if (renderState.style == Animation::AnimationStyle::Sweep)
    {
        result.logicalRight = logicalLeft +
            (logicalRight - logicalLeft) * static_cast<double>(progress);
        result.screenRight = screenLeft + (screenRight - screenLeft) * progress;
        if (progress <= 0.0f) return result;
    }
    result.visible = renderState.alpha > 0.0f && result.overlayAlpha > 0.0f &&
        result.logicalRight > result.logicalLeft &&
        result.screenRight > result.screenLeft;
    return result;
}

std::wstring FormatRegressionFormula(const LinearRegressionResult& fit)
{
    if (!fit.valid || !std::isfinite(fit.slope) ||
        !std::isfinite(fit.intercept)) return {};
    const std::wstring slope = FormatCompact(fit.slope);
    const std::wstring intercept = FormatCompact(std::abs(fit.intercept));
    if (slope.empty() || intercept.empty()) return {};
    return L"\u0177 = " + slope + L"x " +
        (fit.intercept < -kFormattingZero ? L"- " : L"+ ") + intercept;
}

std::wstring FormatRegressionRSquared(const LinearRegressionResult& fit)
{
    if (!fit.valid || !fit.rSquaredAvailable ||
        !std::isfinite(fit.rSquared)) return {};
    const std::wstring value = FormatCompact(fit.rSquared);
    return value.empty() ? std::wstring{} : L"R\u00B2 = " + value;
}

std::vector<std::wstring> BuildRegressionInfoLines(
    const LinearRegressionResult& fit, const RegressionInfoOptions& options)
{
    std::vector<std::wstring> lines;
    if (options.showFormula)
    {
        const std::wstring formula = FormatRegressionFormula(fit);
        if (!formula.empty()) lines.push_back(formula);
    }
    if (options.showRSquared)
    {
        const std::wstring rSquared = FormatRegressionRSquared(fit);
        if (!rSquared.empty()) lines.push_back(rSquared);
    }
    return lines;
}
