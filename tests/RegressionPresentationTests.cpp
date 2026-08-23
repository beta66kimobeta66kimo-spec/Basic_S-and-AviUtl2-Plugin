#include "RegressionPresentation.h"

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <string_view>

namespace
{
void Require(bool condition, std::string_view message)
{
    if (!condition)
    {
        std::cerr << "FAILED: " << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

bool Near(double left, double right, double tolerance = 1.0e-6)
{
    return std::abs(left - right) <= tolerance;
}

void TestFormatting()
{
    LinearRegressionResult positive(true, 1.27, 3.42, 0);
    positive.rSquaredAvailable = true;
    positive.rSquared = 0.873;
    Require(FormatRegressionFormula(positive) == L"\u0177 = 1.27x + 3.42",
        "positive slope and intercept use the deterministic conventional form");
    positive.intercept = -3.42;
    Require(FormatRegressionFormula(positive) == L"\u0177 = 1.27x - 3.42" &&
        FormatRegressionFormula(positive).find(L"+ -") == std::wstring::npos,
        "negative intercept never formats as plus-minus");
    positive.slope = -2.0;
    positive.intercept = 0.0;
    Require(FormatRegressionFormula(positive) == L"\u0177 = -2x + 0",
        "negative slope and zero intercept are stable");
    positive.slope = 1.23456789;
    Require(FormatRegressionFormula(positive).find(L"1.23457") !=
        std::wstring::npos, "compact formatting has deterministic rounding");
    Require(FormatRegressionRSquared(positive) == L"R\u00B2 = 0.873",
        "available R squared has shared compact formatting");
    positive.rSquaredAvailable = false;
    Require(FormatRegressionRSquared(positive).empty(),
        "unavailable R squared is omitted");
    positive.valid = false;
    Require(FormatRegressionFormula(positive).empty(),
        "invalid fit never fabricates a formula");
}

void TestSharedState()
{
    const auto state = BuildRegressionPresentationState(
        {0, 1, 2, 3, 4}, {0, 1, 2, 3, 20}, 1.0, 5);
    Require(state.fit.valid && state.residualSpread.valid &&
        state.classification.valid && state.outlierFlags.size() == 5,
        "presentation state composes the shared Gate A/B authorities");
    Require(Near(state.threshold,
        state.residualSpread.residualStandardError),
        "presentation threshold remains multiplier times RSE");
    const auto two = BuildRegressionPresentationState(
        {0, 1}, {0, 1}, 2.0, 2);
    Require(two.fit.valid && !two.residualSpread.valid &&
        !two.classification.valid && two.outlierFlags.size() == 2,
        "n=2 keeps regression valid while band/classification stay unavailable");
}

void TestAnimatedVisibility()
{
    Animation::RenderState state;
    state.style = Animation::AnimationStyle::Sweep;
    state.alpha = 0.75f;
    for (float progress : {0.0f, 0.25f, 0.5f, 0.75f, 1.0f})
    {
        state.progress = progress;
        const auto visibility = BuildAnimatedRegressionVisibility(
            state, 10.0, 30.0, 100.0f, 300.0f);
        Require(visibility.visible == (progress > 0.0f),
            "sweep zero is hidden and positive progress is visible");
        Require(Near(visibility.logicalRight, 10.0 + 20.0 * progress) &&
            Near(visibility.screenRight, 100.0 + 200.0 * progress),
            "line and band consume the same interpolated visible X domain");
        Require(Near(visibility.overlayAlpha, progress) &&
            Near(visibility.annotationAlpha, 0.75 * progress),
            "fit multiplier and annotation alpha share semantic progress without squaring global alpha");
    }
    state.style = Animation::AnimationStyle::Fade;
    state.progress = 0.5f;
    const auto fade = BuildAnimatedRegressionVisibility(
        state, 0, 4, 10, 110);
    Require(fade.visible && Near(fade.logicalRight, 4) &&
        Near(fade.screenRight, 110) &&
        Near(fade.overlayAlpha, 1.0) && Near(fade.annotationAlpha, 0.75),
        "Fade keeps full fit geometry and composes global alpha exactly once");

    state.style = Animation::AnimationStyle::Grow;
    state.progress = 0.0f;
    const auto growStart = BuildAnimatedRegressionVisibility(
        state, 0, 4, 10, 110);
    Require(!growStart.visible && Near(growStart.overlayAlpha, 0.0) &&
        Near(growStart.annotationAlpha, 0.0),
        "fit and annotation layers are coherent at geometric animation start");
    state.progress = 1.0f;
    const auto growEnd = BuildAnimatedRegressionVisibility(
        state, 0, 4, 10, 110);
    Require(growEnd.visible && Near(growEnd.overlayAlpha, 1.0) &&
        Near(growEnd.annotationAlpha, 0.75),
        "fit and annotation layers restore static geometry at completion");
}
}

int main()
{
    TestFormatting();
    TestSharedState();
    TestAnimatedVisibility();
    std::cout << "RegressionPresentationTests: PASS\n";
}
