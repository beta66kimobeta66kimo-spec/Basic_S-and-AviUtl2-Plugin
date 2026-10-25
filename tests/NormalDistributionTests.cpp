#include "ChartType.h"
#include "DataTransform.h"
#include "NormalDistribution.h"
#include "NormalDistributionGeometry.h"
#include "NormalDistributionPresentation.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <numbers>
#include <string_view>
#include <vector>

namespace
{
constexpr double kTolerance = 1.0e-5;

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

void TestStatisticsReuseAndPdf()
{
    const std::vector<float> values{2, 4, 4, 4, 5, 5, 7, 9};
    const auto sharedSample = CalculateStandardDeviation(
        values, StandardDeviationMode::Sample, 1.0);
    const auto sample = BuildNormalDistributionParameters(
        values, StandardDeviationMode::Sample);
    Require(sample.valid && !sample.degenerate && sample.finiteCount == 8,
        "Sample distribution accepts n >= 2 finite observations");
    Require(Near(sample.mean, sharedSample.mean) &&
        Near(sample.standardDeviation, sharedSample.standardDeviation),
        "distribution mean and sigma are adapted from the shared Welford result");

    const auto sharedPopulation = CalculateStandardDeviation(
        values, StandardDeviationMode::Population, 1.0);
    const auto population = BuildNormalDistributionParameters(
        values, StandardDeviationMode::Population);
    Require(population.valid &&
        Near(population.standardDeviation, sharedPopulation.standardDeviation) &&
        Near(population.standardDeviation, 2.0),
        "Population mode exactly reuses the shared population denominator");
    Require(!BuildNormalDistributionParameters(
        {7.0f}, StandardDeviationMode::Sample).valid,
        "Sample n < 2 is invalid");
    const auto onePopulation = BuildNormalDistributionParameters(
        {7.0f}, StandardDeviationMode::Population);
    Require(onePopulation.valid && onePopulation.degenerate &&
        Near(onePopulation.standardDeviation, 0.0),
        "Population n=1 is statistically valid but distribution-degenerate");
    const auto equal = BuildNormalDistributionParameters(
        {3.0f, 3.0f, 3.0f}, StandardDeviationMode::Sample);
    Require(equal.valid && equal.degenerate &&
        !BuildNormalDistributionCurve(equal).valid,
        "all-equal observations never fabricate a Gaussian curve");

    NormalDistributionParameters theoretical;
    theoretical.valid = true;
    theoretical.mean = 10.0;
    theoretical.standardDeviation = 2.0;
    const auto peak = EvaluateNormalPdf(theoretical, theoretical.mean);
    Require(peak && Near(*peak,
        1.0 / (2.0 * std::sqrt(2.0 * std::numbers::pi_v<double>))),
        "PDF at mu equals the theoretical peak");
    const auto left = EvaluateNormalPdf(theoretical, 7.5);
    const auto right = EvaluateNormalPdf(theoretical, 12.5);
    const auto farther = EvaluateNormalPdf(theoretical, 15.0);
    Require(left && right && Near(*left, *right), "normal PDF is symmetric");
    Require(farther && *peak > *right && *right > *farther,
        "normal PDF decreases away from mu");
    Require(!EvaluateNormalPdf(theoretical,
        std::numeric_limits<double>::infinity()),
        "non-finite X is rejected");
    theoretical.standardDeviation = 0.0;
    Require(!EvaluateNormalPdf(theoretical, theoretical.mean),
        "zero sigma is rejected without division");
    theoretical.standardDeviation = std::numeric_limits<double>::quiet_NaN();
    Require(!EvaluateNormalPdf(theoretical, theoretical.mean),
        "non-finite sigma is rejected");

    const float nan = std::numeric_limits<float>::quiet_NaN();
    const auto finiteOnly = BuildNormalDistributionParameters(
        {1.0f, nan, 3.0f}, StandardDeviationMode::Sample);
    Require(finiteOnly.valid && finiteOnly.finiteCount == 2 &&
        Near(finiteOnly.mean, 2.0),
        "distribution inherits finite-value filtering from shared statistics");
}

NormalDistributionParameters StandardParameters()
{
    NormalDistributionParameters parameters;
    parameters.valid = true;
    parameters.finiteCount = 5;
    parameters.mean = 10.0;
    parameters.standardDeviation = 2.0;
    parameters.mode = StandardDeviationMode::Sample;
    return parameters;
}

void TestDomainSamplingAndGeometry()
{
    const auto parameters = StandardParameters();
    const auto domain = BuildNormalDistributionDomain(parameters);
    Require(domain.valid && Near(domain.minimum, 2.0) && Near(domain.maximum, 18.0),
        "default domain is mu plus/minus four sigma");

    const auto curve = BuildNormalDistributionCurve(parameters);
    Require(curve.valid &&
        curve.samples.size() == kNormalDistributionDefaultSegments + 1,
        "curve has deterministic segment-plus-one sample count");
    Require(std::all_of(curve.samples.begin(), curve.samples.end(), [](const auto& sample)
        { return std::isfinite(sample.x) && std::isfinite(sample.density); }),
        "all statistical curve coordinates are finite");

    const PlotArea plot{20.0f, 30.0f, 400.0f, 200.0f};
    const auto geometry = BuildNormalDistributionGeometry(parameters, curve, plot);
    Require(geometry.valid && geometry.curvePoints.size() == curve.samples.size(),
        "valid statistics create complete mapped geometry");
    Require(Near(geometry.curvePoints.front().x, plot.x) &&
        Near(geometry.curvePoints.back().x, plot.x + plot.width),
        "mu-4 sigma and mu+4 sigma map to plot edges");
    Require(Near(geometry.meanX, plot.x + plot.width * 0.5) &&
        Near(geometry.sigmaBoundaryX[3], geometry.meanX),
        "mu maps to plot center");
    Require(Near(geometry.baselineY, plot.y + plot.height),
        "zero density maps to the plot bottom baseline");
    const auto peakPoint = *std::min_element(geometry.curvePoints.begin(),
        geometry.curvePoints.end(), [](const auto& left, const auto& right)
        { return left.y < right.y; });
    Require(Near(peakPoint.x, geometry.meanX) &&
        Near(peakPoint.y, plot.y + plot.height * 0.08, 1.0e-3),
        "actual PDF peak maps to the configured top-margin region");
    for (int sigma = 1; sigma <= 3; ++sigma)
    {
        const float leftX = geometry.sigmaBoundaryX[static_cast<std::size_t>(3 - sigma)];
        const float rightX = geometry.sigmaBoundaryX[static_cast<std::size_t>(3 + sigma)];
        Require(Near(geometry.meanX - leftX, rightX - geometry.meanX),
            "sigma boundary pairs are symmetric around mapped mu");
    }
    Require(geometry.intervalRegions.size() == 6,
        "six reusable regions cover -3 sigma through +3 sigma");
    for (const auto& region : geometry.intervalRegions)
    {
        Require(region.polygon.size() > 4,
            "each interval has baseline and sampled curve vertices");
        Require(Near(region.polygon.front().y, geometry.baselineY) &&
            Near(region.polygon.back().y, geometry.baselineY),
            "interval polygon closes to the baseline");
        const auto [minimumY, maximumY] = std::minmax_element(
            region.polygon.begin() + 1, region.polygon.end() - 1,
            [](const auto& left, const auto& right) { return left.y < right.y; });
        Require(!Near(minimumY->y, maximumY->y),
            "interval fill follows the Gaussian curve instead of a rectangular top");
        Require(std::all_of(region.polygon.begin(), region.polygon.end(),
            [&](const auto& point)
            {
                return std::isfinite(point.x) && std::isfinite(point.y) &&
                    point.x >= plot.x - 1.0e-4f &&
                    point.x <= plot.x + plot.width + 1.0e-4f &&
                    point.y >= plot.y - 1.0e-4f &&
                    point.y <= plot.y + plot.height + 1.0e-4f;
            }), "mapped interval vertices remain finite and clipped to the plot");
    }

    Require(!BuildNormalDistributionGeometry(parameters, curve,
        {0.0f, 0.0f, 3.0f, 100.0f}).valid,
        "too-small plot width skips geometry safely");
    Require(!BuildNormalDistributionGeometry({}, {}, plot).valid,
        "invalid statistics produce no geometry");
}

void TestCanonicalMetadataAndRegressions()
{
    constexpr auto metadata = GetNormalDistributionPercentageMetadata();
    static_assert(metadata.withinOneSigma == 68.27);
    Require(Near(metadata.withinOneSigma, 68.27) &&
        Near(metadata.withinTwoSigma, 95.45) &&
        Near(metadata.withinThreeSigma, 99.73),
        "canonical within-sigma metadata is presentation data");
    Require(Near(metadata.meanToOneSigma * 2.0, metadata.withinOneSigma) &&
        Near(metadata.oneToTwoSigma * 2.0,
            metadata.withinTwoSigma - metadata.withinOneSigma, 0.01) &&
        Near(metadata.twoToThreeSigma * 2.0,
            metadata.withinThreeSigma - metadata.withinTwoSigma, 0.02) &&
        Near(metadata.outsideThreeSigmaTail * 2.0,
            100.0 - metadata.withinThreeSigma, 0.01),
        "per-side interval metadata remains symmetric");

    static_assert(static_cast<int>(ChartType::Bar) == 0);
    static_assert(static_cast<int>(ChartType::Line) == 1);
    static_assert(static_cast<int>(ChartType::Scatter) == 2);
    static_assert(static_cast<int>(ChartType::Polar) == 3);
    static_assert(static_cast<int>(ChartType::BoxPlot) == 4);
    static_assert(static_cast<int>(ChartType::Heatmap) == 5);
    static_assert(static_cast<int>(ChartType::NormalDistribution) == 6);
    static_assert(static_cast<int>(ChartType::Area) == 7);
    static_assert(static_cast<int>(ChartType::StackedArea) == 8);
    for (int value = 0; value <= 8; ++value)
    {
        ChartType parsed = ChartType::Bar;
        Require(IsSupportedChartTypeValue(value) &&
            TryGetSupportedChartType(value, parsed) &&
            static_cast<int>(parsed) == value,
            "all appended ChartType values remain supported");
    }
    Require(!IsSupportedChartTypeValue(-1) &&
        !IsSupportedChartTypeValue(99),
        "unsupported ChartType values remain invalid");
    int parsedHostType = -1;
    Require(TryParseChartTypeHostLabel(L"Normal Distribution", parsedHostType) &&
        parsedHostType == static_cast<int>(ChartType::NormalDistribution),
        "Normal Distribution Host SELECT readback is recognized");
    parsedHostType = -1;
    Require(!TryParseChartTypeHostLabel(L"Unsupported Distribution", parsedHostType),
        "malformed Host ChartType labels fail safely");

    const auto pr38Sample = CalculateStandardDeviation(
        {2, 4, 4, 4, 5, 5, 7, 9}, StandardDeviationMode::Sample, 2.0);
    Require(pr38Sample.valid && Near(pr38Sample.mean, 5.0) &&
        Near(pr38Sample.standardDeviation, std::sqrt(32.0 / 7.0)) &&
        Near(pr38Sample.lowerBound, 5.0 - 2.0 * std::sqrt(32.0 / 7.0)),
        "PR #38 StandardDeviation multiplier semantics remain unchanged");

    const std::vector<double> displaySource{10.0, 13.0, 18.0};
    const auto ordinal = DataModel::BuildOrdinalDataSeries(displaySource);
    Require(ordinal.has_value() && DataTransform::SupportsValueTransform(6),
        "Normal Distribution opts into the existing display-data transform adapter");
    const auto difference = DataTransform::BuildDisplayDataSeries(
        *ordinal, DataTransform::ValueMode::Difference,
        static_cast<int>(ChartType::NormalDistribution));
    Require(difference.valid && difference.series.points.size() == 2 &&
        Near(difference.series.points[0].y, 3.0) &&
        Near(difference.series.points[1].y, 5.0),
        "distribution statistics receive the current transformed display Y values");
}

void TestPresentationAndAnimationParity()
{
    const auto parameters = StandardParameters();
    Require(IsValidDistributionExtent(3.0) && IsValidDistributionExtent(4.0) &&
        !IsValidDistributionExtent(0.99) && !IsValidDistributionExtent(8.01),
        "distribution extent codec accepts only the persisted 1-8 range");
    const auto extent3 = BuildNormalDistributionCurve(parameters,
        kNormalDistributionDefaultSegments, 3.0);
    const auto extent4 = BuildNormalDistributionCurve(parameters,
        kNormalDistributionDefaultSegments, 4.0);
    Require(Near(extent3.domain.minimum, 4.0) && Near(extent3.domain.maximum, 16.0),
        "extent three produces mu plus/minus three sigma");
    Require(Near(extent4.domain.minimum, 2.0) && Near(extent4.domain.maximum, 18.0),
        "extent four preserves the Gate A default");
    const auto geometry = BuildNormalDistributionGeometry(parameters, extent4,
        {20, 30, 400, 200});
    Animation::RenderState state;
    state.style = Animation::AnimationStyle::Sweep;
    state.progress = 0.0f;
    Require(!BuildAnimatedDistributionVisibility(20, 420, 220, state).valid,
        "Sweep zero has no drawable domain");
    state.progress = .5f;
    auto visibility = BuildAnimatedDistributionVisibility(20, 420, 220, state);
    Require(visibility.valid && Near(visibility.left, 20) && Near(visibility.right, 220),
        "Sweep half reveals the left half of the domain");
    auto visible = BuildVisibleNormalDistributionGeometry(geometry, visibility);
    Require(visible.valid && Near(visible.curvePoints.front().x, visibility.left) &&
        Near(visible.curvePoints.back().x, visibility.right),
        "curve and interval clipping share the Sweep visibility authority");
    for (const auto& region : visible.intervalRegions)
        for (const auto& point : region.polygon)
            Require(point.x >= visibility.left - 1e-3 && point.x <= visibility.right + 1e-3,
                "Sweep interval fill cannot exceed the visible curve domain");
    state.progress = 1.0f;
    visibility = BuildAnimatedDistributionVisibility(20, 420, 220, state);
    Require(Near(visibility.left, 20) && Near(visibility.right, 420),
        "Sweep one restores full geometry");

    state.style = Animation::AnimationStyle::CenterExpand;
    state.progress = 0.0f;
    Require(!BuildAnimatedDistributionVisibility(20, 420, 220, state).valid,
        "Center Expand zero has only the non-drawable center state");
    state.progress = .5f;
    visibility = BuildAnimatedDistributionVisibility(20, 420, 220, state);
    Require(visibility.valid && Near(visibility.left, 120) && Near(visibility.right, 320) &&
        Near(220 - visibility.left, visibility.right - 220),
        "Center Expand half is symmetric around mapped mu");
    visible = BuildVisibleNormalDistributionGeometry(geometry, visibility);
    Require(visible.valid && Near(visible.curvePoints.front().x, visibility.left) &&
        Near(visible.curvePoints.back().x, visibility.right),
        "Preview and Formal can consume the same Center Expand geometry");
    for (const auto& region : visible.intervalRegions)
        for (const auto& point : region.polygon)
            Require(point.x >= visibility.left - 1e-3 && point.x <= visibility.right + 1e-3,
                "Center Expand fills share both animated endpoints");
    state.progress = 1.0f;
    visibility = BuildAnimatedDistributionVisibility(20, 420, 220, state);
    Require(Near(visibility.left, 20) && Near(visibility.right, 420),
        "Center Expand one restores full geometry");

    NormalDistributionStyle style;
    style.intervalColor = 0x00123456;
    style.intervalOpacity = 30;
    const auto leftCenter = DistributionIntervalColor(style,
        geometry.intervalRegions[2]);
    const auto rightCenter = DistributionIntervalColor(style,
        geometry.intervalRegions[3]);
    Require(Near(leftCenter.r, rightCenter.r) && Near(leftCenter.g, rightCenter.g) &&
        Near(leftCenter.b, rightCenter.b) && Near(leftCenter.a, rightCenter.a),
        "symmetric left/right intervals derive the same base-color hierarchy");
    const auto faded = DistributionIntervalColor(style,
        geometry.intervalRegions[2], .5f);
    Require(Near(faded.a, leftCenter.a * .5),
        "interval opacity composes with the shared Fade/global alpha");
}
}

int main()
{
    TestStatisticsReuseAndPdf();
    TestDomainSamplingAndGeometry();
    TestCanonicalMetadataAndRegressions();
    TestPresentationAndAnimationParity();
    std::cout << "NormalDistributionTests passed\n";
    return EXIT_SUCCESS;
}
