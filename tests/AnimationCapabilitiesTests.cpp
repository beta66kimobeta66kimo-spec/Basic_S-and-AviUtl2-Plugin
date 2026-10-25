#include "Animation/AnimatedLineGeometry.h"
#include "Animation/AnimationCapabilities.h"
#include "Animation/AnimationUIPresentation.h"
#include "BoxPlotPresentation.h"
#include "DistributionCurve.h"
#include "HeatmapPresentation.h"
#include "NormalDistribution.h"
#include "ResidualStatistics.h"
#include "StatisticalOutlier.h"
#include "Statistics.h"

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <string_view>
#include <vector>

namespace
{
void Require(bool condition, std::string_view message)
{
    if (!condition)
    {
        std::cerr << "AnimationCapabilitiesTests: " << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

bool Near(double left, double right, double tolerance = 1.0e-6)
{
    return std::abs(left - right) <= tolerance;
}

Animation::RuntimeSettings Settings(int mode, float progress,
    int timing = 0)
{
    Animation::RuntimeSettings settings;
    settings.enabled = true;
    settings.mode = mode;
    settings.rawProgress = progress;
    settings.revealMode = timing;
    return settings;
}

void TestCapabilityTable()
{
    using namespace Animation;
    for (const ChartTypeDescriptor& chart : kSupportedChartTypes)
        Require(GetAnimationCapabilities({chart.type}).valid,
            "every current ChartType has a valid default descriptor");

    const auto bar = GetAnimationCapabilities({ChartType::Bar});
    Require(bar.Supports(SemanticRevealMode::Fade) &&
        bar.Supports(SemanticRevealMode::Grow) &&
        bar.Supports(SemanticRevealMode::Sweep) &&
        !bar.Supports(SemanticRevealMode::CenterExpand) &&
        bar.Supports(RevealUnit::Bar) &&
        bar.Supports(RevealTiming::Together) &&
        bar.Supports(RevealTiming::Sequential),
        "Bar capability matches existing renderer branches");

    const auto line = GetAnimationCapabilities({ChartType::Line});
    Require(line.Supports(SemanticRevealMode::Fade) &&
        line.Supports(SemanticRevealMode::Grow) &&
        line.Supports(SemanticRevealMode::Sweep) &&
        line.Supports(SemanticRevealMode::CenterExpand) &&
        line.Supports(RevealUnit::Curve) && line.Supports(RevealUnit::Point),
        "Line capability includes its four existing presentation modes");
    Require(IsAnimationRequestSupported(line,
            {true, .5f, SemanticRevealMode::Fade,
                RevealUnit::Point, RevealTiming::Sequential}) &&
        !IsAnimationRequestSupported(line,
            {true, .5f, SemanticRevealMode::Grow,
                RevealUnit::Curve, RevealTiming::Sequential}),
        "Line sequential timing is limited to the implemented Fade path");

    const auto scatter = GetAnimationCapabilities({ChartType::Scatter});
    Require(scatter.Supports(SemanticRevealMode::Fade) &&
        scatter.Supports(SemanticRevealMode::Grow) &&
        scatter.Supports(SemanticRevealMode::Sweep) &&
        !scatter.Supports(SemanticRevealMode::CenterExpand) &&
        scatter.Supports(RevealUnit::Point),
        "Scatter capability matches point animation implementation");

    const auto polar = GetAnimationCapabilities({ChartType::Polar});
    Require(polar.Supports(SemanticRevealMode::Fade) &&
        polar.Supports(SemanticRevealMode::Grow) &&
        polar.Supports(SemanticRevealMode::Sweep) &&
        polar.Supports(SemanticRevealMode::CenterExpand) &&
        polar.Supports(RevealUnit::Sector) &&
        polar.Supports(RevealTiming::Sequential),
        "Polar preserves distinct radial, directional, and center-out modes");

    const auto box = GetAnimationCapabilities({ChartType::BoxPlot});
    Require(box.Supports(SemanticRevealMode::Fade) &&
        box.Supports(SemanticRevealMode::Grow) &&
        !box.Supports(SemanticRevealMode::Sweep) &&
        box.Supports(RevealUnit::Whole) && box.Supports(RevealUnit::Region) &&
        !box.Supports(RevealTiming::Sequential),
        "Box Plot exposes immutable staged component reveal without changing statistics");

    const auto boxQuarter = BuildBoxPlotRevealState(.25f, true);
    const auto boxMiddle = BuildBoxPlotRevealState(.55f, true);
    const auto boxComplete = BuildBoxPlotRevealState(1.0f, true);
    Require(boxQuarter.box > 0.0f && boxQuarter.median == 0.0f &&
        boxQuarter.whiskers == 0.0f && boxMiddle.box == 1.0f &&
        boxMiddle.median > 0.0f && boxMiddle.whiskers == 0.0f &&
        boxComplete.box == 1.0f && boxComplete.median == 1.0f &&
        boxComplete.whiskers == 1.0f,
        "Box Plot staged reveal orders interval, median, then whiskers");

    for (const auto [variant, unit] : {
        std::pair{CapabilityVariant::HeatmapCell, RevealUnit::Cell},
        std::pair{CapabilityVariant::HeatmapRow, RevealUnit::Row},
        std::pair{CapabilityVariant::HeatmapColumn, RevealUnit::Column}})
    {
        const auto heatmap = GetAnimationCapabilities(
            {ChartType::Heatmap, variant});
        Require(heatmap.valid && heatmap.Supports(unit) &&
            heatmap.Supports(RevealTiming::Together) &&
            heatmap.Supports(RevealTiming::Sequential),
            "Heatmap pattern capability preserves unit and timing");
    }

    for (const CapabilityVariant variant : {
        CapabilityVariant::DistributionNormal,
        CapabilityVariant::DistributionKde,
        CapabilityVariant::DistributionOverlay})
    {
        const auto distribution = GetAnimationCapabilities(
            {ChartType::NormalDistribution, variant});
        Require(distribution.valid &&
            distribution.Supports(SemanticRevealMode::Fade) &&
            distribution.Supports(SemanticRevealMode::Sweep) &&
            distribution.Supports(SemanticRevealMode::CenterExpand) &&
            !distribution.Supports(SemanticRevealMode::Grow) &&
            distribution.Supports(RevealUnit::Curve) &&
            distribution.Supports(RevealUnit::Region) &&
            distribution.Supports(RevealTiming::Together) &&
            !distribution.Supports(RevealTiming::Sequential),
            "Distribution variants expose their shared domain animation");
    }

    Require(!GetAnimationCapabilities(
            {ChartType::Bar, CapabilityVariant::HeatmapRow}).valid,
        "mismatched chart variant is rejected deterministically");
    Require(!IsAnimationRequestSupported(bar,
            {true, .5f, SemanticRevealMode::CenterExpand,
                RevealUnit::Bar, RevealTiming::Together}),
        "unsupported mode is rejected deterministically");
}

void TestContextualUIPresentation()
{
    using namespace Animation;
    const auto requireModes = [](const AnimationUIPresentation& presentation,
        std::initializer_list<int> expected, std::string_view message)
    {
        Require(presentation.hostModes == std::vector<int>(expected), message);
    };

    auto bar = BuildAnimationUIPresentation({ChartType::Bar}, 3);
    requireModes(bar, {0, 3, 4, 5}, "Bar UI exposes Fade, Grow, and Sweep only");
    Require(bar.growModeVisible && bar.commonTimingVisible,
        "Bar Grow exposes meaningful Grow Mode and common timing");
    Require(!BuildAnimationUIPresentation({ChartType::Bar}, 5).growModeVisible,
        "Bar Grow Mode is hidden outside Grow");

    auto lineGrow = BuildAnimationUIPresentation({ChartType::Line}, 3);
    requireModes(lineGrow, {0, 3, 4, 5, 7},
        "Line UI exposes all four implemented presentation modes");
    Require(!lineGrow.commonTimingVisible &&
        BuildAnimationUIPresentation({ChartType::Line}, 5).commonTimingVisible,
        "Line common timing is contextual to sequential Fade");

    const auto scatter = BuildAnimationUIPresentation({ChartType::Scatter}, 4);
    requireModes(scatter, {0, 3, 4, 5},
        "Scatter UI excludes unsupported Center Expand");
    Require(scatter.commonTimingVisible && !scatter.growModeVisible,
        "Scatter exposes timing but no Bar-specific Grow Mode");

    for (const CapabilityVariant variant : {CapabilityVariant::PolarPie,
        CapabilityVariant::PolarRose})
    {
        const auto polar = BuildAnimationUIPresentation(
            {ChartType::Polar, variant}, 7);
        requireModes(polar, {0, 3, 4, 5, 7},
            "Pie and Rose retain Fade, Grow, Sweep, and Center Expand");
        Require(polar.commonTimingVisible,
            "Polar sector animation retains common timing");
    }

    const int legacyBoxMode = 4;
    const auto box = BuildAnimationUIPresentation({ChartType::BoxPlot},
        legacyBoxMode);
    requireModes(box, {0, 3, 5}, "Box Plot UI exposes staged Grow and Fade");
    Require(!box.storedModeSupported && box.displayedHostMode == 5 &&
        box.storedHostMode == legacyBoxMode && legacyBoxMode == 4 &&
        !box.commonTimingVisible && !box.growModeVisible,
        "unsupported legacy Box state gets a display-only safe fallback");

    for (const CapabilityVariant variant : {CapabilityVariant::HeatmapCell,
        CapabilityVariant::HeatmapRow, CapabilityVariant::HeatmapColumn})
    {
        const auto heatmap = BuildAnimationUIPresentation(
            {ChartType::Heatmap, variant}, 4);
        requireModes(heatmap, {0, 3, 4, 5},
            "Heatmap UI exposes Fade, Grow, and Sweep");
        Require(heatmap.chartOwnsTiming && !heatmap.commonTimingVisible,
            "Heatmap chart-specific Pattern and Timing remain authoritative");
    }

    for (const CapabilityVariant variant : {
        CapabilityVariant::DistributionNormal,
        CapabilityVariant::DistributionKde,
        CapabilityVariant::DistributionOverlay})
    {
        const auto distribution = BuildAnimationUIPresentation(
            {ChartType::NormalDistribution, variant}, 7);
        requireModes(distribution, {0, 4, 5, 7},
            "Distribution UI excludes unsupported Grow");
        Require(!distribution.commonTimingVisible &&
            !distribution.growModeVisible,
            "Distribution exposes no unsupported item timing or Grow Mode");
    }

    const int malformedStoredMode = 999;
    const auto malformed = BuildAnimationUIPresentation({ChartType::Bar},
        malformedStoredMode);
    Require(!malformed.storedModeSupported && malformed.displayedHostMode == 5 &&
        malformed.storedHostMode == malformedStoredMode &&
        malformedStoredMode == 999,
        "malformed Host state is displayed safely without being mutated");

    const auto verifyRoundTripPresentation = [](ChartType first,
        ChartType middle, int storedMode, std::string_view message)
    {
        const int original = storedMode;
        const auto initial = BuildAnimationUIPresentation({first}, storedMode);
        (void)BuildAnimationUIPresentation({middle}, storedMode);
        const auto recovered = BuildAnimationUIPresentation({first}, storedMode);
        Require(initial.displayedHostMode == recovered.displayedHostMode &&
            recovered.storedHostMode == original && storedMode == original,
            message);
    };
    verifyRoundTripPresentation(ChartType::Bar, ChartType::Line, 3,
        "Bar to Line to Bar presentation preserves valid state");
    verifyRoundTripPresentation(ChartType::Bar, ChartType::Heatmap, 4,
        "Bar to Heatmap to Bar presentation preserves valid state");
    verifyRoundTripPresentation(ChartType::NormalDistribution,
        ChartType::BoxPlot, 7,
        "Distribution to Box Plot to Distribution preserves hidden state");

    const auto refreshed = BuildAnimationUIPresentation({ChartType::Line}, 7);
    Require(refreshed.storedModeSupported && refreshed.displayedHostMode == 7 &&
        refreshed.storedHostMode == 7,
        "Refresh projection preserves a valid stored selection");
}

void TestHostCompatibility()
{
    using namespace Animation;
    Require(static_cast<int>(ChartType::Bar) == 0 &&
        static_cast<int>(ChartType::Line) == 1 &&
        static_cast<int>(ChartType::Scatter) == 2 &&
        static_cast<int>(ChartType::Polar) == 3 &&
        static_cast<int>(ChartType::BoxPlot) == 4 &&
        static_cast<int>(ChartType::Heatmap) == 5 &&
        static_cast<int>(ChartType::NormalDistribution) == 6 &&
        static_cast<int>(ChartType::Area) == 7 &&
        static_cast<int>(ChartType::StackedArea) == 8,
        "ChartType Host values remain append-only 0 through 8");
    Require(AnimationStyleFromItemValue(0) == AnimationStyle::None &&
        AnimationStyleFromItemValue(1) == AnimationStyle::Sweep &&
        AnimationStyleFromItemValue(2) == AnimationStyle::Grow &&
        AnimationStyleFromItemValue(3) == AnimationStyle::Grow &&
        AnimationStyleFromItemValue(4) == AnimationStyle::Sweep &&
        AnimationStyleFromItemValue(5) == AnimationStyle::Fade &&
        AnimationStyleFromItemValue(6) == AnimationStyle::Grow &&
        AnimationStyleFromItemValue(7) == AnimationStyle::CenterExpand,
        "legacy and current animation Host values decode identically");
    Require(AnimationStyleFromItemValue(-1) == AnimationStyle::None &&
        AnimationStyleFromItemValue(999) == AnimationStyle::None &&
        RevealModeFromItemValue(-1) == RevealMode::Simultaneous &&
        RevealModeFromItemValue(1) == RevealMode::Sequential,
        "malformed Host values retain safe fallback");
    Require(static_cast<int>(HeatmapRevealPattern::Cell) == 0 &&
        static_cast<int>(HeatmapRevealPattern::Row) == 1 &&
        static_cast<int>(HeatmapRevealPattern::Column) == 2 &&
        static_cast<int>(HeatmapRevealTiming::Together) == 0 &&
        static_cast<int>(HeatmapRevealTiming::Sequential) == 1 &&
        static_cast<int>(DistributionDisplayMode::Normal) == 0 &&
        static_cast<int>(DistributionDisplayMode::KernelDensityEstimate) == 1 &&
        static_cast<int>(DistributionDisplayMode::Overlay) == 2,
        "chart-specific Host selectors preserve existing ordinals");

    RuntimeSettings historical = Settings(6, .4f, 0);
    const AnimationRequest request = BuildAnimationRequest(
        historical, RevealUnit::Bar);
    Require(request.enabled && request.revealMode == SemanticRevealMode::Grow &&
        request.timing == RevealTiming::Sequential,
        "historical mode 6 keeps forced sequential Grow semantics");
}

void TestProgressAndStaticEquivalence()
{
    using namespace Animation;
    for (const float progress : {0.0f, .25f, .5f, .75f, 1.0f})
        Require(Near(NormalizeAnimationProgress(progress), progress),
            "canonical progress samples are unchanged");
    Require(NormalizeAnimationProgress(-2.0f) == 0.0f &&
        NormalizeAnimationProgress(2.0f) == 1.0f &&
        NormalizeAnimationProgress(
            std::numeric_limits<float>::quiet_NaN()) == 0.0f,
        "progress clamps and non-finite progress fails to start state");

    RuntimeSettings completeSettings = Settings(3, 1.0f);
    const RenderState complete = BuildRenderState(completeSettings);
    for (std::size_t index = 0; index < 49; ++index)
        Require(complete.GetItemProgress(index, 49) == 1.0f,
            "full progress completes Bar and Scatter item sets");

    const std::vector<AnimatedLinePoint> source{{0, 8, 2}, {10, 4, 6},
        {20, 10, -1}};
    completeSettings.mode = 4;
    const auto line = BuildAnimatedLineGeometry(source,
        BuildRenderState(completeSettings), 0, 20);
    Require(line.size() == source.size() && line.front().x == source.front().x &&
        line.back().x == source.back().x,
        "full Line Sweep is static-equivalent geometry");

    const std::vector<HeatmapCell> cells{
        {0, 0, 1, 0, {}, {}}, {0, 1, 2, 1, {}, {}},
        {1, 0, 3, .5, {}, {}}};
    for (const HeatmapRevealPattern pattern : {HeatmapRevealPattern::Cell,
        HeatmapRevealPattern::Row, HeatmapRevealPattern::Column})
        for (const HeatmapRevealTiming timing : {HeatmapRevealTiming::Together,
            HeatmapRevealTiming::Sequential})
        {
            const auto reveal = BuildHeatmapRevealState(cells, 1.0f,
                pattern, timing, HeatmapLabelTiming::WithCells);
            for (const float alpha : reveal.cellAlpha)
                Require(alpha == 1.0f,
                    "full Heatmap progress completes every drawable cell");
        }
}

void TestSharedTimingAndLayerSemantics()
{
    using namespace Animation;
    for (const float progress : {0.0f, .25f, .5f, .75f, 1.0f})
        Require(Near(CalculateUnitProgress(progress, 3, 8,
                RevealMode::Simultaneous), progress),
            "Together timing supplies the same eased progress to every unit");
    Require(Near(CalculateUnitProgress(.25f, 0, 4,
            RevealMode::Sequential), 1.0) &&
        Near(CalculateUnitProgress(.25f, 1, 4,
            RevealMode::Sequential), 0.0) &&
        Near(CalculateUnitProgress(.375f, 1, 4,
            RevealMode::Sequential), .5) &&
        Near(CalculateUnitProgress(.75f, 2, 4,
            RevealMode::Sequential), 1.0),
        "Sequential timing has deterministic unit windows for bars, points, and sectors");
    Require(CalculateUnitProgress(.5f, 0, 0,
            RevealMode::Sequential) == 0.0f &&
        CalculateUnitProgress(std::numeric_limits<float>::quiet_NaN(), 0, 4,
            RevealMode::Sequential) == 0.0f,
        "empty and non-finite sequential input fail safely");

    RenderState state;
    state.style = AnimationStyle::Grow;
    state.alpha = .8f;
    state.progress = .25f;
    Require(Near(CalculateSemanticLayerProgress(state, SemanticLayer::Data), 1.0) &&
        Near(CalculateSemanticLayerProgress(state, SemanticLayer::Fit), .25) &&
        Near(CalculateSemanticLayerProgress(state, SemanticLayer::Region), .25) &&
        Near(CalculateSemanticLayerProgress(state, SemanticLayer::Annotation), .25),
        "semantic overlays synchronize to the already-eased chart progress");
    Require(Near(ComposeSemanticLayerAlpha(.5f, state,
            SemanticLayer::Region), .1),
        "source, global/Fade, and semantic alpha compose exactly once");
    state.style = AnimationStyle::Fade;
    Require(Near(CalculateSemanticLayerProgress(state,
            SemanticLayer::Region), 1.0) &&
        Near(ComposeSemanticLayerAlpha(.5f, state,
            SemanticLayer::Region), .4),
        "Fade keeps static geometry and uses only the shared global alpha");
    state.style = AnimationStyle::Sweep;
    state.progress = 0.0f;
    Require(ComposeSemanticLayerAlpha(1.0f, state,
            SemanticLayer::Annotation) == 0.0f,
        "reference and annotation layers cannot appear independently at zero progress");
    state.progress = 1.0f;
    Require(Near(ComposeSemanticLayerAlpha(1.0f, state,
            SemanticLayer::Annotation), .8),
        "completed semantic layers are static-equivalent apart from global alpha");
}

void TestStatisticalImmutability()
{
    const std::vector<float> values{1, 2, 4, 8, 16, 32, 80};
    const std::vector<double> x{0, 1, 2, 3, 4, 5, 6};
    const StatisticsSummary summary = CalculateStatisticsSummary(values);
    const StandardDeviationResult sd = CalculateStandardDeviation(values);
    const LinearRegressionResult regression = CalculateLinearRegression(x, values);
    const ResidualSpreadResult rse = CalculateResidualSpread(regression);
    const std::vector<bool> outliers = DetectOutliers(values,
        OutlierDetectionMode::Iqr, 1.5f, 3.0f);
    const NormalDistributionParameters normal =
        BuildNormalDistributionParameters(values);
    const KernelDensityEstimateResult kde = BuildKernelDensityEstimate(values);
    const KernelDensityCurve kdeCurve = SampleKernelDensity(kde);
    const auto quantiles = BuildDistributionQuantiles(
        std::span<const double>(kde.observations));
    Require(regression.valid && rse.valid && normal.valid && kde.valid &&
        kdeCurve.valid && quantiles.valid, "statistical baseline is valid");

    for (const float progress : {0.0f, .25f, .5f, .75f, 1.0f})
    {
        (void)Animation::BuildRenderState(Settings(4, progress));
        const StatisticsSummary nextSummary = CalculateStatisticsSummary(values);
        const StandardDeviationResult nextSd = CalculateStandardDeviation(values);
        const LinearRegressionResult nextRegression =
            CalculateLinearRegression(x, values);
        const ResidualSpreadResult nextRse =
            CalculateResidualSpread(nextRegression);
        const auto nextOutliers = DetectOutliers(values,
            OutlierDetectionMode::Iqr, 1.5f, 3.0f);
        const auto nextNormal = BuildNormalDistributionParameters(values);
        const auto nextKde = BuildKernelDensityEstimate(values);
        const auto nextCurve = SampleKernelDensity(nextKde);
        const auto nextQuantiles = BuildDistributionQuantiles(
            std::span<const double>(nextKde.observations));
        Require(summary.mean == nextSummary.mean &&
            sd.mean == nextSd.mean && sd.standardDeviation == nextSd.standardDeviation,
            "Mean and SD are independent of presentation progress");
        Require(regression.slope == nextRegression.slope &&
            regression.intercept == nextRegression.intercept &&
            regression.rSquared == nextRegression.rSquared &&
            rse.residualStandardError == nextRse.residualStandardError,
            "regression coefficients, R-squared, and RSE remain fixed");
        Require(outliers == nextOutliers,
            "outlier classification remains fixed");
        Require(normal.mean == nextNormal.mean &&
            normal.standardDeviation == nextNormal.standardDeviation,
            "Normal mean and sigma remain fixed");
        Require(kde.bandwidth == nextKde.bandwidth &&
            kdeCurve.samples.size() == nextCurve.samples.size() &&
            kdeCurve.samples.front().x == nextCurve.samples.front().x &&
            kdeCurve.samples.back().density == nextCurve.samples.back().density,
            "KDE bandwidth and fitted samples remain fixed");
        Require(quantiles.firstQuartile.x == nextQuantiles.firstQuartile.x &&
            quantiles.median.x == nextQuantiles.median.x &&
            quantiles.thirdQuartile.x == nextQuantiles.thirdQuartile.x,
            "distribution quantiles remain fixed");
    }
}
}

int main()
{
    TestCapabilityTable();
    TestContextualUIPresentation();
    TestHostCompatibility();
    TestProgressAndStaticEquivalence();
    TestSharedTimingAndLayerSemantics();
    TestStatisticalImmutability();
    std::cout << "AnimationCapabilitiesTests passed\n";
    return 0;
}
