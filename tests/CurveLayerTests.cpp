#include "CurveLayer.h"
#include "Workflow/FittingWorkflowAdapter.h"
#include "CurvePresentation.h"

#include "DataTransform.h"
#include "Statistics.h"

#include <cassert>
#include <cmath>
#include <limits>
#include <vector>

namespace
{
bool Near(double left, double right, double epsilon = 1.0e-6)
{
    return std::abs(left - right) <= epsilon;
}

DataModel::DataSeries Series(
    std::initializer_list<DataModel::DataPoint> points)
{
    return {std::vector<DataModel::DataPoint>(points)};
}
}

int main()
{
    const auto exact = FitLinearCurve(
        Series({{0, 1}, {1, 3}, {2, 5}, {3, 7}}));
    assert(exact.valid && exact.model == CurveModelKind::Linear);
    assert(exact.source == CurveSourceKind::DataFit);
    assert(exact.sampledPoints.size() == 128);
    assert(exact.metadata.coefficients.size() == 2);
    assert(Near(exact.metadata.coefficients[0], 1.0));
    assert(Near(exact.metadata.coefficients[1], 2.0));
    assert(exact.metadata.hasRSquared && Near(exact.metadata.rSquared, 1.0));
    assert(exact.metadata.hasAdjustedRSquared &&
        Near(exact.metadata.adjustedRSquared, 1.0));
    assert(Near(exact.sampledPoints.front().x, 0.0));
    assert(Near(exact.sampledPoints.back().x, 3.0));
    assert(Near(PredictCurveValue(exact.metadata, 4.0).value(), 9.0));
    CurveModelMetadata futurePolynomial;
    futurePolynomial.coefficients = {1.0, 2.0, 3.0};
    assert(Near(PredictCurveValue(futurePolynomial, 2.0).value(), 17.0));

    // The curve authority is transformed Display Data, not raw rows.
    const auto raw = Series({{0, 100}, {1, 120}, {2, 90}, {3, 135}});
    const auto difference = DataTransform::BuildDisplayDataSeries(
        raw, DataTransform::ValueMode::Difference, 1);
    assert(difference.valid && difference.series.points.size() == 3);
    assert(Near(difference.series.points[0].y, 20));
    assert(Near(difference.series.points[1].y, -30));
    assert(Near(difference.series.points[2].y, 45));
    const auto transformedFit = FitLinearCurve(difference.series);
    assert(transformedFit.valid);
    const auto transformedAuthority = CalculateLinearRegression(
        DataModel::ProjectXValuesToFloat(difference.series),
        DataModel::ProjectYValuesToFloat(difference.series));
    assert(transformedAuthority.valid);
    assert(Near(transformedFit.metadata.coefficients[0],
        transformedAuthority.intercept));
    assert(Near(transformedFit.metadata.coefficients[1],
        transformedAuthority.slope));

    // Explicit numeric X is used directly rather than replaced by ordinal X.
    const auto explicitFit = FitLinearCurve(
        Series({{0, 1}, {1, 3}, {2, 5}, {10, 21}}), 5);
    assert(explicitFit.valid && Near(explicitFit.metadata.coefficients[1], 2));
    assert(Near(explicitFit.sampledPoints.front().x, 0));
    assert(Near(explicitFit.sampledPoints.back().x, 10));

    // Unsorted and duplicate X pairs remain valid. Sampling alone uses min/max.
    const auto unsorted = FitLinearCurve(
        Series({{10, 21}, {0, 1}, {5, 11}, {5, 11}}), 3);
    assert(unsorted.valid && Near(unsorted.sampledPoints.front().x, 0));
    assert(Near(unsorted.sampledPoints[1].x, 5));
    assert(Near(unsorted.sampledPoints.back().x, 10));

    assert(!FitLinearCurve(Series({{2, 1}, {2, 3}, {2, 5}})).valid);
    assert(!FitLinearCurve({}).valid);
    assert(!FitLinearCurve(Series({{1, 2}})).valid);
    assert(!FitLinearCurve(Series({{0, 1}, {1,
        std::numeric_limits<double>::infinity()}})).valid);
    assert(!FitLinearCurve(Series({{0, 1}, {1, 2}}), 1).valid);

    const auto moving = BuildTrailingMovingAverage(
        Series({{0, 10}, {1, 20}, {2, 30}, {3, 40}, {4, 50}}), 3);
    assert(moving.valid && moving.source == CurveSourceKind::Smoothing);
    assert(moving.model == CurveModelKind::MovingAverage);
    assert(moving.sampledPoints.size() == 3);
    assert(Near(moving.sampledPoints[0].x, 2) &&
        Near(moving.sampledPoints[0].y, 20));
    assert(Near(moving.sampledPoints[1].x, 3) &&
        Near(moving.sampledPoints[1].y, 30));
    assert(Near(moving.sampledPoints[2].x, 4) &&
        Near(moving.sampledPoints[2].y, 40));
    assert((moving.sourceIndices == std::vector<std::size_t>{2, 3, 4}));

    const auto explicitMoving = BuildTrailingMovingAverage(
        Series({{0, 10}, {1, 20}, {2, 30}, {10, 40}, {25, 50}}), 3);
    assert(explicitMoving.valid);
    assert(Near(explicitMoving.sampledPoints[0].x, 2));
    assert(Near(explicitMoving.sampledPoints[1].x, 10));
    assert(Near(explicitMoving.sampledPoints[2].x, 25));
    assert(!BuildTrailingMovingAverage(raw, 0).valid);
    assert(!BuildTrailingMovingAverage(raw, 1).valid);
    assert(!BuildTrailingMovingAverage(raw, 5).valid);
    assert(!BuildTrailingMovingAverage({}, 3).valid);
    assert(!BuildTrailingMovingAverage(Series({{0, 10}}), 2).valid);

    CurveRequest request;
    request.source = CurveSourceKind::DataFit;
    request.model = CurveModelKind::Linear;
    assert(BuildCurveLayer(raw, request).valid);
    request.source = CurveSourceKind::Smoothing;
    request.model = CurveModelKind::MovingAverage;
    request.movingAverageWindow = 3;
    assert(BuildCurveLayer(raw, request).valid);
    request.source = CurveSourceKind::Function;
    request.model = CurveModelKind::Linear;
    assert(!BuildCurveLayer(raw, request).valid);

    const auto quadratic = FitPolynomialCurve(
        Series({{-2, 3}, {-1, 0}, {0, 1}, {1, 6}, {2, 15}}), 2);
    assert(quadratic.valid && quadratic.model == CurveModelKind::Polynomial);
    assert(quadratic.metadata.degree == 2);
    assert(quadratic.metadata.coefficients.size() == 3);
    assert(Near(quadratic.metadata.coefficients[0], 1));
    assert(Near(quadratic.metadata.coefficients[1], 3));
    assert(Near(quadratic.metadata.coefficients[2], 2));
    assert(Near(quadratic.metadata.rSquared, 1));
    assert(quadratic.metadata.hasAdjustedRSquared &&
        Near(quadratic.metadata.adjustedRSquared, 1));

    auto cubicValue = [](double x) { return 1.0 - 2.0 * x + 0.5 * x * x + 3.0 * x * x * x; };
    DataModel::DataSeries cubicSeries;
    for (int x = -3; x <= 3; ++x) cubicSeries.points.push_back({static_cast<double>(x), cubicValue(x)});
    const auto cubic = FitPolynomialCurve(cubicSeries, 3, 33);
    assert(cubic.valid && cubic.metadata.coefficients.size() == 4);
    assert(Near(cubic.metadata.coefficients[0], 1));
    assert(Near(cubic.metadata.coefficients[1], -2));
    assert(Near(cubic.metadata.coefficients[2], .5));
    assert(Near(cubic.metadata.coefficients[3], 3));

    const std::vector<double> degreeFiveCoefficients{2, -1, .25, -.1, .02, -.003};
    CurveModelMetadata degreeFiveMetadata;
    degreeFiveMetadata.coefficients = degreeFiveCoefficients;
    DataModel::DataSeries degreeFiveSeries;
    for (int x = -4; x <= 4; ++x)
        degreeFiveSeries.points.push_back({static_cast<double>(x),
            PredictCurveValue(degreeFiveMetadata, static_cast<double>(x)).value()});
    const auto degreeFive = FitPolynomialCurve(degreeFiveSeries, 5, 64);
    assert(degreeFive.valid && degreeFive.metadata.degree == 5);
    for (std::size_t index = 0; index < degreeFiveCoefficients.size(); ++index)
        assert(Near(degreeFive.metadata.coefficients[index], degreeFiveCoefficients[index], 1e-8));

    DataModel::DataSeries noisy = Series({{-3, 9.1}, {-2, 4.0}, {-1, 1.1},
        {0, -.1}, {1, 1.05}, {2, 3.9}, {3, 9.15}});
    const auto noisyFit = FitPolynomialCurve(noisy, 2);
    assert(noisyFit.valid && noisyFit.metadata.rSquared < 1.0 &&
        noisyFit.metadata.rSquared > .99 && noisyFit.metadata.hasAdjustedRSquared);

    // n == parameter count is a valid exact fit, but adjusted R-squared is unavailable.
    const auto exactlyDetermined = FitPolynomialCurve(
        Series({{-2, 3}, {-1, 0}, {0, 1}, {1, 6}, {2, 15}, {3, 28}}), 5);
    assert(exactlyDetermined.valid && exactlyDetermined.metadata.hasRSquared);
    assert(!exactlyDetermined.metadata.hasAdjustedRSquared);
    assert(!FitPolynomialCurve(Series({{0, 0}, {1, 1}, {2, 4}, {3, 9}, {4, 16}}), 5).valid);

    // Duplicate observations are retained; enough unique X values still give full rank.
    const auto duplicateFullRank = FitPolynomialCurve(
        Series({{0, 1}, {0, 1}, {1, 6}, {2, 15}, {3, 28}}), 2);
    assert(duplicateFullRank.valid);
    const auto duplicateRankDeficient = FitPolynomialCurve(
        Series({{0, 1}, {0, 1}, {1, 6}, {1, 6}}), 2);
    assert(!duplicateRankDeficient.valid);
    assert(!FitPolynomialCurve(Series({{2, 1}, {2, 2}, {2, 3}}), 2).valid);

    // Large offsets remain stable because fitting and prediction use normalized X.
    DataModel::DataSeries largeX;
    for (int offset = 0; offset < 8; ++offset)
    {
        const double z = static_cast<double>(offset) - 3.5;
        largeX.points.push_back({1.0e9 + offset, 5.0 + 2.0 * z + .5 * z * z});
    }
    const auto largeFit = FitPolynomialCurve(largeX, 2, 17);
    assert(largeFit.valid);
    for (const auto& point : largeX.points)
        assert(Near(PredictCurveValue(largeFit.metadata, point.x).value(), point.y, 1e-7));
    for (const auto& point : largeFit.sampledPoints)
        assert(std::isfinite(point.x) && std::isfinite(point.y));

    DataModel::DataSeries smallX;
    for (int index = -3; index <= 3; ++index)
    {
        const double x = static_cast<double>(index) * 1.0e-9;
        const double z = static_cast<double>(index);
        smallX.points.push_back({x, 2.0 + z - .25 * z * z});
    }
    const auto smallFit = FitPolynomialCurve(smallX, 2);
    assert(smallFit.valid);
    for (const auto& point : smallX.points)
        assert(Near(PredictCurveValue(smallFit.metadata, point.x).value(), point.y, 1e-8));

    const auto constantY = FitPolynomialCurve(
        Series({{-2, 7}, {-1, 7}, {0, 7}, {1, 7}, {2, 7}}), 2);
    assert(constantY.valid && constantY.metadata.hasRSquared &&
        Near(constantY.metadata.rSquared, 1.0));

    const auto unsortedPolynomial = FitPolynomialCurve(
        Series({{2, 15}, {-2, 3}, {1, 6}, {-1, 0}, {0, 1}}), 2, 5);
    assert(unsortedPolynomial.valid);
    assert(Near(unsortedPolynomial.sampledPoints.front().x, -2));
    assert(Near(unsortedPolynomial.sampledPoints.back().x, 2));
    for (std::size_t index = 1; index < unsortedPolynomial.sampledPoints.size(); ++index)
        assert(unsortedPolynomial.sampledPoints[index - 1].x <
            unsortedPolynomial.sampledPoints[index].x);

    const auto transformedPolynomial = FitPolynomialCurve(difference.series, 2);
    assert(transformedPolynomial.valid && transformedPolynomial.metadata.observationCount == 3);
    const auto changeRate = DataTransform::BuildDisplayDataSeries(
        Series({{0, 0}, {1, 10}, {2, 20}, {10, 10}, {25, 30}, {40, 60}}),
        DataTransform::ValueMode::ChangeRate, 1);
    assert(changeRate.valid && changeRate.series.points.size() == 4);
    const auto rateFit = FitPolynomialCurve(changeRate.series, 2);
    assert(rateFit.valid && rateFit.metadata.observationCount == 4);
    assert(Near(rateFit.sampledPoints.front().x, 2));
    assert(Near(rateFit.sampledPoints.back().x, 40));

    assert(!FitPolynomialCurve(raw, 1).valid);
    assert(!FitPolynomialCurve(raw, 6).valid);
    assert(!FitPolynomialCurve(raw, 2, 1).valid);
    assert(!FitPolynomialCurve(Series({{0, 1}, {1,
        std::numeric_limits<double>::quiet_NaN()}, {2, 3}}), 2).valid);
    request.source = CurveSourceKind::DataFit;
    request.model = CurveModelKind::Polynomial;
    request.polynomialDegree = 2;
    assert(BuildCurveLayer(raw, request).valid);

    assert(SupportsCurveLayer(1) && SupportsCurveLayer(2));
    assert(!SupportsCurveLayer(0) && !SupportsCurveLayer(3) &&
        !SupportsCurveLayer(4));
    assert(IsValidCurveStyle({}));
    CurveStyle invalidStyle;
    invalidStyle.opacity = 101;
    assert(!IsValidCurveStyle(invalidStyle));

    // Gate C presentation is derived from the same fitted CurveResult used by
    // both renderers; no UI-side coefficient calculation is permitted.
    assert(FormatCurveEquation(exact) == L"y = 1 + 2x");
    CurveResult formatted;
    formatted.valid = true;
    formatted.model = CurveModelKind::Polynomial;
    formatted.metadata.coefficients = {1.0, 3.0, 2.0};
    assert(FormatCurveEquation(formatted) == L"y = 1 + 3x + 2x\u00b2");
    formatted.metadata.coefficients = {1.0, -3.0, 0.0, 2.0};
    assert(FormatCurveEquation(formatted) == L"y = 1 - 3x + 2x\u00b3");
    formatted.metadata.coefficients = {0.0, 1.0, -1.0};
    assert(FormatCurveEquation(formatted) == L"y = x - x\u00b2");
    formatted.metadata.coefficients = {-0.0, -1.0, 2.5, 0.0, -3.0};
    assert(FormatCurveEquation(formatted) ==
        L"y = -x + 2.5x\u00b2 - 3x\u2074");
    formatted.metadata.coefficients = {1.0e-12, 2.0e8};
    const std::wstring scientific = FormatCurveEquation(formatted);
    assert(scientific.find(L"e+") != std::wstring::npos);
    assert(scientific.find(L"-0") == std::wstring::npos);

    CurveModelInfoOptions info;
    info.showEquation = true;
    info.showRSquared = true;
    info.showAdjustedRSquared = true;
    const auto modelLines = BuildCurveModelInfoLines(exact, info);
    assert(modelLines.size() == 2);
    assert(modelLines[0] == L"y = 1 + 2x");
    assert(modelLines[1].find(L"R\u00b2 = ") == 0);
    const auto polynomialLines = BuildCurveModelInfoLines(noisyFit, info);
    assert(polynomialLines.size() == 3);
    assert(polynomialLines[2].find(L"Adjusted R\u00b2 = ") == 0);
    CurveResult noMetrics = exact;
    noMetrics.metadata.hasRSquared = false;
    noMetrics.metadata.hasAdjustedRSquared = false;
    const auto noMetricLines = BuildCurveModelInfoLines(noMetrics, info);
    assert(noMetricLines.size() == 1 && noMetricLines.front() == L"y = 1 + 2x");
    info.position = CurveModelInfoPosition::BottomRight;
    info.fontSize = 48.0f;
    assert(IsValidCurveModelInfoOptions(info));
    info.fontSize = 49.0f;
    assert(!IsValidCurveModelInfoOptions(info));
    assert(IsCurveApplicableChart(1) && IsCurveApplicableChart(2));
    assert(!IsCurveApplicableChart(0) && !IsCurveApplicableChart(3) &&
        !IsCurveApplicableChart(4));

    // Gate D manual parameters are interpreted in ascending power order and
    // sampled only over the active Display DataSeries X domain.
    const auto manualLinear = BuildManualCurve(
        Series({{-4, -6}, {-1, 0}, {2, 6}, {8, 18}}),
        CurveModelKind::Linear, 1, {2.0, 2.0}, 25);
    assert(manualLinear.valid);
    assert(manualLinear.metadata.parameterSource == CurveParameterSource::Manual);
    assert((manualLinear.metadata.coefficients == std::vector<double>{2.0, 2.0}));
    assert(Near(manualLinear.sampledPoints.front().x, -4.0));
    assert(Near(manualLinear.sampledPoints.back().x, 8.0));
    assert(Near(manualLinear.sampledPoints.front().y, -6.0));
    assert(Near(manualLinear.sampledPoints.back().y, 18.0));
    assert(manualLinear.metadata.hasRSquared && Near(manualLinear.metadata.rSquared, 1.0));
    assert(manualLinear.metadata.hasAdjustedRSquared &&
        Near(manualLinear.metadata.adjustedRSquared, 1.0));

    const auto manualPolynomial = BuildManualCurve(
        Series({{-2, 3}, {-1, 0}, {0, 1}, {1, 6}, {2, 15}}),
        CurveModelKind::Polynomial, 2, {1.0, 3.0, 2.0}, 17);
    assert(manualPolynomial.valid && manualPolynomial.metadata.degree == 2);
    assert(manualPolynomial.metadata.parameterCount == 3);
    assert(manualPolynomial.metadata.hasRSquared &&
        Near(manualPolynomial.metadata.rSquared, 1.0));
    assert(manualPolynomial.metadata.hasAdjustedRSquared);
    assert(FormatCurveEquation(manualPolynomial) == L"y = 1 + 3x + 2x\u00b2");

    // Manual R-squared describes the supplied parameters, including a poor
    // model. It is not silently replaced with an automatic estimate.
    const auto poorManual = BuildManualCurve(raw, CurveModelKind::Linear,
        1, {0.0, 0.0});
    assert(poorManual.valid && poorManual.metadata.hasRSquared &&
        poorManual.metadata.rSquared < 0.0);
    const auto manualExactlyDetermined = BuildManualCurve(
        Series({{0, 1}, {1, 3}, {2, 7}}), CurveModelKind::Polynomial,
        2, {1.0, 1.0, 1.0});
    assert(manualExactlyDetermined.valid &&
        !manualExactlyDetermined.metadata.hasAdjustedRSquared);
    assert(!BuildManualCurve(raw, CurveModelKind::Polynomial, 6,
        {0, 1, 2, 3, 4, 5, 6}).valid);
    assert(!BuildManualCurve(raw, CurveModelKind::Polynomial, 2,
        {0, std::numeric_limits<double>::infinity(), 1}).valid);
    assert(!BuildManualCurve(Series({{1, 2}, {1, 3}}),
        CurveModelKind::Linear, 1, {0, 1}).valid);

    // "Use Fitted Parameters" parity: feeding the automatic coefficients to
    // the manual path produces identical predictions and samples.
    const auto automaticQuadratic = FitPolynomialCurve(
        Series({{-2, 3}, {-1, 0}, {0, 1}, {1, 6}, {2, 15}}), 2, 31);
    const auto copiedManual = BuildManualCurve(
        Series({{-2, 3}, {-1, 0}, {0, 1}, {1, 6}, {2, 15}}),
        CurveModelKind::Polynomial, 2,
        automaticQuadratic.metadata.coefficients, 31);
    assert(copiedManual.valid && copiedManual.sampledPoints.size() ==
        automaticQuadratic.sampledPoints.size());
    for (std::size_t index = 0; index < copiedManual.sampledPoints.size(); ++index)
    {
        assert(Near(copiedManual.sampledPoints[index].x,
            automaticQuadratic.sampledPoints[index].x));
        assert(Near(copiedManual.sampledPoints[index].y,
            automaticQuadratic.sampledPoints[index].y, 1.0e-8));
    }

    request.source = CurveSourceKind::DataFit;
    request.model = CurveModelKind::Linear;
    request.fitMode = CurveFitMode::Manual;
    request.manualCoefficients = {5.0, -2.0, 99.0, 99.0, 99.0, 99.0};
    const auto dispatchedManual = BuildCurveLayer(raw, request);
    assert(dispatchedManual.valid && dispatchedManual.metadata.coefficients.size() == 2);
    request.fitMode = CurveFitMode::Automatic;
    assert(BuildCurveLayer(raw, request).metadata.parameterSource ==
        CurveParameterSource::Estimated);

    const auto linearAutoBasis = BuildCurveBasisDescription(
        CurveModelKind::Linear, CurveFitMode::Automatic, 2, 3);
    const auto polynomialManualBasis = BuildCurveBasisDescription(
        CurveModelKind::Polynomial, CurveFitMode::Manual, 5, 3);
    const auto movingBasis = BuildCurveBasisDescription(
        CurveModelKind::MovingAverage, CurveFitMode::Manual, 5, 9);
    assert(linearAutoBasis.kind == CurveBasisDescriptionKind::LinearAutomatic);
    assert(polynomialManualBasis.kind == CurveBasisDescriptionKind::PolynomialManual &&
        polynomialManualBasis.polynomialDegree == 5);
    assert(movingBasis.kind == CurveBasisDescriptionKind::MovingAverage &&
        movingBasis.movingAverageWindow == 9);

    // PR #71 keeps fitting owned by Analysis/Model production. The bounded
    // adapter reuses CurveLayer without pretending the result is Function or
    // Style state and deliberately defines no Workflow graph port yet.
    Workflow::FittingInput fitting;
    fitting.displaySeries = raw;
    fitting.request.source = CurveSourceKind::DataFit;
    fitting.request.model = CurveModelKind::Linear;
    const auto fitted = Workflow::EvaluateFitting(fitting);
    assert(fitted.IsReady() && fitted.curve.model == CurveModelKind::Linear);
    fitting.request.source = CurveSourceKind::Function;
    assert(Workflow::EvaluateFitting(fitting).status ==
        Workflow::FittingAdapterStatus::UnsupportedModel);
    fitting.request.source = CurveSourceKind::DataFit;
    fitting.displaySeries = {};
    assert(Workflow::EvaluateFitting(fitting).status ==
        Workflow::FittingAdapterStatus::InvalidInput);
}
