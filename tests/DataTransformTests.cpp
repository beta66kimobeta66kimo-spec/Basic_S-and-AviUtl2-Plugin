#include "DataTransform.h"
#include "ObservationStyle.h"
#include "Statistics.h"

#include <cassert>
#include <cmath>
#include <limits>

namespace
{
using DataModel::DataSeries;
using DataTransform::DataTransformResult;
using DataTransform::ValueMode;
using DataTransform::BuildDisplayDataSeries;
using DataTransform::SupportsValueTransform;
using DataTransform::ValueModeFromHostValue;
using DataTransform::ValueModeToHostValue;

DataSeries Series(std::initializer_list<DataModel::DataPoint> points)
{
    return {std::vector<DataModel::DataPoint>(points)};
}

bool Near(double left, double right, double tolerance = 1.0e-9)
{
    return std::abs(left - right) <= tolerance;
}

void AssertValues(const DataTransformResult& result,
    std::initializer_list<double> expected)
{
    assert(result.valid && result.series.points.size() == expected.size());
    std::size_t index = 0;
    for (const double value : expected)
        assert(Near(result.series.points[index++].y, value, 1.0e-7));
}

struct StylePoint
{
    float value = 0.0f;
    uint32_t color = 0;
    int opacity = 100;
};
}

int main()
{
    const DataSeries ordinal = Series({{0, 10}, {1, 20}, {2, 30}});
    const auto raw = TransformDataSeries(ordinal, ValueMode::RawValue);
    AssertValues(raw, {10, 20, 30});
    assert(raw.series.points[0].x == 0 && raw.series.points[2].x == 2);
    assert((raw.sourceIndices == std::vector<std::size_t>{0, 1, 2}));

    const auto difference = TransformDataSeries(
        Series({{0, 100}, {1, 120}, {2, 90}, {3, 135}, {4, 150}}),
        ValueMode::Difference);
    AssertValues(difference, {20, -30, 45, 15});
    assert((difference.sourceIndices == std::vector<std::size_t>{1, 2, 3, 4}));
    assert(difference.series.points.front().x == 1);

    const auto explicitDifference = TransformDataSeries(
        Series({{0, 5}, {10, 8}, {100, 20}}), ValueMode::Difference);
    AssertValues(explicitDifference, {3, 12});
    assert(explicitDifference.series.points[0].x == 10 &&
        explicitDifference.series.points[1].x == 100);

    const auto rates = TransformDataSeries(
        Series({{0, 100}, {1, 120}, {2, 90}, {3, 135}, {4, 150}}),
        ValueMode::ChangeRate);
    AssertValues(rates, {20, -25, 50, 11.11111111111111});

    const auto zeroDenominator = TransformDataSeries(
        Series({{0, 0}, {1, 10}, {2, 20}}), ValueMode::ChangeRate);
    AssertValues(zeroDenominator, {100});
    assert((zeroDenominator.sourceIndices == std::vector<std::size_t>{2}));

    const auto repeatedZero = TransformDataSeries(
        Series({{0, 0}, {1, 10}, {2, 0}, {3, 20}}), ValueMode::ChangeRate);
    AssertValues(repeatedZero, {-100});
    assert((repeatedZero.sourceIndices == std::vector<std::size_t>{2}));

    const auto negative = TransformDataSeries(
        Series({{0, -100}, {1, -50}, {2, -150}}), ValueMode::ChangeRate);
    AssertValues(negative, {-50, 200});

    const auto fromMean = TransformDataSeries(ordinal, ValueMode::DifferenceFromMean);
    AssertValues(fromMean, {-10, 0, 10});
    assert((fromMean.sourceIndices == std::vector<std::size_t>{0, 1, 2}));

    const DataSeries unsorted = Series({{0, 100}, {10, 120}, {5, 90}, {5, 95}});
    const auto unsortedDifference = TransformDataSeries(unsorted, ValueMode::Difference);
    AssertValues(unsortedDifference, {20, -30, 5});
    assert(unsortedDifference.series.points[0].x == 10 &&
        unsortedDifference.series.points[1].x == 5 &&
        unsortedDifference.series.points[2].x == 5);

    const DataSeries one = Series({{7, 42}});
    assert(TransformDataSeries(one, ValueMode::RawValue).series.points.size() == 1);
    assert(TransformDataSeries(one, ValueMode::Difference).valid &&
        TransformDataSeries(one, ValueMode::Difference).series.points.empty());
    assert(TransformDataSeries(one, ValueMode::ChangeRate).valid &&
        TransformDataSeries(one, ValueMode::ChangeRate).series.points.empty());
    AssertValues(TransformDataSeries(one, ValueMode::DifferenceFromMean), {0});

    assert(!TransformDataSeries({}, ValueMode::RawValue).valid);
    assert(!TransformDataSeries(Series({{0, std::numeric_limits<double>::infinity()}}),
        ValueMode::RawValue).valid);
    assert(!TransformDataSeries(Series({{std::numeric_limits<double>::quiet_NaN(), 1}}),
        ValueMode::RawValue).valid);
    assert(!TransformDataSeries(ordinal, static_cast<ValueMode>(99)).valid);

    // Stable Host codec and chart applicability. Invalid persisted values
    // safely preserve the backward-compatible Raw mode.
    assert(ValueModeFromHostValue(0) == ValueMode::RawValue);
    assert(ValueModeFromHostValue(1) == ValueMode::Difference);
    assert(ValueModeFromHostValue(2) == ValueMode::ChangeRate);
    assert(ValueModeFromHostValue(3) == ValueMode::DifferenceFromMean);
    assert(ValueModeFromHostValue(-1) == ValueMode::RawValue);
    assert(ValueModeFromHostValue(99) == ValueMode::RawValue);
    assert(ValueModeToHostValue(ValueMode::RawValue) == 0);
    assert(ValueModeToHostValue(ValueMode::Difference) == 1);
    assert(ValueModeToHostValue(ValueMode::ChangeRate) == 2);
    assert(ValueModeToHostValue(ValueMode::DifferenceFromMean) == 3);
    assert(SupportsValueTransform(0) && SupportsValueTransform(1) &&
        SupportsValueTransform(2));
    assert(!SupportsValueTransform(3) && !SupportsValueTransform(4));

    // The shared display adapter is the single Formal/Preview authority.
    const DataSeries pipelineSource = Series({{0, 100}, {10, 120}, {100, 90}});
    const auto displayDifference = BuildDisplayDataSeries(
        pipelineSource, ValueMode::Difference, 1);
    AssertValues(displayDifference, {20, -30});
    assert((displayDifference.sourceIndices == std::vector<std::size_t>{1, 2}));
    assert(displayDifference.series.points[0].x == 10 &&
        displayDifference.series.points[1].x == 100);
    const StatisticsSummary displayStatistics = CalculateStatisticsSummary(
        DataModel::ProjectYValuesToFloat(displayDifference.series));
    assert(displayStatistics.count == 2 && Near(displayStatistics.mean, -5.0));

    // Polar/Box Plot remain raw even when a transformed mode is requested.
    for (const int chartType : {3, 4})
    {
        const auto rawOnly = BuildDisplayDataSeries(
            pipelineSource, ValueMode::Difference, chartType);
        AssertValues(rawOnly, {100, 120, 90});
        assert(rawOnly.mode == ValueMode::RawValue);
        assert((rawOnly.sourceIndices == std::vector<std::size_t>{0, 1, 2}));
    }

    // Valid empty transforms never fall back to raw or fabricate zero.
    const auto emptyDisplay = BuildDisplayDataSeries(one, ValueMode::Difference, 0);
    assert(emptyDisplay.valid && emptyDisplay.series.points.empty() &&
        emptyDisplay.sourceIndices.empty());

    const double maximum = (std::numeric_limits<double>::max)();
    const auto overflowDifference = TransformDataSeries(
        Series({{0, -maximum}, {1, maximum}, {2, maximum - 1}}), ValueMode::Difference);
    assert(overflowDifference.valid && overflowDifference.series.points.size() == 1);
    assert(overflowDifference.sourceIndices[0] == 2 &&
        std::isfinite(overflowDifference.series.points[0].y));

    const auto nearZero = TransformDataSeries(
        Series({{0, 1.0e-300}, {1, 2.0e-300}}), ValueMode::ChangeRate);
    AssertValues(nearZero, {100});

    // Display geometry uses displayIndex, while observation-owned style uses
    // the raw identity recorded in sourceIndices.  Formal and Preview call the
    // same resolver, so these cases protect both paths.
    const std::vector<StylePoint> rawStyles{
        {100.0f, 0x00111111, 10}, {120.0f, 0x00222222, 20},
        {90.0f, 0x00333333, 30}, {135.0f, 0x00444444, 40}};
    ColorRules::ColorRuleState customColor;
    customColor.mode = ColorRules::ColorMode::Custom;
    ColorRules::OpacityRuleState customOpacity;
    customOpacity.mode = ColorRules::OpacityMode::Custom;
    std::vector<ObservationStyle::ResolvedStyle> styles;

    assert(ObservationStyle::BuildDisplayStyles(customColor, customOpacity,
        rawStyles, 4, {0, 1, 2, 3}, styles));
    assert(styles.size() == 4 && styles[0].sourceIndex == 0 &&
        styles[3].sourceIndex == 3 && styles[0].opacity == 10 &&
        styles[3].opacity == 40);

    assert(ObservationStyle::BuildDisplayStyles(customColor, customOpacity,
        rawStyles, 3, {1, 2, 3}, styles));
    assert(styles.size() == 3 && styles[0].color == 0x00222222 &&
        styles[0].opacity == 20 && styles[1].opacity == 30 &&
        styles[2].opacity == 40);

    ColorRules::OpacityRuleState indexedOpacity;
    indexedOpacity.mode = ColorRules::OpacityMode::ByIndex;
    indexedOpacity.indexStartOpacity = 10;
    indexedOpacity.indexEndOpacity = 40;
    assert(ObservationStyle::BuildDisplayStyles(customColor, indexedOpacity,
        rawStyles, 3, {1, 2, 3}, styles));
    assert(styles[0].opacity == 20 && styles[1].opacity == 30 &&
        styles[2].opacity == 40);

    const std::vector<StylePoint> droppedStyles{
        {0.0f, 0x00111111, 10}, {10.0f, 0x00222222, 20},
        {0.0f, 0x00333333, 30}, {20.0f, 0x00444444, 40}};
    assert(ObservationStyle::BuildDisplayStyles(customColor, customOpacity,
        droppedStyles, 1, {2}, styles));
    assert(styles.size() == 1 && styles[0].sourceIndex == 2 &&
        styles[0].color == 0x00333333 && styles[0].opacity == 30);

    assert(ObservationStyle::BuildDisplayStyles(customColor, customOpacity,
        rawStyles, 0, {}, styles) && styles.empty());
    assert(!ObservationStyle::BuildDisplayStyles(customColor, customOpacity,
        rawStyles, 2, {1}, styles) && styles.empty());
    assert(!ObservationStyle::BuildDisplayStyles(customColor, customOpacity,
        rawStyles, 1, {4}, styles) && styles.empty());
    std::size_t mappedSource = 99;
    assert(ObservationStyle::ResolveSourceObservationIndex(
        1, 3, {1, 2, 3}, rawStyles.size(), mappedSource) &&
        mappedSource == 2);
    assert(!ObservationStyle::ResolveSourceObservationIndex(
        3, 3, {1, 2, 3}, rawStyles.size(), mappedSource));

    // Reproduce the Runtime dataset scale: all five opacity rules that depend
    // on row identity/order must produce one style per display observation,
    // even when a transform drops rows.
    DataSeries fortyNineSeries;
    std::vector<StylePoint> fortyNineStyles;
    for (std::size_t index = 0; index < 49; ++index)
    {
        const float value = index % 7 == 0 ? 0.0f
            : static_cast<float>(index + 1);
        fortyNineSeries.points.push_back(
            {static_cast<double>(index), static_cast<double>(value)});
        fortyNineStyles.push_back({value,
            static_cast<uint32_t>((index * 0x0003070Bu) & 0x00FFFFFFu),
            static_cast<int>((index * 13) % 101)});
    }

    const ColorRules::OpacityMode opacityModes[] = {
        ColorRules::OpacityMode::Custom,
        ColorRules::OpacityMode::Unified,
        ColorRules::OpacityMode::ByIndex,
        ColorRules::OpacityMode::ByValue,
        ColorRules::OpacityMode::CenterEmphasis,
        ColorRules::OpacityMode::EdgeEmphasis};
    const ValueMode valueModes[] = {ValueMode::RawValue,
        ValueMode::Difference, ValueMode::ChangeRate,
        ValueMode::DifferenceFromMean};
    for (const ValueMode valueMode : valueModes)
    {
        const DataTransformResult display = TransformDataSeries(
            fortyNineSeries, valueMode);
        assert(display.valid);
        for (const ColorRules::OpacityMode opacityMode : opacityModes)
        {
            ColorRules::OpacityRuleState rule;
            rule.mode = opacityMode;
            rule.indexStartOpacity = 7;
            rule.indexEndOpacity = 93;
            rule.valueMinOpacity = 11;
            rule.valueMaxOpacity = 89;
            rule.centerOpacity = 95;
            rule.edgeOpacity = 15;
            assert(ObservationStyle::BuildDisplayStyles(customColor, rule,
                fortyNineStyles, display.series.points.size(),
                display.sourceIndices, styles));
            assert(styles.size() == display.series.points.size());
            for (std::size_t displayIndex = 0;
                displayIndex < styles.size(); ++displayIndex)
            {
                assert(styles[displayIndex].sourceIndex ==
                    display.sourceIndices[displayIndex]);
                assert(styles[displayIndex].sourceIndex <
                    fortyNineStyles.size());
            }
        }
    }

    // Palette storage has five entries but supports arbitrary observation
    // counts through the established modulo contract.
    ColorRules::ColorRuleState paletteColor;
    paletteColor.mode = ColorRules::ColorMode::Palette;
    const DataTransformResult rawFortyNine = TransformDataSeries(
        fortyNineSeries, ValueMode::RawValue);
    assert(ObservationStyle::BuildDisplayStyles(paletteColor, indexedOpacity,
        fortyNineStyles, rawFortyNine.series.points.size(),
        rawFortyNine.sourceIndices, styles));
    assert(styles.size() == 49 && styles[0].color == styles[5].color &&
        styles[1].color == styles[6].color);

    // Bar, Line and Scatter use the same consumer preparation contract.
    for (const int chartType : {0, 1, 2})
    {
        const DataTransformResult display = BuildDisplayDataSeries(
            fortyNineSeries, ValueMode::Difference, chartType);
        assert(display.valid &&
            ObservationStyle::BuildDisplayStyles(customColor, indexedOpacity,
                fortyNineStyles, display.series.points.size(),
                display.sourceIndices, styles));
        assert(styles.size() == display.series.points.size());
    }

    return 0;
}
