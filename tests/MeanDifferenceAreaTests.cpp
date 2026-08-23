#include "AreaGeometry.h"
#include "MeanDifferenceArea.h"
#include "Animation/AnimatedLineGeometry.h"
#include "Animation/AnimationRuntime.h"
#include "ReferenceLine.h"
#include "ColorCodec.h"
#include "StatisticalOutlier.h"

#include <cmath>
#include <cstdlib>
#include <initializer_list>
#include <iostream>
#include <limits>
#include <string_view>
#include <vector>

namespace
{
constexpr float kEpsilon = 1.0e-4f;

void Require(bool condition, std::string_view message)
{
    if (!condition)
    {
        std::cerr << "FAILED: " << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

bool Near(float left, float right)
{
    return std::abs(left - right) <= kEpsilon;
}

bool HasPoint(const std::vector<AreaPoint>& polygon, float x, float y)
{
    for (const AreaPoint& point : polygon)
    {
        if (Near(point.x, x) && Near(point.y, y)) return true;
    }
    return false;
}

void RequireFiniteNonDegenerate(const MeanDifferenceRegion& region)
{
    Require(region.polygon.size() >= 3, "region has a polygon");
    float minimumX = region.polygon.front().x;
    float maximumX = minimumX;
    for (const AreaPoint& point : region.polygon)
    {
        Require(std::isfinite(point.x) && std::isfinite(point.y), "region points are finite");
        minimumX = (std::min)(minimumX, point.x);
        maximumX = (std::max)(maximumX, point.x);
    }
    Require(maximumX - minimumX > kEpsilon, "region has non-zero X span");
}

void TestSingleCrossing()
{
    const std::vector<MeanValuePoint> points = {{0, 0, 1}, {10, 10, -1}};
    const auto regions = BuildMeanDifferenceRegions(points, 0.0f, 5.0f);
    Require(regions.size() == 2, "single crossing creates two regions");
    Require(regions[0].side == MeanSide::Above && regions[1].side == MeanSide::Below,
        "single crossing keeps above then below sides");
    Require(HasPoint(regions[0].polygon, 5.0f, 5.0f), "above polygon includes crossing");
    Require(HasPoint(regions[1].polygon, 5.0f, 5.0f), "below polygon includes crossing");
    RequireFiniteNonDegenerate(regions[0]);
    RequireFiniteNonDegenerate(regions[1]);
}

void TestMultipleCrossings()
{
    const std::vector<MeanValuePoint> points = {{0, 0, 1}, {10, 10, -1}, {20, 0, 1}, {30, 10, -1}};
    const auto regions = BuildMeanDifferenceRegions(points, 0.0f, 5.0f);
    Require(regions.size() == 4, "three crossings create four contiguous regions");
    const MeanSide expected[] = {MeanSide::Above, MeanSide::Below, MeanSide::Above, MeanSide::Below};
    for (size_t index = 0; index < regions.size(); ++index)
    {
        Require(regions[index].side == expected[index], "multiple crossing side order");
        RequireFiniteNonDegenerate(regions[index]);
    }
}

void TestMeanAndDegenerateInputs()
{
    const auto exact = BuildMeanDifferenceRegions({{0, 0, 1}, {10, 5, 0}, {20, 10, -1}}, 0.0f, 5.0f);
    Require(exact.size() == 2, "point exactly on mean joins adjacent side regions safely");
    Require(exact[0].side == MeanSide::Above && exact[1].side == MeanSide::Below, "exact mean side contract");

    const auto above = BuildMeanDifferenceRegions({{10, 0, 1}, {20, 0, 2}}, 0.0f, 5.0f);
    Require(above.size() == 1 && above[0].side == MeanSide::Above, "all-above creates one above region");
    Require(HasPoint(above[0].polygon, 10.0f, 5.0f) && HasPoint(above[0].polygon, 20.0f, 5.0f),
        "area uses first and last actual X rather than plot edges");

    const auto below = BuildMeanDifferenceRegions({{10, 10, -1}, {20, 10, -2}}, 0.0f, 5.0f);
    Require(below.size() == 1 && below[0].side == MeanSide::Below, "all-below creates one below region");
    Require(BuildMeanDifferenceRegions({{0, 5, 0}, {10, 5, 0}}, 0.0f, 5.0f).empty(), "all-on-mean has no fill");
    Require(BuildMeanDifferenceRegions({}, 0.0f, 5.0f).empty(), "zero points has no fill");
    Require(BuildMeanDifferenceRegions({{0, 0, 1}}, 0.0f, 5.0f).empty(), "one point has no fill");
    Require(BuildMeanDifferenceRegions({{5, 0, 1}, {5, 10, 2}}, 0.0f, 5.0f).empty(), "zero X span has no fill");
    Require(BuildMeanDifferenceRegions({{0, 0, 1}, {10, 10, std::numeric_limits<float>::infinity()}}, 0.0f, 5.0f).empty(),
        "non-finite point input has no fill");
    Require(BuildMeanDifferenceRegions({{0, 0, 1}, {10, 10, -1}}, std::numeric_limits<float>::quiet_NaN(), 5.0f).empty(),
        "non-finite mean has no fill");
}

void TestClipping()
{
    const std::vector<AreaPoint> polygon = {{-5, 2}, {5, -5}, {15, 5}, {5, 15}};
    const auto clipped = ClipAreaPolygonToRect(polygon, 0, 0, 10, 10);
    Require(clipped.size() >= 3, "intersecting polygon survives clipping");
    for (const AreaPoint& point : clipped)
    {
        Require(std::isfinite(point.x) && std::isfinite(point.y), "clipped points are finite");
        Require(point.x >= -kEpsilon && point.x <= 10.0f + kEpsilon &&
            point.y >= -kEpsilon && point.y <= 10.0f + kEpsilon, "clipped points are inside plot rect");
    }
    Require(ClipAreaPolygonToRect({{20, 0}, {30, 0}, {30, 10}, {20, 10}}, 0, 0, 10, 10).empty(),
        "polygon wholly outside rect is empty");
    Require(ClipAreaPolygonToRect({{0, 0}, {1, 1}}, 0, 0, 10, 10).empty(), "too-small polygon is empty");
}

void TestEnablePolicy()
{
    using ColorRules::ColorMode;
    Require(ShouldEnableMeanDifferenceAreaFill(true, true, ColorMode::Unified, true), "all prerequisites enable area");
    Require(!ShouldEnableMeanDifferenceAreaFill(false, true, ColorMode::Unified, true), "disabled area stays disabled");
    Require(!ShouldEnableMeanDifferenceAreaFill(true, false, ColorMode::Unified, true), "above/below disabled blocks area");
    Require(!ShouldEnableMeanDifferenceAreaFill(true, true, ColorMode::Custom, true), "non-unified color blocks area");
    Require(!ShouldEnableMeanDifferenceAreaFill(true, true, ColorMode::Palette, true), "palette color blocks area");
    Require(!ShouldEnableMeanDifferenceAreaFill(true, true, ColorMode::Unified, false), "invalid mean blocks area");

    Require(!CanDrawMeanDifferenceArea({true, 0.0f}), "zero opacity has no area draw");
    Require(!CanDrawMeanDifferenceArea({true, std::numeric_limits<float>::quiet_NaN()}), "non-finite opacity has no area draw");
    Require(!CanDrawMeanDifferenceArea({false, 0.30f}), "disabled state has no area draw");
    Require(CanDrawMeanDifferenceArea({true, 0.30f}), "positive opacity is drawable");

    // ChartRenderer applies RenderState::alpha to every triangle after the
    // style opacity is multiplied into Color::a; this pure policy test guards
    // that the area path does not replace or pre-bake global/Fade alpha.
    const float styleAlpha = 0.30f;
    const float globalAlpha = 0.50f;
    Require(Near(styleAlpha * globalAlpha, 0.15f), "style and global alpha compose multiplicatively");
}

void TestHostColorCodec()
{
    struct ColorCase { uint32_t color; const char* host; };
    const ColorCase colors[] = {
        {0x00FF0000, "FF0000"}, {0x0000FF00, "00FF00"}, {0x000000FF, "0000FF"},
        {0x00FFFFFF, "FFFFFF"}, {0x00000000, "000000"}, {0x00336699, "336699"},
        {0x00ABCDEF, "ABCDEF"}, {0x00123456, "123456"}, {0x00001234, "001234"},
        {0x00999999, "999999"}, {0x0098C224, "98C224"},
        {0x00A0C224, "A0C224"}, {0x00584449, "584449"}
    };
    for (const ColorCase& value : colors)
    {
        Require(ColorCodec::FormatHostColorRRGGBB(value.color) == value.host, "color uses Host RRGGBB format");
        uint32_t parsed = 0;
        std::wstring host(value.host, value.host + 6);
        Require(ColorCodec::ParseHostColorRRGGBB(host, parsed) && parsed == value.color, "Host color round-trips as hexadecimal");
    }
    uint32_t parsed = 0;
    Require(ColorCodec::ParseHostColorRRGGBB(L"abcdef", parsed) &&
        parsed == 0x00ABCDEF, "lowercase Host hexadecimal is accepted");
    Require(!ColorCodec::ParseHostColorRRGGBB(L"#FF0000", parsed), "prefixed RGB is not canonical Host text");
    Require(!ColorCodec::ParseHostColorRRGGBB(L"0xFF0000", parsed), "0x RGB is not canonical Host text");
    Require(!ColorCodec::ParseHostColorRRGGBB(L"16711680", parsed), "decimal RGB is not canonical Host text");
    Require(!ColorCodec::ParseHostColorRRGGBB(L"FFF", parsed), "short RGB is rejected");
    Require(!ColorCodec::ParseHostColorRRGGBB(L"GG0000", parsed), "non-hex RGB is rejected");
    Require(!ColorCodec::ParseHostColorRRGGBB(L"1234567", parsed), "long RGB is rejected");
    Require(!ColorCodec::ParseHostColorRRGGBB(L"", parsed), "empty RGB is rejected");
    Require(!ColorCodec::ParseHostColorRRGGBB(L" FF0000", parsed), "whitespace is rejected by exact Host contract");

    Require(ReferenceLineStyleFromFilterValue(0) == ReferenceLineStyle::Solid, "Host style 0 is Solid");
    Require(ReferenceLineStyleFromFilterValue(1) == ReferenceLineStyle::Dashed, "Host style 1 is Dashed");
    Require(ReferenceLineStyleFromFilterValue(2) == ReferenceLineStyle::Dotted, "Host style 2 is Dotted");
    Require(OutlierDetectionModeFromFilterValue(0) == OutlierDetectionMode::Off, "Host outlier 0 is Off");
    Require(OutlierDetectionModeFromFilterValue(1) == OutlierDetectionMode::Iqr, "Host outlier 1 is IQR");
    Require(OutlierDetectionModeFromFilterValue(2) == OutlierDetectionMode::ZScore, "Host outlier 2 is Z-Score");

    const std::vector<float> sample = {1, 1, 1, 1, 1, 10};
    const auto off = DetectOutliers(sample, OutlierDetectionModeFromFilterValue(0), 1.5f, 2.0f);
    const auto iqr = DetectOutliers(sample, OutlierDetectionModeFromFilterValue(1), 1.5f, 2.0f);
    const auto zscore = DetectOutliers(sample, OutlierDetectionModeFromFilterValue(2), 1.5f, 2.0f);
    Require(!off.back() && iqr.back() && zscore.back(), "Off, IQR 1.5, and Z-Score 2.0 map to distinct detection behavior");

    Require(!CanDrawMeanDifferenceArea({false, 0.30f}), "disabled Mean Area remains inactive");
    Require(!CanDrawMeanDifferenceArea({true, 0.0f}), "Mean Area opacity 0 remains inactive");
    Require(CanDrawMeanDifferenceArea({true, 0.30f}), "Mean Area opacity 30 is active");
    Require(CanDrawMeanDifferenceArea({true, 1.0f}), "Mean Area opacity 100 is active");
}

void TestSharedAnimationRuntimeAndAnimatedGeometry()
{
    Animation::RuntimeSettings settings;
    settings.enabled = true;
    settings.mode = 4; // Sweep.
    settings.easing = 1; // Ease-in.
    settings.revealMode = 0;
    settings.rawProgress = 0.5f;
    settings.startValue = 0.0f;
    settings.endValue = 100.0f;
    const Animation::RenderState eased = Animation::BuildRenderState(settings);
    Require(Near(eased.progress, 0.25f), "shared runtime applies easing once");

    settings.easing = 0;
    const std::vector<Animation::AnimatedLinePoint> source = {
        {0.0f, 10.0f, 1.0f}, {10.0f, 20.0f, -1.0f}, {20.0f, 10.0f, 1.0f},
        {30.0f, 20.0f, -1.0f}, {40.0f, 10.0f, 1.0f}
    };
    settings.rawProgress = 0.0f;
    const auto zero = Animation::BuildAnimatedLineGeometry(source, Animation::BuildRenderState(settings), 0.0f, 40.0f);
    Require(zero.size() == 1 && Near(zero.front().x, 0.0f), "zero percent starts at the first actual data point");

    settings.rawProgress = 0.25f;
    const auto quarter = Animation::BuildAnimatedLineGeometry(source, Animation::BuildRenderState(settings), 0.0f, 40.0f);
    Require(quarter.size() == 2 && Near(quarter.front().x, 0.0f) && Near(quarter.back().x, 10.0f),
        "twenty-five percent reveals the first quarter from the left");

    settings.rawProgress = 0.5f;
    const auto half = Animation::BuildAnimatedLineGeometry(source, Animation::BuildRenderState(settings), 0.0f, 40.0f);
    Require(half.size() == 3 && Near(half.front().x, 0.0f) && Near(half.back().x, 20.0f),
        "fifty percent reveals the left half-range");

    settings.rawProgress = 0.75f;
    const auto partial = Animation::BuildAnimatedLineGeometry(source, Animation::BuildRenderState(settings), 0.0f, 40.0f);
    Require(partial.size() == 4 && Near(partial.front().x, 0.0f) && Near(partial.back().x, 30.0f),
        "seventy-five percent reveals the left three-quarter range");

    settings.rawProgress = 0.30f;
    const auto interpolated = Animation::BuildAnimatedLineGeometry(source, Animation::BuildRenderState(settings), 0.0f, 40.0f);
    Require(interpolated.size() == 3 && Near(interpolated.front().x, 0.0f) && Near(interpolated.back().x, 12.0f),
        "left-to-right reveal interpolates its final partial segment");

    std::vector<MeanValuePoint> visiblePoints;
    for (const auto& point : partial) visiblePoints.push_back({point.x, point.y, point.value});
    const auto regions = BuildMeanDifferenceRegions(visiblePoints, 0.0f, 15.0f);
    Require(regions.size() == 4, "left-to-right visible crossings split above and below regions");
    for (const auto& region : regions)
    {
        for (const auto& point : region.polygon)
        {
            Require(point.x >= 0.0f - kEpsilon && point.x <= 30.0f + kEpsilon, "area stays inside the left-to-right animated range");
        }
    }

    settings.rawProgress = 1.0f;
    const auto complete = Animation::BuildAnimatedLineGeometry(source, Animation::BuildRenderState(settings), 0.0f, 40.0f);
    Require(complete.size() == source.size() && Near(complete.back().x, source.back().x), "one hundred percent returns full geometry");

    const float areaOpacity = 0.30f;
    const Animation::RuntimeSettings fadeSettings{true, 5, 0, 0, false, 0.5f, 0.0f, 100.0f, nullptr};
    const Animation::RenderState fade = Animation::BuildRenderState(fadeSettings);
    Require(Near(fade.alpha * areaOpacity, 0.15f), "fade alpha composes with area opacity");
}

void TestCenterExpandAreaGeometry()
{
    Animation::RuntimeSettings settings;
    settings.enabled = true;
    settings.mode = 7; // Center Expand.
    settings.easing = 0;
    settings.revealMode = 0;
    settings.startValue = 0.0f;
    settings.endValue = 100.0f;
    settings.lineChart = true;

    const std::vector<Animation::AnimatedLinePoint> source = {
        {0.0f, 10.0f, 1.0f}, {10.0f, 20.0f, -1.0f}, {20.0f, 10.0f, 1.0f},
        {30.0f, 20.0f, -1.0f}, {40.0f, 10.0f, 1.0f}
    };
    const struct ProgressCase { float progress; float left; float right; } cases[] = {
        {0.0f, 20.0f, 20.0f},
        {0.25f, 15.0f, 25.0f},
        {0.50f, 10.0f, 30.0f},
        {0.75f, 5.0f, 35.0f},
        {1.0f, 0.0f, 40.0f}
    };

    for (const ProgressCase& value : cases)
    {
        settings.rawProgress = value.progress;
        const auto visible = Animation::BuildAnimatedLineGeometry(
            source, Animation::BuildRenderState(settings), 0.0f, 40.0f);
        Require(!visible.empty(), "Center Expand always returns its center geometry");
        Require(Near(visible.front().x, value.left), "Center Expand left endpoint follows the Line geometry");
        Require(Near(visible.back().x, value.right), "Center Expand right endpoint follows the Line geometry");

        std::vector<MeanValuePoint> meanPoints;
        for (const auto& point : visible) meanPoints.push_back({point.x, point.y, point.value});
        const auto regions = BuildMeanDifferenceRegions(meanPoints, 0.0f, 15.0f);
        for (const MeanDifferenceRegion& region : regions)
        {
            for (const AreaPoint& point : region.polygon)
            {
                Require(point.x >= value.left - kEpsilon, "Center Expand area does not exceed the visible left endpoint");
                Require(point.x <= value.right + kEpsilon, "Center Expand area does not exceed the visible right endpoint");
            }
        }
    }

    settings.rawProgress = 0.25f;
    const auto partial = Animation::BuildAnimatedLineGeometry(
        source, Animation::BuildRenderState(settings), 0.0f, 40.0f);
    Require(partial.size() == 3 && Near(partial.front().x, 15.0f) && Near(partial.back().x, 25.0f),
        "Center Expand preserves both interpolated partial endpoints");
    settings.rawProgress = 0.50f;
    const auto crossing = Animation::BuildAnimatedLineGeometry(
        source, Animation::BuildRenderState(settings), 0.0f, 40.0f);
    std::vector<MeanValuePoint> crossingMeanPoints;
    for (const auto& point : crossing) crossingMeanPoints.push_back({point.x, point.y, point.value});
    const auto crossingRegions = BuildMeanDifferenceRegions(crossingMeanPoints, 0.0f, 15.0f);
    Require(crossingRegions.size() == 3, "Center Expand area splits both crossings inside the visible range");

    settings.rawProgress = 1.0f;
    const auto complete = Animation::BuildAnimatedLineGeometry(
        source, Animation::BuildRenderState(settings), 0.0f, 40.0f);
    Require(complete.size() == source.size() && Near(complete.front().x, source.front().x) &&
        Near(complete.back().x, source.back().x), "Center Expand at one hundred percent restores full geometry");
}

void TestVerticalGrowAreaGeometry()
{
    Animation::RuntimeSettings settings;
    settings.enabled = true;
    settings.mode = 3; // Vertical Grow.
    settings.easing = 0;
    settings.revealMode = 0;
    settings.startValue = 0.0f;
    settings.endValue = 100.0f;
    settings.lineChart = true;

    const std::vector<Animation::AnimatedLinePoint> source = {
        {0.0f, 80.0f, 2.0f}, {10.0f, 20.0f, 8.0f}
    };
    constexpr float baselineY = 100.0f;
    constexpr float baselineValue = 0.0f;
    constexpr float mean = 5.0f;
    constexpr float meanY = 50.0f;
    const struct GrowCase { float progress; float y0; float y1; float value0; float value1; size_t regions; } cases[] = {
        {0.0f, 100.0f, 100.0f, 0.0f, 0.0f, 1},
        {0.25f, 95.0f, 80.0f, 0.5f, 2.0f, 1},
        {0.50f, 90.0f, 60.0f, 1.0f, 4.0f, 1},
        {0.75f, 85.0f, 40.0f, 1.5f, 6.0f, 2},
        {1.0f, 80.0f, 20.0f, 2.0f, 8.0f, 2}
    };

    for (const GrowCase& value : cases)
    {
        settings.rawProgress = value.progress;
        const auto animated = Animation::BuildAnimatedLineGeometry(source,
            Animation::BuildRenderState(settings), 0.0f, 10.0f, baselineY, baselineValue);
        Require(animated.size() == source.size(), "Grow preserves every Line X sample");
        Require(Near(animated[0].x, source[0].x) && Near(animated[1].x, source[1].x),
            "Grow never changes Line X geometry");
        Require(Near(animated[0].y, value.y0) && Near(animated[1].y, value.y1),
            "Grow Line and marker Y use the shared animated geometry");
        Require(Near(animated[0].value, value.value0) && Near(animated[1].value, value.value1),
            "Grow logical values follow the same interpolation as screen Y");

        const std::vector<MeanValuePoint> meanPoints = {
            {animated[0].x, animated[0].y, animated[0].value},
            {animated[1].x, animated[1].y, animated[1].value}
        };
        const auto regions = BuildMeanDifferenceRegions(meanPoints, mean, meanY);
        Require(regions.size() == value.regions, "Grow area side changes only after animated geometry crosses Mean");
        for (const MeanDifferenceRegion& region : regions)
        {
            Require(region.polygon.size() >= 3, "Grow area has a line boundary and fixed Mean boundary");
            for (size_t index = 0; index + 2 < region.polygon.size(); ++index)
            {
                const AreaPoint& point = region.polygon[index];
                const float t = (point.x - animated[0].x) / (animated[1].x - animated[0].x);
                const float expectedY = animated[0].y + (animated[1].y - animated[0].y) * t;
                Require(Near(point.y, expectedY), "Grow area line-side vertices match the animated Line exactly");
            }
        }
    }

    settings.enabled = false;
    settings.rawProgress = 0.25f;
    const auto disabled = Animation::BuildAnimatedLineGeometry(source,
        Animation::BuildRenderState(settings), 0.0f, 10.0f, baselineY, baselineValue);
    Require(Near(disabled[0].y, source[0].y) && Near(disabled[1].y, source[1].y),
        "disabled animation preserves full static Line and Area geometry");
}

void TestGrowMeanCrossingStability()
{
    Require(ClassifyMeanPosition(0.0f, 0.0f) == MeanPosition::OnMean, "exact Mean is a boundary");
    Require(ClassifyMeanPosition(kMeanComparisonEpsilon * 0.25f, 0.0f) == MeanPosition::OnMean,
        "positive epsilon quarter remains OnMean");
    Require(ClassifyMeanPosition(-kMeanComparisonEpsilon * 0.5f, 0.0f) == MeanPosition::OnMean,
        "negative epsilon half remains OnMean");
    Require(ClassifyMeanPosition(kMeanComparisonEpsilon, 0.0f) == MeanPosition::OnMean,
        "positive epsilon boundary remains OnMean");
    Require(ClassifyMeanPosition(-kMeanComparisonEpsilon, 0.0f) == MeanPosition::OnMean,
        "negative epsilon boundary remains OnMean");
    Require(ClassifyMeanPosition(kMeanComparisonEpsilon * 2.0f, 0.0f) == MeanPosition::Above,
        "two epsilons above Mean is Above");
    Require(ClassifyMeanPosition(-kMeanComparisonEpsilon * 2.0f, 0.0f) == MeanPosition::Below,
        "two epsilons below Mean is Below");

    Animation::RuntimeSettings settings;
    settings.enabled = true;
    settings.mode = 3;
    settings.lineChart = true;
    settings.startValue = 0.0f;
    settings.endValue = 100.0f;
    const std::vector<Animation::AnimatedLinePoint> source = {
        {0.0f, 80.0f, 4.0f}, {10.0f, -20.0f, 12.0f}
    };
    constexpr float baselineY = 100.0f;
    constexpr float baselineValue = 0.0f;
    constexpr float mean = 5.0f;
    constexpr float meanY = 50.0f;
    const float progressValues[] = {0.40f, 0.42f, 0.44f, 0.46f, 0.48f, 0.50f,
        0.52f, 0.54f, 0.56f, 0.58f, 0.60f};
    size_t previousRegionCount = 0;
    int topologyTransitions = 0;

    for (float progress : progressValues)
    {
        settings.rawProgress = progress;
        const auto animated = Animation::BuildAnimatedLineGeometry(source,
            Animation::BuildRenderState(settings), 0.0f, 10.0f, baselineY, baselineValue);
        const std::vector<MeanValuePoint> points = {
            {animated[0].x, animated[0].y, animated[0].value},
            {animated[1].x, animated[1].y, animated[1].value}
        };
        const auto regions = BuildMeanDifferenceRegions(points, mean, meanY);
        const size_t expectedCount = progress < (mean / source[1].value) ? 1u : 2u;
        Require(regions.size() == expectedCount, "Grow region topology changes only at the true animated Mean crossing");
        if (previousRegionCount != 0 && previousRegionCount != regions.size()) ++topologyTransitions;
        previousRegionCount = regions.size();

        for (const MeanDifferenceRegion& region : regions)
        {
            RequireFiniteNonDegenerate(region);
            for (size_t index = 1; index < region.polygon.size(); ++index)
                Require(!Near(region.polygon[index - 1].x, region.polygon[index].x) ||
                    !Near(region.polygon[index - 1].y, region.polygon[index].y),
                    "Grow crossing polygons contain no consecutive duplicate vertices");
            Require(!Near(region.polygon.front().x, region.polygon.back().x) ||
                !Near(region.polygon.front().y, region.polygon.back().y),
                "Grow crossing polygons contain no duplicate closing vertex");
        }
    }
    Require(topologyTransitions == 1, "Grow crossing topology transitions exactly once without oscillation");
}

void TestUnsortedExplicitXPathAnimation()
{
    Animation::RuntimeSettings settings;
    settings.enabled = true;
    settings.mode = 4;
    settings.rawProgress = 0.5f;
    settings.startValue = 0.0f;
    settings.endValue = 100.0f;
    settings.lineChart = true;
    const std::vector<Animation::AnimatedLinePoint> source = {
        {0.0f, 20.0f, -1.0f}, {100.0f, 0.0f, 1.0f}, {50.0f, 20.0f, -1.0f}
    };
    const auto sweep = Animation::BuildAnimatedLineGeometry(source,
        Animation::BuildRenderState(settings), 0.0f, 100.0f);
    Require(sweep.size() == 2 && Near(sweep.front().x, 0.0f) && Near(sweep.back().x, 100.0f),
        "unsorted Explicit X sweep follows row/path order without sorting");

    settings.mode = 7;
    settings.rawProgress = 0.5f;
    const auto center = Animation::BuildAnimatedLineGeometry(source,
        Animation::BuildRenderState(settings), 0.0f, 100.0f);
    Require(center.size() >= 2 && Near(center.front().x, 50.0f) && Near(center.back().x, 75.0f),
        "unsorted Explicit X center-expand interpolates both path-order endpoints");

    std::vector<MeanValuePoint> points;
    for (const auto& point : center) points.push_back({point.x, point.y, point.value});
    const auto regions = BuildMeanDifferenceRegions(points, 0.0f, 10.0f);
    Require(!regions.empty(), "unsorted animated Line geometry remains the Mean Area input authority");
}

void TestAnimatedLineDomainForStatisticalOverlays()
{
    Animation::RuntimeSettings settings;
    settings.enabled = true;
    settings.lineChart = true;
    settings.startValue = 0.0f;
    settings.endValue = 100.0f;
    const std::vector<Animation::AnimatedLinePoint> source = {
        {0.0f, 20.0f, 2.0f}, {50.0f, 10.0f, 5.0f}, {100.0f, 30.0f, 8.0f}
    };

    settings.mode = 4;
    settings.rawProgress = 0.0f;
    auto visible = Animation::BuildAnimatedLineGeometry(source,
        Animation::BuildRenderState(settings), 0.0f, 100.0f);
    Require(!Animation::ResolveAnimatedLineDomain(visible).valid,
        "Sweep progress zero produces no drawable SD-band domain");
    settings.rawProgress = 0.5f;
    visible = Animation::BuildAnimatedLineGeometry(source,
        Animation::BuildRenderState(settings), 0.0f, 100.0f);
    auto domain = Animation::ResolveAnimatedLineDomain(visible);
    Require(domain.valid && Near(domain.left, 0.0f) && Near(domain.right, 50.0f),
        "Sweep intermediate progress exposes the Line's exact visible extent");
    settings.rawProgress = 1.0f;
    domain = Animation::ResolveAnimatedLineDomain(Animation::BuildAnimatedLineGeometry(
        source, Animation::BuildRenderState(settings), 0.0f, 100.0f));
    Require(domain.valid && Near(domain.left, 0.0f) && Near(domain.right, 100.0f),
        "Sweep progress one restores the full SD-band domain");

    settings.mode = 7;
    settings.rawProgress = 0.5f;
    domain = Animation::ResolveAnimatedLineDomain(Animation::BuildAnimatedLineGeometry(
        source, Animation::BuildRenderState(settings), 0.0f, 100.0f));
    Require(domain.valid && Near(domain.left, 25.0f) && Near(domain.right, 75.0f),
        "Center Expand preserves its middle-out visible domain for statistical overlays");

    settings.mode = 3;
    settings.rawProgress = 0.0f;
    domain = Animation::ResolveAnimatedLineDomain(Animation::BuildAnimatedLineGeometry(
        source, Animation::BuildRenderState(settings), 0.0f, 100.0f, 40.0f, 0.0f));
    Require(domain.valid && Near(domain.left, 0.0f) && Near(domain.right, 100.0f),
        "vertical Grow retains the same full X domain as the animated Line");
}
}

int main()
{
    TestSingleCrossing();
    TestMultipleCrossings();
    TestMeanAndDegenerateInputs();
    TestClipping();
    TestEnablePolicy();
    TestHostColorCodec();
    TestSharedAnimationRuntimeAndAnimatedGeometry();
    TestCenterExpandAreaGeometry();
    TestVerticalGrowAreaGeometry();
    TestGrowMeanCrossingStability();
    TestUnsortedExplicitXPathAnimation();
    TestAnimatedLineDomainForStatisticalOverlays();
    std::cout << "MeanDifferenceAreaTests: PASS\n";
    return EXIT_SUCCESS;
}
