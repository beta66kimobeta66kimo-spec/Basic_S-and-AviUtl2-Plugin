#include "RegressionResidualBand.h"
#include "ResidualStatistics.h"
#include "Scale.h"
#include "Statistics.h"

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <string_view>
#include <vector>

namespace
{
constexpr double kTolerance = 1.0e-7;

void Require(bool condition, std::string_view message)
{
    if (!condition)
    {
        std::cerr << "FAILED: " << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

bool Near(double left, double right, double tolerance = kTolerance)
{
    return std::abs(left - right) <= tolerance;
}

LinearRegressionResult Fit(const std::vector<double>& x,
    const std::vector<float>& y)
{
    return CalculateLinearRegression(x, y);
}

void TestResidualSpread()
{
    const auto regression = Fit({0, 1, 2, 3}, {1, 2, 4, 5});
    const auto spread = CalculateResidualSpread(regression);
    Require(spread.valid && spread.finiteCount == 4 &&
        spread.degreesOfFreedom == 2 && Near(spread.sse, 0.2) &&
        Near(spread.residualStandardError, std::sqrt(0.1)),
        "RSE uses sqrt(SSE/(n-2)) for the fitted residuals");

    Require(!CalculateResidualSpread(0, 0).valid &&
        !CalculateResidualSpread(1, 0).valid &&
        !CalculateResidualSpread(2, 0).valid,
        "n <= 2 has no residual degrees of freedom");
    const auto three = CalculateResidualSpread(3, 9);
    Require(three.valid && three.degreesOfFreedom == 1 &&
        Near(three.residualStandardError, 3), "n=3 has one residual degree of freedom");
    const auto perfect = CalculateResidualSpread(
        Fit({0, 1, 2, 3}, {1, 3, 5, 7}));
    Require(perfect.valid && Near(perfect.residualStandardError, 0),
        "perfect linear fit has valid zero RSE");
    Require(!CalculateResidualSpread(4, -1).valid &&
        !CalculateResidualSpread(4,
            std::numeric_limits<double>::infinity()).valid,
        "negative and non-finite SSE are rejected");
    const auto numericalNoise = CalculateResidualSpread(4, -1.0e-12);
    Require(numericalNoise.valid && Near(numericalNoise.sse, 0),
        "minute negative SSE round-off clamps to zero");

    const double offset = 1.0e12;
    const auto offsetSpread = CalculateResidualSpread(Fit(
        {offset, offset + 1, offset + 2, offset + 3}, {1, 2, 4, 5}));
    Require(offsetSpread.valid && Near(offsetSpread.residualStandardError,
        std::sqrt(0.1), 1.0e-3),
        "large-offset fit retains stable residual spread");
}

void TestClassificationRules()
{
    const auto regression = Fit({0, 1, 2, 3, 4}, {0, 1, 2, 3, 20});
    const auto spread = CalculateResidualSpread(regression);
    Require(spread.valid, "outlier classification fixture has valid spread");
    const auto classified = ClassifyRegressionOutliers(regression, spread, 1.0);
    Require(classified.valid && classified.observations.size() == 5,
        "every fitted observation receives a classification");
    Require(!classified.observations[1].isOutlier,
        "obvious inlier remains an inlier");
    Require(classified.observations[3].residual < 0 &&
        classified.observations[3].isOutlier,
        "large negative residual is an outlier");
    Require(classified.observations[4].residual > 0 &&
        classified.observations[4].isOutlier,
        "large positive residual is an outlier");

    LinearRegressionResult equality(true, 0, 0, 0);
    equality.finiteCount = 3;
    equality.observations = {{4, 0, 2, 0, 2}, {7, 1, 0, 0, 0},
        {9, 2, -2, 0, -2}};
    ResidualSpreadResult unitSpread{true, 3, 1, 1, 1};
    const auto equalityResult = ClassifyRegressionOutliers(
        equality, unitSpread, 2.0);
    Require(equalityResult.valid && !equalityResult.observations[0].isOutlier &&
        !equalityResult.observations[2].isOutlier,
        "absolute residual equal to threshold is deterministically an inlier");

    for (const double multiplier : {0.0, 0.5, 1.0, 2.0, 3.0})
    {
        const auto result = ClassifyRegressionOutliers(regression, spread,
            multiplier);
        Require(result.valid && Near(result.threshold,
            multiplier * spread.residualStandardError),
            "supported numeric multiplier maps directly to k*RSE");
    }
    const auto zero = ClassifyRegressionOutliers(regression, spread, 0.0);
    Require(zero.valid && zero.observations[0].isOutlier,
        "k=0 classifies residuals beyond centralized tolerance");
    Require(!ClassifyRegressionOutliers(regression, spread, -1).valid &&
        !ClassifyRegressionOutliers(regression, spread,
            std::numeric_limits<double>::quiet_NaN()).valid,
        "negative and non-finite multipliers are rejected");
}

void TestFiniteFilteringAndSourceIdentity()
{
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const auto regression = Fit({0, nan, 2, 3, 4}, {0, 99, 2, 3, 8});
    const auto spread = CalculateResidualSpread(regression);
    const auto classification = ClassifyRegressionOutliers(regression,
        spread, 1.0);
    Require(classification.valid && classification.observations.size() == 4,
        "non-finite excluded pair is not classified");
    Require(classification.observations[0].sourceIndex == 0 &&
        classification.observations[1].sourceIndex == 2 &&
        classification.observations[3].sourceIndex == 4,
        "classification preserves Gate A source indices without reordering");
    const auto flags = BuildRegressionOutlierFlags(classification, 5);
    Require(flags.size() == 5 && !flags[1],
        "source identity maps to the original Scatter point slot");
}

Scale MakeScale(float minimum = 0, float maximum = 10)
{
    Scale scale;
    scale.SetRange(minimum, maximum);
    scale.SetArea(20, 80);
    return scale;
}

RegressionResidualBandGeometry BuildBand(double slope, double intercept,
    const ResidualSpreadResult& spread, double multiplier,
    const Scale& scale = MakeScale())
{
    const LinearRegressionResult regression(true, slope, intercept, 0);
    return BuildRegressionResidualBandGeometry(regression, spread, multiplier,
        0, 4, 10, 110, scale, {10, 20, 100, 80});
}

void RequireInsidePlot(const std::vector<AreaPoint>& polygon)
{
    for (const AreaPoint& point : polygon)
        Require(point.x >= 10 - kTolerance && point.x <= 110 + kTolerance &&
            point.y >= 20 - kTolerance && point.y <= 100 + kTolerance,
            "clipped band polygon vertex remains inside plot");
}

void TestBandGeometry()
{
    const ResidualSpreadResult spread{true, 4, 2, 2, 1};
    const auto horizontal = BuildBand(0, 5, spread, 2);
    Require(horizontal.valid && horizontal.fillPolygon.size() == 4 &&
        horizontal.upperBoundary.valid && horizontal.lowerBoundary.valid,
        "horizontal residual band has fill and two boundaries");
    Require(Near(horizontal.upperBoundary.logicalY0 -
        horizontal.lowerBoundary.logicalY0, 4),
        "data-space vertical separation is exactly 2*k*RSE");
    RequireInsidePlot(horizontal.fillPolygon);

    const auto positive = BuildBand(1, 2, spread, 1);
    const auto negative = BuildBand(-1, 8, spread, 1);
    Require(positive.valid && negative.valid,
        "positive and negative slope residual bands are valid");
    const auto slopeOf = [](const RegressionLineGeometry& line)
    {
        return (line.logicalY1 - line.logicalY0) /
            (line.logicalX1 - line.logicalX0);
    };
    Require(Near(slopeOf(positive.upperBoundary), 1) &&
        Near(slopeOf(positive.lowerBoundary), 1) &&
        Near(slopeOf(negative.upperBoundary), -1) &&
        Near(slopeOf(negative.lowerBoundary), -1),
        "upper and lower boundaries remain parallel to regression");

    const auto partial = BuildBand(3, -3, spread, 1);
    Require(partial.valid && !partial.fillPolygon.empty(),
        "partially visible steep band clips safely");
    RequireInsidePlot(partial.fillPolygon);

    const ResidualSpreadResult wideSpread{true, 4, 2, 800, 20};
    const auto spanning = BuildBand(0, 5, wideSpread, 1);
    Require(spanning.valid && spanning.fillPolygon.size() == 4 &&
        !spanning.upperBoundary.valid && !spanning.lowerBoundary.valid,
        "band can cover plot even when both boundary lines are outside");
    RequireInsidePlot(spanning.fillPolygon);

    const auto outside = BuildBand(0, 20, spread, 1);
    Require(!outside.valid && outside.fillPolygon.empty(),
        "band fully outside plot produces no invalid geometry");

    const ResidualSpreadResult zeroSpread{true, 4, 2, 0, 0};
    const auto collapsed = BuildBand(0, 5, zeroSpread, 2);
    Require(collapsed.valid && collapsed.fillPolygon.empty() &&
        collapsed.upperBoundary.valid && collapsed.lowerBoundary.valid &&
        Near(collapsed.upperBoundary.y0, collapsed.lowerBoundary.y0),
        "zero-RSE band collapses to coincident boundary lines without fake fill");

    Require(!BuildBand(0, 5, {}, 2).valid,
        "invalid residual spread produces no band");
    LinearRegressionResult invalid;
    Require(!BuildRegressionResidualBandGeometry(invalid, spread, 2, 0, 4,
        10, 110, MakeScale(), {10, 20, 100, 80}).valid,
        "invalid fit produces no band");
}

void TestPresentationMappingAndFitImmutability()
{
    const auto regression = Fit({0, 1, 2, 3, 4}, {0, 1, 2, 3, 20});
    const double slope = regression.slope;
    const double intercept = regression.intercept;
    const auto spread = CalculateResidualSpread(regression);
    const auto classification = ClassifyRegressionOutliers(regression,
        spread, 1.0);
    const auto flags = BuildRegressionOutlierFlags(classification, 5);
    Require(flags.size() == 5 && flags[3] && flags[4],
        "classification flags map to the correct Scatter observations");

    const Color base{0.1f, 0.2f, 0.3f, 0.4f};
    const Color highlight{0.9f, 0.1f, 0.2f, 1.0f};
    const Color inlier = ResolveRegressionOutlierPointColor(base, true,
        false, highlight);
    const Color disabled = ResolveRegressionOutlierPointColor(base, false,
        true, highlight);
    const Color outlier = ResolveRegressionOutlierPointColor(base, true,
        true, highlight);
    Require(Near(inlier.r, base.r) && Near(disabled.g, base.g),
        "inlier or disabled highlight retains existing point style");
    Require(Near(outlier.r, highlight.r) && Near(outlier.a, base.a),
        "outlier receives highlight RGB while preserving observation alpha");
    Require(Near(regression.slope, slope) &&
        Near(regression.intercept, intercept),
        "classification never refits or changes regression coefficients");
}
}

int main()
{
    TestResidualSpread();
    TestClassificationRules();
    TestFiniteFilteringAndSourceIdentity();
    TestBandGeometry();
    TestPresentationMappingAndFitImmutability();
    std::cout << "RegressionResidualBandTests: PASS\n";
    return EXIT_SUCCESS;
}
