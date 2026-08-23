#include "RegressionGeometry.h"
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

void TestPerfectPositiveAndNegativeLines()
{
    const auto positive = Fit({0, 1, 2, 3}, {1, 3, 5, 7});
    Require(positive.valid && positive.modelType == FitModelType::LinearRegression,
        "perfect positive model is valid linear regression");
    Require(positive.finiteCount == 4 && Near(positive.slope, 2) &&
        Near(positive.intercept, 1), "positive coefficients are exact");
    Require(Near(positive.sse, 0) && Near(positive.sst, 20) &&
        positive.rSquaredAvailable && Near(positive.rSquared, 1),
        "perfect positive SSE/SST/R2 are correct");

    const auto negative = Fit({0, 1, 2, 3}, {5, 2, -1, -4});
    Require(negative.valid && Near(negative.slope, -3) &&
        Near(negative.intercept, 5) && Near(negative.rSquared, 1),
        "perfect negative line is fitted");
}

void TestNonPerfectStatisticsAndResiduals()
{
    const auto fit = Fit({0, 1, 2, 3}, {1, 2, 4, 5});
    Require(fit.valid && Near(fit.slope, 1.4) && Near(fit.intercept, 0.9),
        "non-perfect coefficients use centered sums");
    Require(Near(fit.sse, 0.2) && Near(fit.sst, 10.0) &&
        Near(fit.rSquared, 0.98), "non-perfect SSE/SST/R2 are correct");
    Require(fit.observations.size() == 4 &&
        Near(fit.observations[1].predictedY, 2.3) &&
        Near(fit.observations[1].residual, -0.3),
        "predicted value and residual are retained per observation");
}

void TestMinimumAndDegenerateInputs()
{
    const auto two = Fit({2, 4}, {5, 9});
    Require(two.valid && two.finiteCount == 2 && Near(two.slope, 2) &&
        Near(two.intercept, 1), "exactly two finite pairs are sufficient");
    Require(!Fit({}, {}).valid, "empty input is invalid");
    Require(!Fit({1}, {2}).valid, "one finite pair is invalid");
    Require(!Fit({1, 1, 1}, {1, 2, 3}).valid,
        "constant X safely rejects division by zero");
    Require(!Fit({1, 2}, {1}).valid, "mismatched paired arrays are invalid");
}

void TestFinitePairFilteringAndIdentity()
{
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const double infinity = std::numeric_limits<double>::infinity();
    const float floatNan = std::numeric_limits<float>::quiet_NaN();
    const float floatInfinity = std::numeric_limits<float>::infinity();
    const auto fit = Fit({0, nan, 2, 3, infinity, 5},
        {1, 99, 5, floatInfinity, 11, floatNan});
    Require(fit.valid && fit.finiteCount == 2 && fit.observations.size() == 2,
        "only pairs with finite X and finite Y enter the fit");
    Require(fit.observations[0].sourceIndex == 0 &&
        fit.observations[1].sourceIndex == 2,
        "filtered pairs preserve source observation indices");
    Require(Near(fit.slope, 2) && Near(fit.intercept, 1),
        "finite subset determines the model without index compaction errors");
}

void TestConstantYAndLargeOffsets()
{
    const auto constant = Fit({0, 1, 2, 3}, {5, 5, 5, 5});
    Require(constant.valid && Near(constant.slope, 0) &&
        Near(constant.intercept, 5) && Near(constant.sse, 0) &&
        Near(constant.sst, 0) && constant.rSquaredAvailable &&
        Near(constant.rSquared, 1),
        "constant Y has deterministic perfect horizontal-fit R2 policy");

    const double offset = 1.0e12;
    const auto largeX = Fit({offset, offset + 1, offset + 2, offset + 3},
        {1, 3, 5, 7});
    Require(largeX.valid && Near(largeX.slope, 2) &&
        Near(largeX.intercept, 1.0 - 2.0 * offset, 1.0e-3),
        "large-offset X retains centered-sum stability");

    const auto largeY = Fit({0, 1, 2, 3},
        {10000000.0f, 10000003.0f, 10000006.0f, 10000009.0f});
    Require(largeY.valid && Near(largeY.slope, 3) &&
        Near(largeY.intercept, 10000000.0),
        "large-offset Y retains centered-sum stability");
}

Scale MakeScale(float minimum = 0.0f, float maximum = 10.0f)
{
    Scale scale;
    scale.SetRange(minimum, maximum);
    scale.SetArea(20.0f, 80.0f);
    return scale;
}

void TestGeometryMappingAndSlopes()
{
    const PlotArea plot{10, 20, 100, 80};
    const Scale scale = MakeScale();
    const auto positiveFit = Fit({0, 4}, {1, 9});
    const auto positive = BuildRegressionLineGeometry(positiveFit,
        0, 4, 10, 110, scale, plot);
    Require(positive.valid && Near(positive.logicalY0, 1) &&
        Near(positive.logicalY1, 9) && Near(positive.x0, 10) &&
        Near(positive.y0, 92) && Near(positive.x1, 110) &&
        Near(positive.y1, 28),
        "positive endpoints use Scatter X endpoints and existing Y Scale");

    const auto negativeFit = Fit({0, 4}, {9, 1});
    const auto negative = BuildRegressionLineGeometry(negativeFit,
        0, 4, 10, 110, scale, plot);
    Require(negative.valid && negative.y0 < negative.y1,
        "negative slope maps in the opposite screen direction");

    const auto horizontalFit = Fit({0, 4}, {5, 5});
    const auto horizontal = BuildRegressionLineGeometry(horizontalFit,
        0, 4, 10, 110, scale, plot);
    Require(horizontal.valid && Near(horizontal.y0, 60) &&
        Near(horizontal.y1, 60), "horizontal regression geometry is stable");
}

void TestGeometryClippingAndFailures()
{
    const PlotArea plot{10, 20, 100, 80};
    const Scale scale = MakeScale();
    const auto steepFit = Fit({0, 4}, {-10, 20});
    const auto steep = BuildRegressionLineGeometry(steepFit,
        0, 4, 10, 110, scale, plot);
    Require(steep.valid && steep.y0 >= 20 && steep.y0 <= 100 &&
        steep.y1 >= 20 && steep.y1 <= 100 && steep.x0 > 10 && steep.x1 < 110,
        "line crossing bottom and top is clipped to plot");

    const auto partialFit = Fit({0, 4}, {5, 15});
    const auto partial = BuildRegressionLineGeometry(partialFit,
        0, 4, 10, 110, scale, plot);
    Require(partial.valid && Near(partial.x0, 10) && partial.x1 < 110 &&
        Near(partial.y1, 20), "partially visible line is clipped at top");

    const auto outsideFit = Fit({0, 4}, {20, 20});
    Require(!BuildRegressionLineGeometry(outsideFit, 0, 4, 10, 110,
        scale, plot).valid, "line fully outside Y range is safely rejected");

    LinearRegressionResult invalid;
    Require(!BuildRegressionLineGeometry(invalid, 0, 4, 10, 110,
        scale, plot).valid, "invalid fit produces no geometry");
    Require(!BuildRegressionLineGeometry(partialFit, 0, 4, 10, 110,
        scale, {10, 20, 0, 80}).valid,
        "invalid plot rectangle safely fails");
    Require(!BuildRegressionLineGeometry(partialFit, 1, 1, 10, 110,
        scale, plot).valid, "zero logical X span safely fails");
}
}

int main()
{
    TestPerfectPositiveAndNegativeLines();
    TestNonPerfectStatisticsAndResiduals();
    TestMinimumAndDegenerateInputs();
    TestFinitePairFilteringAndIdentity();
    TestConstantYAndLargeOffsets();
    TestGeometryMappingAndSlopes();
    TestGeometryClippingAndFailures();
    std::cout << "RegressionFitTests: PASS\n";
    return EXIT_SUCCESS;
}
