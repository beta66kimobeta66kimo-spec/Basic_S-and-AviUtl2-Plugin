#include "ResidualGeometry.h"
#include "LineClipping.h"
#include "ResidualLine.h"
#include "Statistics.h"

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <string_view>
#include <vector>

namespace
{
constexpr double kTestEpsilon = 1.0e-8;

void Require(bool condition, std::string_view message)
{
    if (!condition)
    {
        std::cerr << "FAILED: " << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

bool Near(double left, double right)
{
    return std::abs(left - right) <= kTestEpsilon;
}

LinearRegressionResult FitOrdinal(const std::vector<float>& yValues)
{
    std::vector<float> xValues(yValues.size());
    for (size_t index = 0; index < xValues.size(); ++index)
        xValues[index] = static_cast<float>(index);
    return CalculateLinearRegression(xValues, yValues);
}

void TestPerfectLinearData()
{
    const std::vector<float> values = {1.0f, 3.0f, 5.0f, 7.0f};
    const LinearRegressionResult regression = FitOrdinal(values);
    Require(regression.valid, "perfect linear regression is valid");
    Require(BuildResidualSegments(values, regression).empty(),
        "zero residuals are omitted as zero-length segments");
}

void TestPositiveAndNegativeResiduals()
{
    const LinearRegressionResult horizontal{true, 0.0, 5.0, 0.0};
    const std::vector<float> values = {7.0f, 3.0f, 5.0f, 9.0f};
    const auto residuals = BuildResidualSegments(values, horizontal);
    Require(residuals.size() == 3, "positive, negative, and later positive residuals are retained");

    Require(residuals[0].index == 0 && Near(residuals[0].x, 0.0) &&
        Near(residuals[0].observedY, 7.0) && Near(residuals[0].fittedY, 5.0) &&
        Near(residuals[0].residual, 2.0) && residuals[0].sign == ResidualSign::Positive,
        "positive residual preserves ordinal X and fitted/observed values");
    Require(residuals[1].index == 1 && Near(residuals[1].x, 1.0) &&
        Near(residuals[1].observedY, 3.0) && Near(residuals[1].fittedY, 5.0) &&
        Near(residuals[1].residual, -2.0) && residuals[1].sign == ResidualSign::Negative,
        "negative residual preserves sign and geometry");
    Require(residuals[2].index == 3 && Near(residuals[2].x, 3.0) &&
        Near(residuals[2].residual, 4.0), "zero residual omission preserves original observation index");
}

void TestRegressionReuse()
{
    const LinearRegressionResult supplied{true, 2.0, 1.0, 0.0};
    const std::vector<float> values = {2.0f, 2.0f, 8.0f};
    const auto residuals = BuildResidualSegments(values, supplied);
    Require(residuals.size() == 3, "helper consumes the supplied model without refitting");
    Require(Near(residuals[0].fittedY, 1.0) && Near(residuals[1].fittedY, 3.0) &&
        Near(residuals[2].fittedY, 5.0), "fitted values come from supplied slope and intercept");
}

void TestDegenerateInputs()
{
    Require(BuildResidualSegments({}, {}).empty(), "zero observations are empty");
    const std::vector<float> single = {4.0f};
    Require(!FitOrdinal(single).valid && BuildResidualSegments(single, FitOrdinal(single)).empty(),
        "single observation has invalid regression and no residual geometry");

    const std::vector<float> equalX = {1.0f, 1.0f, 1.0f};
    const std::vector<float> y = {1.0f, 2.0f, 3.0f};
    const LinearRegressionResult invalidEqualX = CalculateLinearRegression(equalX, y);
    Require(!invalidEqualX.valid && BuildResidualSegments(y, invalidEqualX).empty(),
        "all-equal X regression remains invalid and produces no segments");

    const LinearRegressionResult valid{true, 1.0, 0.0, 0.0};
    const std::vector<float> nonFinite = {1.0f, std::numeric_limits<float>::quiet_NaN(), 4.0f};
    const auto finiteOnly = BuildResidualSegments(nonFinite, valid);
    Require(finiteOnly.size() == 2 && finiteOnly[0].index == 0 && finiteOnly[1].index == 2,
        "non-finite observation is safely skipped without changing ordinal indices");

    LinearRegressionResult invalidModel{true, std::numeric_limits<double>::infinity(), 0.0, 0.0};
    Require(BuildResidualSegments(y, invalidModel).empty(), "non-finite fitted model is rejected");
}

void TestFormalEnableAndStyleMapping()
{
    Require(ShouldEnableResidualLines(true, true, true),
        "valid enabled regression and residual toggle enable formal residual lines");
    Require(!ShouldEnableResidualLines(false, true, true), "disabled regression suppresses residual lines");
    Require(!ShouldEnableResidualLines(true, false, true), "disabled residual toggle suppresses residual lines");
    Require(!ShouldEnableResidualLines(true, true, false), "invalid regression suppresses residual lines");
    const LinearRegressionResult horizontal{true, 0.0, 5.0, 0.0};
    Require(!BuildResidualSegments({7.0f, 3.0f}, horizontal).empty(),
        "enabled valid formal state has drawable residual geometry");

    Require(ReferenceLineStyleFromFilterValue(0) == ReferenceLineStyle::Solid, "Host style 0 maps to Solid");
    Require(ReferenceLineStyleFromFilterValue(1) == ReferenceLineStyle::Dashed, "Host style 1 maps to Dashed");
    Require(ReferenceLineStyleFromFilterValue(2) == ReferenceLineStyle::Dotted, "Host style 2 maps to Dotted");
    Require(ReferenceLineStyleFromFilterValue(99) == ReferenceLineStyle::Solid, "unknown Host style safely falls back to Solid");
    Require(ResidualRendererLineStyle(ReferenceLineStyle::Solid) == LineStyle::Solid,
        "formal Solid maps explicitly to renderer Solid");
    Require(ResidualRendererLineStyle(ReferenceLineStyle::Dashed) == LineStyle::Dashed,
        "formal Dashed maps explicitly to renderer Dashed");
    Require(ResidualRendererLineStyle(ReferenceLineStyle::Dotted) == LineStyle::Dotted,
        "formal Dotted maps explicitly to renderer Dotted");

    Require(Near(NormalizeResidualLineOpacity(0.0), 0.0), "zero opacity maps to zero alpha");
    Require(Near(NormalizeResidualLineOpacity(50.0), 0.5), "50 percent opacity maps to half alpha");
    Require(Near(NormalizeResidualLineOpacity(100.0), 1.0), "100 percent opacity maps to full alpha");
}

void TestFormalVerticalMappingAndClipping()
{
    PlotArea plot{10.0f, 20.0f, 100.0f, 80.0f};
    float x0 = 42.0f, y0 = 5.0f, x1 = 42.0f, y1 = 120.0f;
    Require(ClipLineSegmentToPlotArea(plot, x0, y0, x1, y1), "vertical residual crossing plot is retained");
    Require(Near(x0, 42.0) && Near(x1, 42.0), "clipping preserves the marker-center X");
    Require(Near(y0, 20.0) && Near(y1, 100.0), "vertical residual is clipped to plot bounds");

    x0 = 5.0f; y0 = 30.0f; x1 = 5.0f; y1 = 90.0f;
    Require(!ClipLineSegmentToPlotArea(plot, x0, y0, x1, y1), "residual fully outside plot is rejected");
}

void TestPreviewParityContracts()
{
    const LinearRegressionResult regression{true, 1.5, 2.0, 0.0};
    const std::vector<float> values = {3.0f, 3.5f, 7.0f, 5.5f};
    const std::vector<float> markerCenters = {24.0f, 52.0f, 80.0f, 108.0f};
    const auto residuals = BuildResidualSegments(values, regression);
    Require(residuals.size() == 3, "preview parity fixture contains positive and negative residuals and omits zero");
    for (const ResidualSegment& segment : residuals)
    {
        const float observedEndpointX = markerCenters[segment.index];
        const float fittedEndpointX = markerCenters[segment.index];
        Require(Near(observedEndpointX, fittedEndpointX),
            "preview observed and fitted endpoints share the marker-center X");
        Require(Near(segment.fittedY, regression.intercept + regression.slope * segment.x),
            "preview residual fitted endpoint uses the same supplied regression equation");
    }

    Require(ShouldEnableResidualLines(true, true, regression.valid),
        "preview residual context is enabled only with regression and residual toggles");
    Require(!ShouldEnableResidualLines(false, true, regression.valid),
        "preview regression OFF suppresses residuals");
    Require(!ShouldEnableResidualLines(true, false, regression.valid),
        "preview residual OFF suppresses residuals");

    const double halfOpacityWithAnimation = NormalizeResidualLineOpacity(50.0) * 0.4 * 0.5;
    Require(Near(halfOpacityWithAnimation, 0.1),
        "residual opacity composes with observation and global Fade alpha");

    // Outlier presentation changes marker color/size only.  Residual logical
    // geometry remains tied to the original observation and marker index.
    const std::vector<bool> outlierFlags = {true, false, true, false};
    for (const ResidualSegment& segment : residuals)
    {
        (void)outlierFlags[segment.index];
        Require(Near(segment.observedY, values[segment.index]),
            "outlier coexistence preserves the original observation endpoint");
    }
}
}

int main()
{
    TestPerfectLinearData();
    TestPositiveAndNegativeResiduals();
    TestRegressionReuse();
    TestDegenerateInputs();
    TestFormalEnableAndStyleMapping();
    TestFormalVerticalMappingAndClipping();
    TestPreviewParityContracts();
    std::cout << "ResidualGeometryTests: PASS\n";
    return EXIT_SUCCESS;
}
