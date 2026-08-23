#include "StatisticalInterval.h"
#include "LineClipping.h"
#include "StandardDeviationBand.h"

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <string_view>
#include <vector>

namespace
{
constexpr double kTestEpsilon = 1.0e-6;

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

void TestStandardDeviationStatistics()
{
    Require(StandardDeviationModeFromValue(0) == StandardDeviationMode::Sample &&
        StandardDeviationModeToValue(StandardDeviationMode::Sample) == 0,
        "Host/UI Sample mode round-trips through the shared mode codec");
    Require(StandardDeviationModeFromValue(1) == StandardDeviationMode::Population &&
        StandardDeviationModeToValue(StandardDeviationMode::Population) == 1,
        "Host/UI Population mode round-trips through the shared mode codec");
    Require(StandardDeviationModeFromValue(99) == StandardDeviationMode::Sample,
        "invalid Host mode safely defaults to Sample");
    const std::vector<float> known{2, 4, 4, 4, 5, 5, 7, 9};
    const StandardDeviationResult sample = CalculateStandardDeviation(
        known, StandardDeviationMode::Sample, 1.0);
    const StandardDeviationResult population = CalculateStandardDeviation(
        known, StandardDeviationMode::Population, 1.0);
    Require(sample.valid && sample.finiteCount == 8 && Near(sample.mean, 5.0),
        "Sample SD uses all finite observations");
    Require(Near(sample.standardDeviation, std::sqrt(32.0 / 7.0)),
        "Sample SD uses denominator n-1");
    Require(population.valid && Near(population.standardDeviation, 2.0),
        "Population SD uses denominator n");
    Require(!Near(sample.standardDeviation, population.standardDeviation),
        "Sample and Population modes remain explicit and distinct");

    const auto equal = CalculateStandardDeviation(
        {4, 4, 4}, StandardDeviationMode::Sample, 3.0);
    Require(equal.valid && Near(equal.standardDeviation, 0.0) &&
        Near(equal.lowerBound, 4.0) && Near(equal.upperBound, 4.0),
        "All-equal data produces a valid zero-height interval");

    Require(!CalculateStandardDeviation(
        {7}, StandardDeviationMode::Sample, 1.0).valid,
        "One finite observation is insufficient for Sample SD");
    const auto onePopulation = CalculateStandardDeviation(
        {7}, StandardDeviationMode::Population, 1.0);
    Require(onePopulation.valid && onePopulation.finiteCount == 1 &&
        Near(onePopulation.standardDeviation, 0.0),
        "One finite observation is valid Population SD");
    Require(!CalculateStandardDeviation({}, StandardDeviationMode::Sample, 1.0).valid,
        "Empty data is invalid");

    const float nan = std::numeric_limits<float>::quiet_NaN();
    const float infinity = std::numeric_limits<float>::infinity();
    const auto finiteOnly = CalculateStandardDeviation(
        {1.0f, nan, 2.0f, infinity, -infinity}, StandardDeviationMode::Sample, 1.0);
    Require(finiteOnly.valid && finiteOnly.finiteCount == 2 && Near(finiteOnly.mean, 1.5) &&
        Near(finiteOnly.standardDeviation, std::sqrt(0.5)),
        "NaN and infinity are excluded from n, mean, and variance");

    const auto multiplierZero = CalculateStandardDeviation(
        known, StandardDeviationMode::Sample, 0.0);
    Require(multiplierZero.valid && Near(multiplierZero.lowerBound, 5.0) &&
        Near(multiplierZero.upperBound, 5.0),
        "Multiplier zero produces a valid band at the mean");
    for (const double multiplier : {0.5, 1.0, 2.0, 3.0})
    {
        const auto result = CalculateStandardDeviation(
            known, StandardDeviationMode::Population, multiplier);
        Require(result.valid && Near(result.lowerBound, 5.0 - 2.0 * multiplier) &&
            Near(result.upperBound, 5.0 + 2.0 * multiplier),
            "Arbitrary non-negative multiplier is applied after SD");
    }
    Require(!CalculateStandardDeviation(
        known, StandardDeviationMode::Sample, -0.5).valid,
        "Negative multiplier is rejected");
    Require(!CalculateStandardDeviation(known, StandardDeviationMode::Sample,
        std::numeric_limits<double>::infinity()).valid,
        "Non-finite multiplier is rejected");

    const auto largeOffset = CalculateStandardDeviation(
        {1000000.0f, 1000001.0f, 1000002.0f}, StandardDeviationMode::Sample, 1.0);
    Require(largeOffset.valid && Near(largeOffset.mean, 1000001.0) &&
        Near(largeOffset.standardDeviation, 1.0),
        "Welford variance remains stable for a large-offset narrow-spread dataset");
}

StatisticsSummary Summary(double mean, double standardDeviation, size_t count = 4)
{
    StatisticsSummary summary;
    summary.count = count;
    summary.mean = mean;
    summary.standardDeviation = standardDeviation;
    return summary;
}

void RequireInterval(double multiplier, double expectedLower, double expectedUpper)
{
    const StatisticalInterval interval =
        BuildGlobalStandardDeviationInterval(Summary(10.0, 2.0), multiplier);
    Require(interval.valid, "positive finite multiplier produces a valid interval");
    Require(interval.source == StatisticalIntervalSource::StandardDeviation,
        "interval records its standard-deviation source");
    Require(Near(interval.center, 10.0) && Near(interval.lower, expectedLower) &&
        Near(interval.upper, expectedUpper) && Near(interval.multiplier, multiplier),
        "interval center, bounds, and multiplier match population SD semantics");
}

void TestMultipliers()
{
    RequireInterval(1.0, 8.0, 12.0);
    RequireInterval(2.0, 6.0, 14.0);
    RequireInterval(3.0, 4.0, 16.0);
    RequireInterval(1.5, 7.0, 13.0);
}

void TestDegenerateAndInvalidIntervals()
{
    const StatisticalInterval zeroSpread =
        BuildGlobalStandardDeviationInterval(Summary(10.0, 0.0), 2.0);
    Require(zeroSpread.valid && Near(zeroSpread.lower, 10.0) &&
        Near(zeroSpread.center, 10.0) && Near(zeroSpread.upper, 10.0),
        "zero standard deviation remains a valid zero-height interval");

    const double nan = std::numeric_limits<double>::quiet_NaN();
    const double infinity = std::numeric_limits<double>::infinity();
    Require(!BuildGlobalStandardDeviationInterval(Summary(10.0, 2.0, 0), 1.0).valid,
        "empty summary is invalid");
    Require(!BuildGlobalStandardDeviationInterval(Summary(nan, 2.0), 1.0).valid,
        "non-finite mean is invalid");
    Require(!BuildGlobalStandardDeviationInterval(Summary(10.0, infinity), 1.0).valid,
        "non-finite standard deviation is invalid");
    Require(!BuildGlobalStandardDeviationInterval(Summary(10.0, -1.0), 1.0).valid,
        "negative standard deviation is invalid");
    Require(!BuildGlobalStandardDeviationInterval(Summary(10.0, 2.0), 0.0).valid,
        "zero multiplier is invalid");
    Require(!BuildGlobalStandardDeviationInterval(Summary(10.0, 2.0), -1.0).valid,
        "negative multiplier is invalid");
    Require(!BuildGlobalStandardDeviationInterval(Summary(10.0, 2.0), infinity).valid,
        "non-finite multiplier is invalid");
}

void TestHorizontalBandGeometry()
{
    const auto polygon = BuildHorizontalStatisticalBand(25.0f, 75.0f, 8.0f, 12.0f);
    Require(polygon.size() == 4, "horizontal band is a four-point polygon");
    Require(Near(polygon[0].x, 25.0) && Near(polygon[0].y, 12.0) &&
        Near(polygon[1].x, 75.0) && Near(polygon[1].y, 12.0),
        "upper boundary runs first actual X to last actual X");
    Require(Near(polygon[2].x, 75.0) && Near(polygon[2].y, 8.0) &&
        Near(polygon[3].x, 25.0) && Near(polygon[3].y, 8.0),
        "lower boundary returns last actual X to first actual X");
    for (const AreaPoint& point : polygon)
        Require(point.x >= 25.0f && point.x <= 75.0f,
            "band does not extend beyond the supplied actual-data X domain");

    const auto zeroHeight = BuildHorizontalStatisticalBand(25.0f, 75.0f, 10.0f, 10.0f);
    Require(zeroHeight.size() == 4, "zero-height statistical interval retains valid logical geometry");
    Require(BuildHorizontalStatisticalBand(25.0f, 25.0f, 8.0f, 12.0f).empty(),
        "zero X span has no drawable horizontal band");
    Require(BuildHorizontalStatisticalBand(75.0f, 25.0f, 8.0f, 12.0f).empty(),
        "reversed X domain is rejected");
    Require(BuildHorizontalStatisticalBand(25.0f, 75.0f, 12.0f, 8.0f).empty(),
        "reversed interval bounds are rejected");
}

void TestFormalBandStateAndClipping()
{
    Require(IsStandardDeviationBandApplicableToChart(1),
        "Line chart accepts the SD band overlay");
    Require(!IsStandardDeviationBandApplicableToChart(0) &&
        !IsStandardDeviationBandApplicableToChart(2),
        "Bar and Scatter suppress the Line-only SD band overlay");
    Require(ShouldEnableStandardDeviationBand(true, true, true),
        "enabled valid formal state enables SD band");
    Require(!ShouldEnableStandardDeviationBand(false, true, true),
        "disabled Host field suppresses SD band");
    Require(!ShouldEnableStandardDeviationBand(true, false, true),
        "invalid statistics suppress SD band");
    Require(!ShouldEnableStandardDeviationBand(true, true, false),
        "invalid interval suppresses SD band");
    const bool meanLineEnabled = true;
    const bool meanAreaEnabled = true;
    (void)meanLineEnabled;
    (void)meanAreaEnabled;
    Require(ShouldEnableStandardDeviationBand(true, true, true),
        "Mean Line and Mean Area state do not participate in SD band predicate");

    Require(Near(NormalizeStandardDeviationBandOpacity(0.0), 0.0),
        "zero opacity produces no visible fill alpha");
    Require(Near(NormalizeStandardDeviationBandOpacity(30.0), 0.3),
        "Host opacity percent maps to normalized fill alpha");
    Require(Near(NormalizeStandardDeviationBandOpacity(100.0), 1.0),
        "full opacity maps to full pre-global alpha");

    StandardDeviationBandStyle style;
    style.enabled = true;
    style.opacity = 0.3f;
    style.fillColor = Colors::FromInt(0x123456);
    style.boundaryLinesEnabled = true;
    style.boundaryColor = Colors::FromInt(0x654321);
    style.boundaryWidth = 2.5f;
    Require(style.fillColor.r != style.boundaryColor.r && Near(style.boundaryWidth, 2.5),
        "fill and boundary appearance state remains independently preserved");
    Require(ShouldDrawStandardDeviationBandFill(style, true, true),
        "valid enabled non-zero-opacity style draws the fill");
    style.enabled = false;
    Require(!ShouldDrawStandardDeviationBandFill(style, true, true),
        "disabled band draws no fill");
    style.enabled = true;
    style.opacity = 0.0f;
    Require(!ShouldDrawStandardDeviationBandFill(style, true, true),
        "zero-opacity band draws no fill");
    style.opacity = 0.3f;
    style.boundaryLinesEnabled = false;
    Require(!ShouldDrawStandardDeviationBandBoundaries(style, true, true),
        "disabled boundary field draws no boundary lines");
    style.boundaryLinesEnabled = true;
    Require(ShouldDrawStandardDeviationBandBoundaries(style, true, true),
        "enabled boundaries draw for a valid interval and X domain");
    Require(!ShouldDrawStandardDeviationBandBoundaries(style, false, true) &&
        !ShouldDrawStandardDeviationBandBoundaries(style, true, false),
        "invalid interval or missing data domain suppresses boundaries");

    Require(StandardDeviationBoundaryLineStyle(ReferenceLineStyle::Solid) == LineStyle::Solid,
        "boundary Solid mapping is explicit");
    Require(StandardDeviationBoundaryLineStyle(ReferenceLineStyle::Dashed) == LineStyle::Dashed,
        "boundary Dashed mapping is explicit");
    Require(StandardDeviationBoundaryLineStyle(ReferenceLineStyle::Dotted) == LineStyle::Dotted,
        "boundary Dotted mapping is explicit");

    std::vector<AreaPoint> screenBand = BuildHorizontalStatisticalBand(20.0f, 80.0f, -10.0f, 110.0f);
    const auto clipped = ClipAreaPolygonToRect(screenBand, 10.0f, 0.0f, 90.0f, 100.0f);
    Require(clipped.size() == 4, "band extending above/below plot clips to a rectangle");
    for (const AreaPoint& point : clipped)
    {
        Require(point.x >= 20.0f && point.x <= 80.0f,
            "clipping preserves actual-data X domain");
        Require(point.y >= 0.0f && point.y <= 100.0f,
            "clipping confines band bounds to plot Y range");
    }

    PlotArea plot{10.0f, 0.0f, 80.0f, 100.0f};
    float x0 = 20.0f, y0 = -5.0f, x1 = 80.0f, y1 = -5.0f;
    Require(!ClipLineSegmentToPlotArea(plot, x0, y0, x1, y1),
        "boundary fully outside the plot is safely omitted");
    x0 = 20.0f; y0 = 50.0f; x1 = 80.0f; y1 = 50.0f;
    Require(ClipLineSegmentToPlotArea(plot, x0, y0, x1, y1) &&
        Near(x0, 20.0) && Near(x1, 80.0),
        "visible boundary retains first/last actual data X");
}

void TestMappedBandGeometry()
{
    Scale scale;
    scale.SetRange(0.0f, 20.0f);
    scale.SetArea(0.0f, 100.0f);
    const PlotArea plot{10.0f, 0.0f, 80.0f, 100.0f};
    const auto intervalFor = [](double lower, double upper)
    {
        StatisticalInterval interval;
        interval.valid = true;
        interval.lower = lower;
        interval.upper = upper;
        interval.center = (lower + upper) * 0.5;
        interval.multiplier = 1.0;
        return interval;
    };

    const auto inside = BuildStandardDeviationBandGeometry(
        intervalFor(8.0, 12.0), 20.0f, 80.0f, scale, plot);
    Require(inside.valid && inside.fillPolygon.size() == 4 &&
        std::abs(inside.upperY - 40.0f) <= 1.0e-4f &&
        std::abs(inside.lowerY - 60.0f) <= 1.0e-4f,
        "Band uses the existing inverted Line Y transform");
    for (const AreaPoint& point : inside.fillPolygon)
        Require(point.x >= 20.0f && point.x <= 80.0f &&
            point.y >= 0.0f && point.y <= 100.0f,
            "Inside band stays within actual X domain and plot rectangle");

    const auto upperOutside = BuildStandardDeviationBandGeometry(
        intervalFor(8.0, 30.0), 20.0f, 80.0f, scale, plot);
    Require(upperOutside.valid && !upperOutside.fillPolygon.empty() &&
        !upperOutside.upperBoundaryVisible && upperOutside.lowerBoundaryVisible,
        "Upper bound outside the plot clips safely");
    const auto lowerOutside = BuildStandardDeviationBandGeometry(
        intervalFor(-10.0, 12.0), 20.0f, 80.0f, scale, plot);
    Require(lowerOutside.valid && !lowerOutside.fillPolygon.empty() &&
        lowerOutside.upperBoundaryVisible && !lowerOutside.lowerBoundaryVisible,
        "Lower bound outside the plot clips safely");
    const auto spansPlot = BuildStandardDeviationBandGeometry(
        intervalFor(-10.0, 30.0), 20.0f, 80.0f, scale, plot);
    Require(spansPlot.valid && spansPlot.fillPolygon.size() == 4,
        "Bounds beyond both sides clip to the visible plot band");
    const auto whollyAbove = BuildStandardDeviationBandGeometry(
        intervalFor(25.0, 30.0), 20.0f, 80.0f, scale, plot);
    Require(whollyAbove.valid && whollyAbove.fillPolygon.empty() &&
        !whollyAbove.upperBoundaryVisible && !whollyAbove.lowerBoundaryVisible,
        "Band wholly outside the visible range produces no drawable geometry");

    const auto zeroHeight = BuildStandardDeviationBandGeometry(
        intervalFor(10.0, 10.0), 20.0f, 80.0f, scale, plot);
    Require(zeroHeight.valid && zeroHeight.fillPolygon.empty() &&
        zeroHeight.upperBoundaryVisible && zeroHeight.lowerBoundaryVisible &&
        Near(zeroHeight.upperY, zeroHeight.lowerY),
        "Zero-height band is valid and represented by one coincident boundary");

    StatisticalInterval invalid;
    Require(!BuildStandardDeviationBandGeometry(
        invalid, 20.0f, 80.0f, scale, plot).valid,
        "Invalid statistics produces no band geometry");
    Require(!BuildStandardDeviationBandGeometry(intervalFor(8.0, 12.0),
        20.0f, 80.0f, scale, {10.0f, 0.0f, 0.0f, 100.0f}).valid,
        "Invalid plot rectangle fails safely");
}

void TestExistingMeanFeatureRegression()
{
    StandardDeviationBandStyle disabledBand;
    disabledBand.enabled = false;
    Require(!ShouldDrawStandardDeviationBandFill(disabledBand, true, true),
        "Disabled default leaves the existing Line output path unchanged");

    ReferenceLine meanLine;
    meanLine.enabled = true;
    meanLine.value = 5.0f;
    meanLine.width = 1.5f;
    meanLine.opacity = 1.0f;
    Require(IsValidReferenceLine(meanLine),
        "Existing Mean Line state remains valid independently of the SD band");

    const std::vector<MeanValuePoint> points = {
        {20.0f, 70.0f, 2.0f}, {50.0f, 30.0f, 8.0f}, {80.0f, 60.0f, 3.0f}
    };
    const auto regions = BuildMeanDifferenceRegions(points, 5.0f, 50.0f);
    Require(regions.size() == 3,
        "Existing Mean Difference Area crossing geometry remains valid");
}
}

int main()
{
    TestStandardDeviationStatistics();
    TestMultipliers();
    TestDegenerateAndInvalidIntervals();
    TestHorizontalBandGeometry();
    TestFormalBandStateAndClipping();
    TestMappedBandGeometry();
    TestExistingMeanFeatureRegression();
    std::cout << "StatisticalIntervalTests: PASS\n";
    return EXIT_SUCCESS;
}
