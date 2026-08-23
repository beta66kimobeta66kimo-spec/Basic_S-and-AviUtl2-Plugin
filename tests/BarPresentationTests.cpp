#include "BarPresentation.h"
#include "AboveBelowMean.h"
#include "DataTransform.h"
#include "Scale.h"
#include "ColorCodec.h"

#include <cassert>
#include <cmath>
#include <limits>
#include <vector>

namespace
{
using BarPresentation::BaselineMode;
using BarPresentation::BarColorMode;
using BarPresentation::BarDirection;
using DataModel::DataSeries;

DataSeries Series(std::initializer_list<DataModel::DataPoint> points)
{
    return {std::vector<DataModel::DataPoint>(points)};
}

bool Near(double left, double right, double tolerance = 1.0e-7)
{
    return std::abs(left - right) <= tolerance;
}

void AssertBaselines(const BarPresentation::BaselineResult& result,
    BaselineMode mode, std::initializer_list<double> expected)
{
    assert(result.valid);
    assert(result.mode == mode);
    assert(result.baselineValues.size() == expected.size());
    size_t index = 0;
    for (double value : expected)
        assert(Near(result.baselineValues[index++], value));
}

void AssertGrow(double baseline, double value)
{
    const auto geometry = BarPresentation::BuildBarValueGeometry(value, baseline);
    assert(geometry.valid);
    assert(Near(BarPresentation::InterpolateBarValue(geometry, 0.0), baseline));
    assert(Near(BarPresentation::InterpolateBarValue(geometry, 0.25),
        baseline + (value - baseline) * 0.25));
    assert(Near(BarPresentation::InterpolateBarValue(geometry, 0.5),
        baseline + (value - baseline) * 0.5));
    assert(Near(BarPresentation::InterpolateBarValue(geometry, 0.75),
        baseline + (value - baseline) * 0.75));
    assert(Near(BarPresentation::InterpolateBarValue(geometry, 1.0), value));
}
}

int main()
{
    // Stable Host codec and backward-compatible fallback.
    assert(BarPresentation::BaselineModeFromHostValue(0) == BaselineMode::Zero);
    assert(BarPresentation::BaselineModeFromHostValue(1) == BaselineMode::Mean);
    assert(BarPresentation::BaselineModeFromHostValue(2) == BaselineMode::PreviousValue);
    assert(BarPresentation::BaselineModeFromHostValue(3) == BaselineMode::Custom);
    assert(BarPresentation::BaselineModeFromHostValue(99) == BaselineMode::Zero);
    assert(BarPresentation::BaselineModeToHostValue(BaselineMode::Custom) == 3);
    assert(BarPresentation::BarColorModeFromHostValue(0) == BarColorMode::Series);
    assert(BarPresentation::BarColorModeFromHostValue(1) == BarColorMode::BaselineSign);
    assert(BarPresentation::BarColorModeFromHostValue(2) == BarColorMode::ChangeDirection);
    assert(BarPresentation::BarColorModeFromHostValue(99) == BarColorMode::Series);
    assert(BarPresentation::BarColorModeToHostValue(BarColorMode::ChangeDirection) == 2);

    AssertBaselines(BarPresentation::BuildBarBaseline(
        Series({{0, 10}, {1, 20}, {2, -5}}), BaselineMode::Zero, 0),
        BaselineMode::Zero, {0, 0, 0});
    AssertBaselines(BarPresentation::BuildBarBaseline(
        Series({{0, 10}, {1, 20}, {2, 30}}), BaselineMode::Mean, 0),
        BaselineMode::Mean, {20, 20, 20});
    AssertBaselines(BarPresentation::BuildBarBaseline(
        Series({{0, 100}, {1, 120}, {2, 90}, {3, 135}}),
        BaselineMode::PreviousValue, 0), BaselineMode::PreviousValue,
        {100, 100, 120, 90});
    AssertBaselines(BarPresentation::BuildBarBaseline(
        Series({{0, 90}, {1, 110}, {2, 150}}), BaselineMode::Custom, 100),
        BaselineMode::Custom, {100, 100, 100});

    // Baselines consume the transformed display sequence, never raw rows.
    const auto transformed = DataTransform::BuildDisplayDataSeries(
        Series({{0, 100}, {1, 120}, {2, 90}, {3, 135}}),
        DataTransform::ValueMode::Difference, 0);
    assert(transformed.valid);
    assert((transformed.sourceIndices == std::vector<size_t>{1, 2, 3}));
    AssertBaselines(BarPresentation::BuildBarBaseline(transformed.series,
        BaselineMode::PreviousValue, 0), BaselineMode::PreviousValue,
        {20, 20, -30});
    assert((transformed.sourceIndices == std::vector<size_t>{1, 2, 3}));
    assert(transformed.series.points[0].x == 1 &&
        transformed.series.points[2].x == 3);

    const auto changeRate = DataTransform::BuildDisplayDataSeries(
        Series({{0, 100}, {1, 120}, {2, 90}, {3, 135}}),
        DataTransform::ValueMode::ChangeRate, 0);
    AssertBaselines(BarPresentation::BuildBarBaseline(changeRate.series,
        BaselineMode::Zero, 0), BaselineMode::Zero, {0, 0, 0});

    const auto differenceFromMean = DataTransform::BuildDisplayDataSeries(
        Series({{0, 10}, {1, 20}, {2, 30}}),
        DataTransform::ValueMode::DifferenceFromMean, 0);
    AssertBaselines(BarPresentation::BuildBarBaseline(
        differenceFromMean.series, BaselineMode::Mean, 0),
        BaselineMode::Mean, {0, 0, 0});

    // Direction and low/high are value-space facts independent of pixels.
    const auto above = BarPresentation::BuildBarValueGeometry(30, 20);
    assert(above.valid && above.aboveBaseline && !above.belowBaseline);
    assert(Near(above.delta, 10) && Near(above.lowValue, 20) &&
        Near(above.highValue, 30) && !above.zeroHeight);
    const auto below = BarPresentation::BuildBarValueGeometry(10, 20);
    assert(below.valid && !below.aboveBaseline && below.belowBaseline);
    assert(Near(below.delta, -10) && Near(below.lowValue, 10) &&
        Near(below.highValue, 20));
    const auto equal = BarPresentation::BuildBarValueGeometry(20, 20);
    assert(equal.valid && equal.zeroHeight && !equal.aboveBaseline &&
        !equal.belowBaseline);

    // Domain includes values and baselines. Zero mode naturally retains the
    // legacy zero anchor because zero is its baseline.
    auto domain = BarPresentation::BuildBarScaleDomain(
        {10, 20, 30}, {100, 100, 100});
    assert(domain.valid && Near(domain.minimum, 10) && Near(domain.maximum, 100));
    domain = BarPresentation::BuildBarScaleDomain(
        {-10, -20}, {-100, -100});
    assert(domain.valid && Near(domain.minimum, -100) && Near(domain.maximum, -10));
    domain = BarPresentation::BuildBarScaleDomain(
        {10, 20, -5}, {0, 0, 0});
    assert(domain.valid && Near(domain.minimum, -5) && Near(domain.maximum, 20));

    // Screen-space top/bottom follows the shared Scale mapping exactly.
    Scale scale;
    scale.SetRange(static_cast<float>(domain.minimum),
        static_cast<float>(domain.maximum));
    scale.SetArea(10, 200);
    const float yValue = scale.ValueToY(-5);
    const float yBaseline = scale.ValueToY(0);
    assert((std::min)(yValue, yBaseline) == yBaseline);
    assert(Near(std::abs(yValue - yBaseline), 40.0));

    // Grow is baseline -> value in value space for every baseline mode.
    AssertGrow(20, 10);       // Mean, downward.
    AssertGrow(120, 90);      // Previous, downward.
    AssertGrow(100, 150);     // Custom, upward.
    AssertGrow(0, -25);       // Legacy Zero, negative.

    // Baseline-relative coloring shares the existing mean epsilon.
    const double epsilon = static_cast<double>(kMeanComparisonEpsilon);
    assert(BarPresentation::ClassifyBarDelta(-10) == BarDirection::Negative);
    assert(BarPresentation::ClassifyBarDelta(0) == BarDirection::Neutral);
    assert(BarPresentation::ClassifyBarDelta(20) == BarDirection::Positive);
    assert(BarPresentation::ClassifyBarDelta(epsilon * 0.5) == BarDirection::Neutral);
    assert(BarPresentation::ClassifyBarDelta(-epsilon * 0.5) == BarDirection::Neutral);
    assert(BarPresentation::ClassifyBarDelta(epsilon * 2) == BarDirection::Positive);
    assert(BarPresentation::ClassifyBarDelta(-epsilon * 2) == BarDirection::Negative);

    auto baselineDirections = BarPresentation::BuildBarBaselineDirections(
        Series({{0, -10}, {1, 0}, {2, 20}}),
        BarPresentation::BuildBarBaseline(
            Series({{0, -10}, {1, 0}, {2, 20}}), BaselineMode::Zero, 0));
    assert(baselineDirections.valid);
    assert((baselineDirections.directions == std::vector<BarDirection>{
        BarDirection::Negative, BarDirection::Neutral, BarDirection::Positive}));

    const auto meanSeries = Series({{0, 10}, {1, 20}, {2, 30}});
    baselineDirections = BarPresentation::BuildBarBaselineDirections(
        meanSeries, BarPresentation::BuildBarBaseline(
            meanSeries, BaselineMode::Mean, 0));
    assert((baselineDirections.directions == std::vector<BarDirection>{
        BarDirection::Negative, BarDirection::Neutral, BarDirection::Positive}));

    const auto customSeries = Series({{0, 90}, {1, 100}, {2, 110}});
    baselineDirections = BarPresentation::BuildBarBaselineDirections(
        customSeries, BarPresentation::BuildBarBaseline(
            customSeries, BaselineMode::Custom, 100));
    assert((baselineDirections.directions == std::vector<BarDirection>{
        BarDirection::Negative, BarDirection::Neutral, BarDirection::Positive}));

    const auto previousSeries = Series(
        {{0, 100}, {1, 120}, {2, 90}, {3, 135}});
    const auto previousBaseline = BarPresentation::BuildBarBaseline(
        previousSeries, BaselineMode::PreviousValue, 0);
    baselineDirections = BarPresentation::BuildBarBaselineDirections(
        previousSeries, previousBaseline);
    assert((baselineDirections.directions == std::vector<BarDirection>{
        BarDirection::Neutral, BarDirection::Positive,
        BarDirection::Negative, BarDirection::Positive}));
    const auto changeDirections = BarPresentation::BuildBarChangeDirections(
        previousSeries);
    assert(changeDirections.valid &&
        changeDirections.directions == baselineDirections.directions);

    // ChangeDirection is based on display order even when another baseline
    // mode is selected. The first display observation is always Neutral.
    const auto independentChange = BarPresentation::BuildBarChangeDirections(
        Series({{0, 10}, {1, 5}, {2, 5}, {3, 9}}));
    assert((independentChange.directions == std::vector<BarDirection>{
        BarDirection::Neutral, BarDirection::Negative,
        BarDirection::Neutral, BarDirection::Positive}));

    // Transformed Difference/Change Rate classification is based only on the
    // surviving display values, not on the raw sequence.
    baselineDirections = BarPresentation::BuildBarBaselineDirections(
        transformed.series, BarPresentation::BuildBarBaseline(
            transformed.series, BaselineMode::Zero, 0));
    assert((baselineDirections.directions == std::vector<BarDirection>{
        BarDirection::Positive, BarDirection::Negative,
        BarDirection::Positive}));
    baselineDirections = BarPresentation::BuildBarBaselineDirections(
        changeRate.series, BarPresentation::BuildBarBaseline(
            changeRate.series, BaselineMode::Zero, 0));
    assert((baselineDirections.directions == std::vector<BarDirection>{
        BarDirection::Positive, BarDirection::Negative,
        BarDirection::Positive}));

    const auto droppedRate = DataTransform::BuildDisplayDataSeries(
        Series({{0, 0}, {1, 10}, {2, 0}, {3, 20}}),
        DataTransform::ValueMode::ChangeRate, 0);
    assert(droppedRate.valid && droppedRate.series.points.size() == 1);
    assert((droppedRate.sourceIndices == std::vector<size_t>{2}));
    baselineDirections = BarPresentation::BuildBarBaselineDirections(
        droppedRate.series, BarPresentation::BuildBarBaseline(
            droppedRate.series, BaselineMode::Zero, 0));
    assert(baselineDirections.valid &&
        baselineDirections.directions[0] == BarDirection::Negative);

    // RGB may be replaced, but raw observation-owned opacity must survive.
    constexpr uint32_t sourceColor = 0x123456;
    constexpr uint32_t positiveColor = 0x00AA00;
    constexpr uint32_t negativeColor = 0xAA0000;
    auto style = BarPresentation::ResolveBarPresentationStyle(
        BarColorMode::Series, BarDirection::Positive,
        sourceColor, 37, positiveColor, negativeColor);
    assert(style.color == sourceColor && style.opacity == 37);
    style = BarPresentation::ResolveBarPresentationStyle(
        BarColorMode::BaselineSign, BarDirection::Positive,
        sourceColor, 37, positiveColor, negativeColor);
    assert(style.color == positiveColor && style.opacity == 37);
    style = BarPresentation::ResolveBarPresentationStyle(
        BarColorMode::ChangeDirection, BarDirection::Negative,
        sourceColor, 64, positiveColor, negativeColor);
    assert(style.color == negativeColor && style.opacity == 64);
    style = BarPresentation::ResolveBarPresentationStyle(
        BarColorMode::BaselineSign, BarDirection::Neutral,
        sourceColor, 81, positiveColor, negativeColor);
    assert(style.color == sourceColor && style.opacity == 81);

    // The batch resolver is the single Formal/Preview authority. Semantic
    // modes replace RGB only; observation-owned opacity remains unchanged.
    const std::vector<BarPresentation::ResolvedBarStyle> sourceStyles{
        {0x111111, 23}, {0x222222, 47}, {0x333333, 89}};
    auto resolvedStyles = BarPresentation::BuildResolvedBarStyles(
        Series({{0, -10}, {1, 0}, {2, 20}}),
        BarPresentation::BuildBarBaseline(
            Series({{0, -10}, {1, 0}, {2, 20}}), BaselineMode::Zero, 0),
        BarColorMode::BaselineSign, sourceStyles, 0xFF0000, 0x0000FF);
    assert(resolvedStyles.size() == 3);
    assert(resolvedStyles[0].color == 0x0000FF && resolvedStyles[0].opacity == 23);
    assert(resolvedStyles[1].color == 0x222222 && resolvedStyles[1].opacity == 47);
    assert(resolvedStyles[2].color == 0xFF0000 && resolvedStyles[2].opacity == 89);

    resolvedStyles = BarPresentation::BuildResolvedBarStyles(
        Series({{0, -10}, {1, 0}, {2, 20}}),
        BarPresentation::BuildBarBaseline(
            Series({{0, -10}, {1, 0}, {2, 20}}), BaselineMode::Zero, 0),
        BarColorMode::Series, sourceStyles, 0xFF0000, 0x0000FF);
    assert(resolvedStyles.size() == sourceStyles.size());
    for (size_t index = 0; index < sourceStyles.size(); ++index)
    {
        assert(resolvedStyles[index].color == sourceStyles[index].color);
        assert(resolvedStyles[index].opacity == sourceStyles[index].opacity);
    }

    resolvedStyles = BarPresentation::BuildResolvedBarStyles(
        meanSeries,
        BarPresentation::BuildBarBaseline(meanSeries, BaselineMode::Mean, 0),
        BarColorMode::BaselineSign, sourceStyles, 0x00FF00, 0xFF00FF);
    assert(resolvedStyles.size() == 3);
    assert(resolvedStyles[0].color == 0xFF00FF);
    assert(resolvedStyles[1].color == 0x222222);
    assert(resolvedStyles[2].color == 0x00FF00);

    const std::vector<BarPresentation::ResolvedBarStyle> changeSourceStyles{
        {0x101010, 10}, {0x202020, 20}, {0x303030, 30}, {0x404040, 40}};
    resolvedStyles = BarPresentation::BuildResolvedBarStyles(
        previousSeries, previousBaseline, BarColorMode::ChangeDirection,
        changeSourceStyles, 0x00FF00, 0x0000FF);
    assert(resolvedStyles.size() == 4);
    assert(resolvedStyles[0].color == 0x101010 && resolvedStyles[0].opacity == 10);
    assert(resolvedStyles[1].color == 0x00FF00 && resolvedStyles[1].opacity == 20);
    assert(resolvedStyles[2].color == 0x0000FF && resolvedStyles[2].opacity == 30);
    assert(resolvedStyles[3].color == 0x00FF00 && resolvedStyles[3].opacity == 40);
    assert(BarPresentation::BuildResolvedBarStyles(previousSeries,
        previousBaseline, BarColorMode::ChangeDirection,
        std::span<const BarPresentation::ResolvedBarStyle>(changeSourceStyles.data(), 3),
        0x00FF00, 0x0000FF).empty());

    const std::vector<BarPresentation::ResolvedBarStyle> transformedStyles{
        {0xABC001, 31}, {0xABC002, 53}, {0xABC003, 79}};
    resolvedStyles = BarPresentation::BuildResolvedBarStyles(
        transformed.series,
        BarPresentation::BuildBarBaseline(transformed.series,
            BaselineMode::Zero, 0),
        BarColorMode::BaselineSign, transformedStyles,
        0x00FF00, 0xFF00FF);
    assert(resolvedStyles.size() == 3);
    assert(resolvedStyles[0].color == 0x00FF00 && resolvedStyles[0].opacity == 31);
    assert(resolvedStyles[1].color == 0xFF00FF && resolvedStyles[1].opacity == 53);
    assert(resolvedStyles[2].color == 0x00FF00 && resolvedStyles[2].opacity == 79);

    resolvedStyles = BarPresentation::BuildResolvedBarStyles(
        changeRate.series,
        BarPresentation::BuildBarBaseline(changeRate.series,
            BaselineMode::Zero, 0),
        BarColorMode::BaselineSign, transformedStyles,
        0x00FF00, 0xFF00FF);
    assert(resolvedStyles.size() == 3);
    assert(resolvedStyles[0].color == 0x00FF00 && resolvedStyles[0].opacity == 31);
    assert(resolvedStyles[1].color == 0xFF00FF && resolvedStyles[1].opacity == 53);
    assert(resolvedStyles[2].color == 0x00FF00 && resolvedStyles[2].opacity == 79);

    // Win32 COLORREF is 0x00BBGGRR; project/Host state is 0x00RRGGBB.
    assert(ColorCodec::ColorRefToInternalRgb(0x000000FF) == 0x00FF0000);
    assert(ColorCodec::ColorRefToInternalRgb(0x0000FF00) == 0x0000FF00);
    assert(ColorCodec::ColorRefToInternalRgb(0x00FF0000) == 0x000000FF);
    assert(ColorCodec::InternalRgbToColorRef(0x00FF0000) == 0x000000FF);
    assert(ColorCodec::InternalRgbToColorRef(0x0000FF00) == 0x0000FF00);
    assert(ColorCodec::InternalRgbToColorRef(0x000000FF) == 0x00FF0000);
    constexpr uint32_t arbitraryRgb = 0x0012A4EF;
    assert(ColorCodec::ColorRefToInternalRgb(
        ColorCodec::InternalRgbToColorRef(arbitraryRgb)) == arbitraryRgb);

    // FILTER_ITEM_COLOR uses canonical six-digit RRGGBB text. Digit-only
    // colors must be parsed as hex rather than decimal.
    assert(ColorCodec::FormatHostColorRRGGBB(0x00FF0000) == "FF0000");
    assert(ColorCodec::FormatHostColorRRGGBB(0x0000FF00) == "00FF00");
    assert(ColorCodec::FormatHostColorRRGGBB(0x000000FF) == "0000FF");
    uint32_t hostColor = 0;
    assert(ColorCodec::ParseHostColorRRGGBB(L"FF0000", hostColor) && hostColor == 0x00FF0000);
    assert(ColorCodec::ParseHostColorRRGGBB(L"00FF00", hostColor) && hostColor == 0x0000FF00);
    assert(ColorCodec::ParseHostColorRRGGBB(L"0000FF", hostColor) && hostColor == 0x000000FF);

    // Classification remains final-state semantic throughout Grow.
    const auto animatedGeometry = BarPresentation::BuildBarValueGeometry(90, 120);
    assert(BarPresentation::ClassifyBarBaselineDirection(animatedGeometry) ==
        BarDirection::Negative);
    for (double progress : {0.0, 0.25, 0.5, 0.75, 1.0})
    {
        (void)BarPresentation::InterpolateBarValue(animatedGeometry, progress);
        assert(BarPresentation::ClassifyBarBaselineDirection(animatedGeometry) ==
            BarDirection::Negative);
    }

    const auto empty = BarPresentation::BuildBarBaseline(
        {}, BaselineMode::PreviousValue, 0);
    assert(empty.valid && empty.baselineValues.empty());
    AssertBaselines(BarPresentation::BuildBarBaseline(
        Series({{42, 7}}), BaselineMode::PreviousValue, 0),
        BaselineMode::PreviousValue, {7});
    AssertBaselines(BarPresentation::BuildBarBaseline(
        Series({{0, 5}, {1, 5}}), BaselineMode::Mean, 0),
        BaselineMode::Mean, {5, 5});
    assert(!BarPresentation::BuildBarBaseline(Series({{0, 1}}),
        BaselineMode::Custom, std::numeric_limits<double>::quiet_NaN()).valid);
    assert(!BarPresentation::BuildBarBaseline(Series({{0, 1}}),
        BaselineMode::Custom, std::numeric_limits<double>::infinity()).valid);
    assert(!BarPresentation::BuildBarBaseline(
        Series({{0, std::numeric_limits<double>::infinity()}}),
        BaselineMode::Zero, 0).valid);
    assert(!BarPresentation::BuildBarScaleDomain({1, 2}, {0}).valid);
    assert(!BarPresentation::BuildBarValueGeometry(
        std::numeric_limits<double>::quiet_NaN(), 0).valid);
    assert(!BarPresentation::BuildBarBaselineDirections(
        Series({{0, 1}, {1, 2}}),
        BarPresentation::BuildBarBaseline(
            Series({{0, 1}}), BaselineMode::Zero, 0)).valid);

    return 0;
}
